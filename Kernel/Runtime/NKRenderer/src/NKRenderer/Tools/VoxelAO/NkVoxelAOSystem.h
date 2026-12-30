/**
 * @file NkVoxelAOSystem.h
 * @brief L'occlusion ambiante par voxels : l'application enregistre des boîtes occultantes, voxelisées dans une
 *        grille.
 * @details NKRenderer v5.0 (Tools/VoxelAO/)
 *
 *          Phase H.6 : Voxel-based Ambient Occlusion (UE5 Lumen-light approximé).
 *
 *          Principe :
 *            1. L'application enregistre des occluders (AABB world-space) via
 *               RegisterOccluder(). Typiquement : le sol, les gros meshes static.
 *            2. Build() voxelize les occluders en CPU dans une texture 3D R8_UNORM
 *               (resolution kRes³, bounds kBounds).
 *            3. Le PBR shader sample uVoxelOpacity (binding=27) et fait du
 *               cone-tracing dans l'hémisphère normale pour calculer l'AO long-range.
 *            4. AO multiplie l'IBL irradiance/specular dans le PBR shader → les
 *               zones occluses par d'autres geometry (ex: sphère sous le sol) sont
 *               assombries même si l'IBL ne sait pas qu'elles sont cachées.
 *
 *          Limitation v0 :
 *            - Voxelization static seulement (au boot, pas update per-frame)
 *            - Bounds + resolution hardcodés pour MVP (à exposer en config plus tard)
 *            - AABB-based voxelize (pas mesh-precise) : suffisant pour primitives
 *
 *          GI À UN REBOND : v1 (2026-07-30)
 *
 *          La même grille porte désormais, en plus de l'opacité, la RADIANCE réémise par
 *          chaque voxel : c'est l'éclairage indirect (« un rebond »). Structure canonique
 *          du voxel cone tracing (Crassin) dans une seule texture RGBA :
 *              RGB = radiance PRÉMULTIPLIÉE par l'opacité   A = opacité
 *          Ce format permet au shader d'accumuler radiance et occlusion dans UN SEUL
 *          parcours front-to-back : l'AO devient un produit dérivé du GI, sans coût
 *          supplémentaire (cf. Include/NkVoxelAO.glsli).
 *
 *          Chaîne : Build() voxelise opacité + albédo (état gardé en RAM) →
 *          InjectLighting(lights) calcule, pour chaque voxel occupé, l'éclairage direct
 *          reçu × albédo, avec visibilité par ray-march dans la grille (c'est ce qui
 *          donne les ombres portées de l'indirect) → upload.
 *
 *          Pourquoi l'injection est en CPU dans cette v1 : la grille est petite (131 072
 *          voxels), le format RGBA8 3D est le seul universellement échantillonnable sur
 *          les 4 backends, et le compute DX11 est limité. Le passage en compute ne
 *          changera que le CALCUL, pas cette interface ni le shader.
 *          Le format RGBA8 borne la radiance à [0,1] : `NkVoxelAOConfig::giScale` sert
 *          d'échelle de quantification (la valeur stockée est radiance/giScale) et DOIT
 *          rester synchronisée avec NK_VOXEL_GI_SCALE dans Include/NkVoxelAO.glsli.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELAOSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKVOXELAOSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NkVec.h"

namespace nkentseu {
	namespace threading {
		class NkThreadPool;
	}
} // namespace nkentseu

namespace nkentseu {
	namespace renderer {

		/// @brief AABB occluder en world space. Opacity 0..1 (1 = totalement opaque).
		struct NkVoxelOccluder {
				math::NkVec3f minWorld; ///< Coin minimal de l'occultant.
				math::NkVec3f maxWorld; ///< Coin maximal de l'occultant.
				float32 opacity; ///< 1.0 = opaque, 0.5 = semi-transparent
				/// @brief Couleur diffuse de la surface, utilisee par l'injection GI : c'est
				/// elle qui donne sa teinte a l'eclairage indirect (un mur rouge
				/// colore en rouge le sol voisin). 0.5 gris = neutre.
				math::NkVec3f albedo = {0.5f, 0.5f, 0.5f};
				/// @brief (02/12/2026) LA FORME (NkVoxelShape) : NK_VoxelForme_Boite (défaut) marque tout voxel
				/// qui recouvre la boîte, comme avant, au bit ; NK_VoxelForme_Ellipsoide l'ellipsoïde inscrit dans la
				/// boîte, `opacity` au cœur, qui s'éteint sur la part `bordDoux` du rayon (voir OpacityAtPoint). Une
				/// couronne d'arbre en boîte faisait au sol des taches à angles droits.
				uint8 shape = 0;
				float32 softEdge = 0.35f; ///< Adoucissement des bords.
		};

		/// @brief (02/12/2026) la forme d'un NkVoxelOccluder
		enum NkVoxelShape : uint8 {
			NK_VoxelShape_Box = 0,		///< la boîte pleine (tout voxel qui la recouvre)
			NK_VoxelShape_Ellipsoid = 1 ///< l'ellipsoïde inscrit, au bord doux
		};

		/// @brief La configuration de l'occlusion par voxels.
		struct NkVoxelAOConfig {
				/// @brief Bounds world-space couverts par le voxel grid.
				math::NkVec3f minBounds = {-10.f, -5.f, -10.f};
				math::NkVec3f maxBounds = {10.f, 5.f, 10.f}; ///< Coin maximal du volume.
				/// @brief Résolution : 64×32×64 = 131072 voxels = 128 KB R8.
				uint32 resX = 64;
				uint32 resY = 32; ///< Résolution en Y.
				uint32 resZ = 64; ///< Résolution en Z.

				// ── GI à un rebond ───────────────────────────────────────────────
				/// @brief Échelle de quantification de la radiance stockée en RGBA8 : la
				/// valeur écrite est radiance/giScale. Monter cette valeur si
				/// l'indirect sature (bandes plates dans les zones très éclairées),
				/// la baisser pour gagner en précision sur une scène sombre.
				/// ⚠️ DOIT rester égale à NK_VOXEL_GI_SCALE (Include/NkVoxelAO.glsli).
				float32 giScale = 4.f;
				/// @brief Nombre de pas du ray-march de visibilité vers chaque lumière. 0
				/// désactive le test : l'indirect devient uniforme (pas d'ombres
				/// portées dans le rebond), mais l'injection est ~8× plus rapide.
				uint32 giShadowSteps = 12;
				/// @brief (03/12/2026) LES CONES A NIVEAUX. 0 (le defaut) : la grille d'avant, une seule
				/// resolution, au bit. n > 0 : la texture devient un ATLAS de largeur 2 x resX ou se rangent, le long
				/// de
				/// x, la grille puis n niveaux reduits de moitie (resX, resY, resZ multiples de 2^n) ; le nuanceur
				/// (chemin uCam.voxelMax.w >= 2, qui porte alors giScale) y lit des cones qui s'elargissent avec la
				/// distance. Voir Televerser() et Include/NkVoxelAO.glsli.
				uint32 levels = 0;
		};

		/// @brief Le système d'occlusion et de lumière indirecte par voxels.
		class NkVoxelAOSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVoxelAOSystem() = default;
				/// @brief Libère le système.
				~NkVoxelAOSystem();

				/// @brief Initialise le volume.
				/// @param device Périphérique.
				/// @param cfg Configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, const NkVoxelAOConfig &cfg = {});
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Dit si le système est prêt.
				/// @return Vrai si oui.
				bool IsValid() const {
					return mVoxelTex.IsValid();
				}

				/// @brief L'app appelle ça pour chaque occluder static (sol, gros mur,
				/// gros obstacle). Doit être suivi de Build() pour voxelize +
				/// upload GPU.
				void RegisterOccluder(const NkVoxelOccluder &occ) {
					mOccluders.PushBack(occ);
					mDirty = true;
				}

				/// @brief Helper : enregistre depuis une AABB sans préciser opacity (=1).
				void RegisterAABB(const math::NkVec3f &mn, const math::NkVec3f &mx, float32 opacity = 1.f) {
					RegisterOccluder({mn, mx, opacity});
				}

				/**
				 * @brief (02/12/2026) L'opacité qu'un occludeur donne au point `p`. Ellipsoïde : `opacity`
				 *        (bornée à 1) au cœur, puis une pente linéaire sur la part `bordDoux` du rayon normalisé, 0 au
				 * bord et dehors. Boîte : `opacity` si `p` est dedans (Build, lui, marque tout voxel qui RECOUVRE la
				 *        boîte : la règle d'avant). Fonction pure, sans grille ni GPU ; Build l'appelle au centre de
				 * chaque voxel d'un ellipsoïde, les bancs la jugent seule.
				 * @param o L'occludeur ; une boîte retournée, plate, infinie ou NaN rend 0 pour l'ellipsoïde.
				 * @param p Le point, repère monde.
				 * @return L'opacité, toujours dans [0, 1] (0 pour une opacité négative ou NaN, un point NaN).
				 */
				static float32 OpacityAtPoint(const NkVoxelOccluder &o, const math::NkVec3f &p) noexcept;

				/**
				 * @brief (02/12/2026) Écrit un occludeur dans une grille d'opacité et d'albédo (le maximum
				 *        des opacités par voxel ; l'albédo suit l'occludeur le plus opaque). Le chemin de Build, rendu
				 *        statique pour qu'un banc le juge sans GPU. Boîte : la règle d'avant, au bit. Ellipsoïde : le
				 * centre de chaque voxel par OpacityAtPoint ; un ellipsoïde qui ne contient aucun centre de voxel
				 * marque le voxel de son centre, au prorata de son volume (une petite couronne n'est pas perdue).
				 * @param occ L'occludeur.
				 * @param cfg La grille (bornes, résolution) ; une résolution nulle ou des bornes plates : rien.
				 * @param opacity resX x resY x resZ octets, indice (z resY + y) resX + x ; nul : rien.
				 * @param albedoRGB 3 octets par voxel ; nul : rien.
				 * @return Le nombre de voxels qui passent de vides à marqués.
				 */
				static uint32 VoxeliserOccludeur(const NkVoxelOccluder &occ, const NkVoxelAOConfig &cfg, uint8 *opacity,
												 uint8 *albedoRGB) noexcept;

				/// @brief Oublie les occultants.
				void Clear() {
					Wait();
					mOccluders.Clear();
					mTriangles.Clear(); // (09/11/2026) les triangles aussi
					mDirty = true;
				}

				// ── (09/11/2026) LA GRILLE SUIT LA SCENE ────────────
				/// @brief Les bornes etaient FIXES ([-10,10]x[-5,5]x[-10,10], ici ET dans le
				/// nuanceur) : une maison posee a x = 32..52 etait entierement hors
				/// grille, la GI et l'occlusion ne pouvaient rien pour elle. Reconfigure
				/// pose de nouvelles bornes, une nouvelle resolution et la longueur du
				/// trajet d'ombre de l'injection. Si la resolution change, la texture est
				/// RECREEE : l'appelant la rebranche (NkRender3D::SetVoxelAO). Le nuanceur
				/// PBR ne lit les bornes du bloc camera (voxelMin / voxelMax) que si
				/// HasCustomBounds() : sans appel a Reconfigure, rien ne change, ni ici ni
				/// a l'ecran (temoin au pixel des autres applications).
				bool Reconfigure(const math::NkVec3f &mn, const math::NkVec3f &mx, uint32 resX, uint32 resY,
								 uint32 resZ, uint32 giShadowSteps);
				/// @brief Retour aux bornes, a la resolution et au trajet d'ombre d'Init.
				bool ResetBounds();

				/// @brief Dit si des bornes ont été imposées.
				/// @return Vrai si oui.
				bool HasCustomBounds() const {
					return mBoundsCustom;
				}

				/**
				 * @brief (02/12/2026) Le facteur d'occlusion que le nuanceur PBR calculerait au point `p`
				 *        de normale `n`, recalculé sur le CPU : le chemin des bornes posées de Include/NkVoxelAO.glsli
				 *        (quatre cônes, départ à trois voxels de la surface, pas d'un voxel qui grandit de 30 %,
				 * lecture trilinéaire de l'opacité comme un échantillonneur linéaire en bord bloqué). Instrument de
				 * banc : il sépare ce que la grille CONTIENT de ce que le GPU en LIT. Toute modification du chemin du
				 *        nuanceur doit être recopiée ici.
				 * @param p Le point de surface (repère de la grille).
				 * @param n La normale unitaire de la surface.
				 * @return 1 dégagé, 0 occlus ; 1 sans bornes posées ou sans grille bâtie.
				 */
				float32 OcclusionConesCPU(const math::NkVec3f &p, const math::NkVec3f &n) const;

				/// @brief (02/12/2026) l'opacité de la grille telle que Build l'a écrite (indice (z resY + y) resX
				/// + x, 0 à 255), pour les bancs qui la vident sur disque ; vide avant le premier Build.
				const NkVector<uint8> &CPUOpacity() const {
					return mOpacity;
				}

				// ── (09/11/2026) LA VOXELISATION PAR TRIANGLE ─────────────────────
				/// @brief Une boite par objet faisait d'une facade entiere un bloc plein. Un
				/// triangle ne marque que les voxels qu'il TRAVERSE (recouvrement
				/// triangle-boite par axes separateurs, Akenine-Moller 2001), et y laisse
				/// sa normale : l'injection eclaire alors la face, pas un gradient.
				/// (08/12/2026) bothWays : une face mince ouverte (une feuille) ; lue seulement par
				/// la couverture par axe « F » (NK_VOXEL_COUV_AXES=F), qui compte sa part dans les deux sens de chaque
				/// axe. (08/12/2026) oldCoverage : les voxels que ce triangle couvre gardent l'ancien calcul de la
				/// couverture (le plus grand des deux sens) ; lu seulement par « P » (NK_VOXEL_COUV_AXES=P). void
				/// RegisterTriangle(const math::NkVec3f &a, const math::NkVec3f &b, const math::NkVec3f &c,
				///					  const math::NkVec3f &albedo, float32 opacity = 1.f, bool bothWays = false); //
				///(avant -40)
				void RegisterTriangle(const math::NkVec3f &a, const math::NkVec3f &b, const math::NkVec3f &c,
									  const math::NkVec3f &albedo, float32 opacity = 1.f, bool bothWays = false,
									  bool oldCoverage = false);

				/// @brief Le nombre de triangles enregistrés.
				/// @return Le compte.
				uint32 GetTriangleCount() const {
					return (uint32)mTriangles.Size();
				}

				/// @brief (09/11/2026) PRE-FILTRAGE de la grille televersee : flou en boite separable
				/// de rayon `rayon` voxels sur rgba (radiance premultipliee et opacite). Sans
				/// pyramide de niveaux, un cone n'est qu'un rayon : au loin son pas depasse
				/// l'epaisseur d'un mur, qu'il touche ou saute selon le pixel -- des bandes.
				/// Le flou donne a chaque mur une epaisseur que le pas ne saute plus. 0 (le
				/// defaut) : rien ne change.
				void SetFilter(uint32 radius) {
					mFilter = radius;
				}

				/// @brief (03/12/2026) Les cones a niveaux (NkVoxelAOConfig::niveaux) et l'echelle de la
				/// radiance qui va avec, appliques au PROCHAIN Reconfigure (ResetBounds rend la grille d'origine, sans
				/// niveaux). niveaux 0 : la grille d'avant, giScale d'origine.
				void SetLevels(uint32 levels, float32 giScale) {
					mWantedLevels = levels;
					mWantedScale = giScale;
				}

				/// @brief (03/12/2026) LA COUVERTURE des petits triangles, appliquee au PROCHAIN Build. false (le
				/// defaut) : tout voxel touche par un triangle est plein (son opacite), au bit. true : un triangle qui
				/// ne depasse pas deux voxels sur deux axes au moins est echantillonne (pas d'un quart de voxel) et ne
				/// remplit chaque voxel qu'a la part de sa face qu'il couvre (aire x composante dominante de la normale
				/// / face du voxel) ; les faces sont sommees par sens de la normale (dessus, dessous), l'opacite est le
				/// plus grand des deux sens (une lame fermee compte une fois, un plan decoupe en petits triangles
				/// compte
				/// plein). Les lames de 3,5 cm tous les 13 cm d'une pergola faisaient un toit plein (banc o de la cour,
				/// mesures\vox) ; ici ~27 %. Les grands triangles (murs, sols) restent pleins : la grille reste
				/// etanche.
				/// Voir VoxelizeTriangles().
				void SetCoverage(bool enabled) {
					mCoverage = enabled;
				}

				/// @brief Le nombre de petits triangles echantillonnes au dernier Build (0 sans la couverture).
				uint32 GetTriangleCoverage() const {
					return mCouvTriangles;
				}

				/// @brief (06/12/2026) LE REBOND MULTIPLE, avec les cones a niveaux seulement (niveaux > 0).
				///        L'injection
				/// donne UN rebond (chaque voxel renvoie la lumiere directe et le ciel qu'il voit) ; le traceur de la
				/// cour en fait douze. Ici, apres l'injection, `n` passes au processeur : chaque voxel de surface
				/// (occupe, un voisin vide) lit les six cones de NkComputeVoxelGINiveaux (Include/NkVoxelAO.glsli) sur
				/// l'atlas de la passe precedente et ajoute a sa radiance directe albedo x ce qu'il recoit (surface
				/// lambertienne : albedo / pi x E, E = pi x la moyenne ponderee des cones). n passes = n + 1 rebonds
				/// (iteration de Jacobi). 0 (le defaut) : un rebond, au bit. Voir Rebondir().
				void SetRebonds(uint32 n) {
					mRebonds = n;
				}

				/// @brief Le nombre de rebonds demandé.
				/// @return Le nombre.
				uint32 GetRebonds() const {
					return mRebonds;
				}

				/// @brief Le cout des passes du dernier InjectLighting (ms ; 0 sans rebond) et les voxels de surface
				///        relus.
				float32 GetLastRebondsMs() const {
					return mLastRebondsMs;
				}

				/// @brief Le nombre de voxels du dernier calcul de rebonds.
				/// @return Le compte.
				uint32 GetLastRebondsVoxels() const {
					return mRebondsVoxels;
				}

				/// @brief (06/12/2026) L'EMPREINTE de la grille apres le rebond (FNV-1a 32 bits sur ses octets,
				/// calculee hors du chronometre ; 0 sans rebond) : le temoin qui dit si deux calculs du rebond donnent
				/// le meme resultat au bit (banc t, NK_VOXEL_REBONDS_ANCIEN=1 contre le chemin rapide).
				uint32 GetLastBouncesFingerprint() const {
					return mBouncesFingerprint;
				}

				/// @brief La part du temps du rebond passee a construire l'atlas et ses plans (ms).
				float32 GetLastRebondsAtlasMs() const {
					return mRebondsAtlasMs;
				}

				/// @brief (09/11/2026) LA LUMIERE DU CIEL DANS LE REBOND (opt-in). Le rebond ne portait
				/// que les lumieres (soleil, ponctuelles) : une piece eclairee par sa fenetre
				/// -- le ciel entre, frappe les murs, les murs eclairent la piece -- restait
				/// noire hors des taches de soleil. Ici chaque voxel occupe tire `rayons`
				/// directions (cosinus, autour de sa normale) dans la grille d'opacite : un
				/// rayon qui sort par le haut voit le ciel de radiance `radiance`. Irradiance du
				/// ciel = pi x radiance x (part des rayons qui le voient). 0 rayon (defaut) :
				/// rien ne change.
				void SetCielInjecte(const math::NkVec3f &radiance, uint32 rays) {
					mCielRad = radiance;
					mSkyRays = rays;
				}

				/// @brief Voxelize les occluders enregistrés en CPU et upload dans la
				/// texture 3D R8_UNORM. À appeler une fois après tous les
				/// RegisterOccluder() (typiquement à la fin du setup app).
				/// Retourne false si pas d'occluders ou texture invalide.
				bool Build();

				// ── GI à un rebond ───────────────────────────────────────────────
				/// @brief Calcule la radiance réémise par chaque voxel occupé sous
				/// l'éclairage donné, et l'upload dans la grille. À appeler après
				/// Build() (qui fournit opacité + albédo), puis à chaque fois que les
				/// lumières changent : c'est ce qui rend l'indirect DYNAMIQUE.
				/// Coût mesuré en interne et loggé au premier appel : l'appeler à
				/// chaque frame sur une grosse grille coûterait cher, d'où
				/// InjectLightingIfDirty() qui ne recalcule que si l'éclairage a
				/// réellement bougé.
				bool InjectLighting(const NkVector<NkLightDesc> &lights);

				/// @brief Variante à appeler sans crainte chaque frame : ne recalcule que si
				/// la liste de lumières diffère de celle du dernier calcul (ou si la
				/// géométrie a été re-bakée). Retourne true si un calcul a eu lieu.
				bool InjectLightingIfDirty(const NkVector<NkLightDesc> &lights);

				/// @brief (21/12/2026) L'INJECTION EN FOND (NkLiveLight.h) : le calcul seul, sur un autre fil que celui
				/// de l'image, puis la montee par tranches. Entre-temps Clear, Build, Reconfigure, ResetBounds,
				/// InjectLighting et Shutdown appellent d'abord la fonction de SetPending : elle attend la fin du
				/// calcul.
				bool InjecterCalcul(const NkVector<NkLightDesc> &lights);
				/// @brief Envoie à la carte une suite de tranches du volume.
				/// @param z0 Première tranche.
				/// @param nb Nombre de tranches.
				/// @return Faux en cas d'échec.
				bool UploadSlices(uint32 z0, uint32 nb);
				/// @brief La taille d'une tranche.
				/// @return Le nombre d'octets.
				usize SliceBytes() const noexcept;

				/// @brief Le groupe de fils des boucles ; nul : le groupe global.
				void SetGroup(threading::NkThreadPool *g) noexcept {
					mGroup = g;
				}

				/// @brief Branche la fonction qui attend la fin du calcul en cours.
				/// @param f La fonction.
				/// @param ctx Donnée passée à la fonction.
				void SetPending(void (*f)(void *), void *ctx) noexcept {
					mWaiting = f;
					mWaitingCtx = ctx;
				}

				/// @brief Vrai : les memes lumieres pour l'injection (ombres et cookies a part).
				static bool SameLight(const NkLightDesc &a, const NkLightDesc &b);
				/// @brief Dit si deux listes de lampes donnent la même lumière.
				/// @param before Ancienne liste.
				/// @param lights Nouvelle liste.
				/// @return Vrai si elles sont équivalentes.
				static bool SameLights(const NkVector<NkLightDesc> &before, const NkVector<NkLightDesc> &lights);

				/// @brief Intensité de l'indirect appliquée par les shaders (0 = GI éteint,
				/// le rendu retombe sur l'ambiant uniforme + AO seul). Sert de
				/// contrôle artistique et de A/B de validation.
				void SetGIIntensity(float32 v) {
					mGIIntensity = v < 0.f ? 0.f : v;
				}

				/// @brief L'intensité de l'indirect.
				/// @return L'intensité.
				float32 GetGIIntensity() const {
					return mGIIntensity;
				}

				/// @brief Vrai si la grille contient une radiance injectée exploitable.
				bool HasGI() const {
					return mHasGI;
				}

				/// @brief Coût CPU du dernier Build() / de la dernière injection, en ms.
				/// Exposé parce que c'est LUI qui décide si le GI peut suivre une
				/// géométrie qui bouge à chaque frame ou seulement à la demande.
				float32 GetLastBuildMs() const {
					return mLastBuildMs;
				}

				/// @brief La durée de la dernière injection de lumière.
				/// @return Les millisecondes.
				float32 GetLastInjectMs() const {
					return mLastInjectMs;
				}

				/// @brief Accesseurs GPU pour le pipeline PBR.
				NkTextureHandle GetVoxelTexture() const {
					return mVoxelTex;
				}

				/// @brief L'échantillonneur du volume.
				/// @return La poignée.
				NkSamplerHandle GetVoxelSampler() const {
					return mVoxelSampler;
				}

				/// @brief La configuration.
				/// @return La configuration.
				const NkVoxelAOConfig &GetConfig() const {
					return mCfg;
				}

				/// @brief (21/12/2026) Le sens, l'attenuation et la distance d'une lumiere vue de `c` ; faux : elle ne
				/// l'eclaire pas. La loi de l'injection, partagee avec NkVoxelSondes : CELLE DE L'IMAGE DIRECTE
				/// (NkLightLaw.h). `dMin` : la distance sous laquelle 1/d^2 ne monte plus. Une face de cote s : 0,4 s
				/// (I x l'angle solide au plus 2 pi, reparti sur s^2 : une face ne recoit jamais plus que la moitie de
				/// ce que la lampe emet).
				static bool TowardLight(const NkLightDesc &L, const math::NkVec3f &c, math::NkVec3f &toLight,
										float32 &atten, float32 &dist, float32 dMin = 0.01f);

			private:
				friend class NkVoxelRadii; // (21/12/2026) NkVoxelSondes : les triangles et l'opacite de la grille
				NkIDevice *mDevice = nullptr;
				threading::NkThreadPool *mGroup = nullptr;
				void (*mWaiting)(void *) = nullptr;
				void *mWaitingCtx = nullptr;
				threading::NkThreadPool &Group() const;

				void Wait() const {
					if (mWaiting)
						mWaiting(mWaitingCtx);
				}

				const NkVector<uint8> &TexelsCalcules() const noexcept {
					return mCfg.levels > 0u ? mAtlas : mUpload;
				}

				NkVoxelAOConfig mCfg;

				NkVector<NkVoxelOccluder> mOccluders;
				bool mDirty = true;

				// (09/11/2026) triangles enregistres, bornes posees par l'appelant, et
				// la configuration d'Init (pour ResetBounds).
				struct NkVoxelTri {
						math::NkVec3f a, b, c, albedo;
						float32 opacity;
						bool bothWays = false;	  // face mince ouverte : voir RegisterTriangle
						bool oldCoverage = false; // l'ancien calcul pour ses voxels : voir RegisterTriangle
				};

				NkVector<NkVoxelTri> mTriangles;
				bool mBoundsCustom = false;
				NkVoxelAOConfig mCfgInit;
				// Normale de surface par voxel (somme des normales des triangles qui le
				// traversent ; vide sans triangle) : l'injection la prefere au gradient.
				NkVector<float32> mTriNormal;
				uint32 mFilter = 0;
				// les cones a niveaux voulus (SetLevels), l'atlas televerse, et la largeur de la texture
				uint32 mWantedLevels = 0;
				float32 mWantedScale = 16.f;
				NkVector<uint8> mAtlas;
				// la couverture des petits triangles (SetCoverage) et ses deux sommes par voxel
				// (normale dominante positive, negative), allouees seulement quand elle est voulue
				bool mCoverage = false;
				uint32 mCouvTriangles = 0;
				NkVector<float32> mCouvPlus, mCoverageMinus;
				// le rebond multiple (SetRebonds), son cout et ses voxels de surface
				uint32 mRebonds = 0;
				float32 mLastRebondsMs = 0.f;
				uint32 mRebondsVoxels = 0;
				uint32 mBouncesFingerprint = 0; // voir GetLastBouncesFingerprint
				float32 mRebondsAtlasMs = 0.f;	// voir GetLastRebondsAtlasMs
				// les plans du chemin rapide, a la disposition de l'atlas (2 resX x resY x resZ) :
				// l'opacite seule (un octet par texel) et le BLOC VIDE (1 si les 2x2x2 texels a partir de celui-ci,
				// bords serres, ont tous une opacite nulle : un echantillon trilineaire de base ce texel vaut alors 0
				// exactement).
				NkVector<uint8> mPlanAlpha, mPlanEmpty;
				void Rebondir();
				// l'atlas de Televerser, sans le televersement (le rebond multiple le relit)
				// enFils : les tranches z de chaque niveau en fils (le rebond seulement ; Televerser
				// garde le calcul en un fil). Chaque texel se calcule seul : le resultat est le meme au bit.
				bool BuildAtlas(const NkVector<uint8> &grid, bool enFils = false);
				void Upload(const NkVector<uint8> &grid);

				static uint32 TextureWidth(const NkVoxelAOConfig &c) {
					return c.levels > 0 ? 2u * c.resX : c.resX;
				}

				math::NkVec3f mCielRad = {0.f, 0.f, 0.f};
				uint32 mSkyRays = 0;
				float32 CielVisible(const math::NkVec3f &c, const math::NkVec3f &n) const;
				void Filter(NkVector<uint8> &rgba) const;
				uint32 VoxelizeTriangles();
				bool ApplyConfig(const NkVoxelAOConfig &cfg);

				NkTextureHandle mVoxelTex;	   // RGBA8 : rgb = radiance premult, a = opacite
				NkSamplerHandle mVoxelSampler; // linear clamp pour cone trace

				// ── État conservé en RAM pour l'injection GI ─────────────────────
				// Recalculer la radiance ne doit pas exiger de re-voxeliser : Build()
				// dépose ici l'opacité et l'albédo par voxel, InjectLighting les
				// relit. 4 octets/voxel = 512 Ko pour la grille par défaut.
				NkVector<uint8> mOpacity;		   // 1 octet/voxel
				NkVector<uint8> mAlbedoRGB;		   // 3 octets/voxel
				NkVector<uint8> mUpload;		   // tampon RGBA réutilisé (évite de réallouer)
				NkVector<NkLightDesc> mLastLights; // pour InjectLightingIfDirty
				bool mHasGI = false;
				float32 mGIIntensity = 1.f;
				float32 mLastBuildMs = 0.f;
				float32 mLastInjectMs = 0.f;

				// Radiance réémise par un voxel sous l'éclairage donné. Isolée pour
				// que le futur portage compute ait une référence CPU à comparer.
				math::NkVec3f ComputeVoxelRadiance(const math::NkVec3f &voxelCenter, const math::NkVec3f &normal,
												   const math::NkVec3f &albedo,
												   const NkVector<NkLightDesc> &lights) const;

				// Normale approchée d'un voxel = opposé du gradient d'opacité (la
				// voxelisation par AABB ne fournit pas de normale de surface).
				math::NkVec3f VoxelGradientNormal(uint32 x, uint32 y, uint32 z) const;

				// Fraction de lumière atteignant `from` depuis la direction `toLight`
				// (1 = dégagé, 0 = bloqué), par ray-march dans la grille d'opacité.
				float32 VisibilityTowards(const math::NkVec3f &from, const math::NkVec3f &toLight,
										  float32 maxDist) const;

				// Opacité au point monde (0 hors grille), en voxel le plus proche.
				float32 OpacityAtWorld(const math::NkVec3f &p) const;

				math::NkVec3f VoxelCenterWorld(uint32 x, uint32 y, uint32 z) const;

				// Helper : convertit une AABB world space en range de voxels
				// (indices entiers inclusive). Retourne false si hors bounds.
				bool WorldToVoxelRange(const math::NkVec3f &mn, const math::NkVec3f &mx, uint32 &vMinX, uint32 &vMinY,
									   uint32 &vMinZ, uint32 &vMaxX, uint32 &vMaxY, uint32 &vMaxZ) const;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELAOSYSTEM_H__
