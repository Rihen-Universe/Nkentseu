/**
 * @file NkRender3D.h
 * @brief Le rendu 3D : la scène (BeginScene), puis les passes géométrie, avant, vecteurs de mouvement, reflets
 *        et surcouche ; le ciel (NkSkyParams).
 * @details NKRenderer v4.0  (Tools/Render3D/)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkSceneContext.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Materials/NkMaterialSystem.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
// NkSkyParams : UN SEUL type decrit un ciel, pour la cuisson CPU (cubemaps
// d'eclairage) comme pour l'evaluation TEMPS REEL dans le shader. En avoir deux
// garantirait qu'ils finissent par decrire deux ciels differents. Cet en-tete ne
// depend pas de NkRender3D : pas de cycle.
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKRenderer/Tools/Environment/NkRain.h"
#include "NKRenderer/Tools/Environment/NkVolumetricClouds.h"
#include <functional> // RefreshEnvironmentBindings : liaisons refaites a la demande

namespace nkentseu {
	namespace renderer {

		class NkShadowSystem;
		class NkVirtualShadowMaps;
		class NkEnvironmentSystem;
		class NkShaderLibrary;
		class NkResources;

		// (NkViewMode et NkSceneContext sont definis dans Core/NkRendererTypes.h)

		/**
		 * @brief Les dorsaux ou les reflets dans l'ecran peuvent tourner (les bindings 32 a 35 du jeu global y
		 * existent).
		 * @param api Le dorsal du device.
		 * @return Vrai pour Vulkan, OpenGL, DX11 et DX12 ; faux pour Metal (non eprouve : aucune machine de banc) et le
		 *         logiciel.
		 * @note (01/12/2026) Avant : Vulkan seul. (02/12/2026) Possible n'est pas allume : PAR DEFAUT
		 * sous Vulkan et DX11 (accord avec Vulkan a 1 % du signal), a la demande (NK_SSR=1) sous OpenGL et DX12 ; la
		 *       decision vit a UN endroit, NkRendererImpl::Init, qui la transmet par NkRender3D::RequestSsrBindings.
		 */
		inline bool NkSsrDorsalPossible(::nkentseu::NkGraphicsApi api) noexcept {
			return api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
				   api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL ||
				   api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
				   api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12;
		}

		/// @brief Le moteur de rendu 3D : il reçoit la scène, trie les tracés et enregistre les passes.
		class NkRender3D {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkRender3D() = default;
				/// @brief Libère le moteur.
				~NkRender3D();

				/// @brief Initialise le moteur 3D.
				/// @param device Périphérique.
				/// @param mesh Système de maillages.
				/// @param mat Système de matériaux.
				/// @param graph Graphe de rendu.
				/// @param shadow Ombres.
				/// @param env Système d'environnement.
				/// @param shaderLib Bibliothèque de shaders.
				/// @param resources Ressources communes.
				/// @param framesInFlight Nombre d'images en vol.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkMeshSystem *mesh, NkMaterialSystem *mat, NkRenderGraph *graph,
						  NkVirtualShadowMaps *shadow, NkEnvironmentSystem *env, NkShaderLibrary *shaderLib,
						  NkResources *resources, uint32 framesInFlight = 1);
				/// @brief Détruit les ressources du moteur.
				void Shutdown();

				/// @brief Notification de redimensionnement (propage par NkRendererImpl).
				/// Les RT sont geres par le PostProcess/le RenderGraph ; ici on cache
				/// juste la taille courante pour le viewport implicite.
				void OnResize(uint32 w, uint32 h) {
					mW = w;
					mH = h;
				}

				// ── Frame ────────────────────────────────────────────────────────────
				/// @brief ResetFrame doit etre appelee UNE FOIS par frame, avant toute passe.
				/// Reset le compteur d'UBO objet partage entre toutes les passes de la
				/// frame (shadow + opaque + skinned + passes RT comme planar reflection).
				/// BeginScene ne le fait PAS : sinon une 2e passe (ex: passe miroir) reset
				/// l'index et la 1ere passe relit des UBOs ecrases au moment du Execute().
				void ResetFrame();
				/// @brief Ouvre la scène d'une image.
				/// @param ctx Caméra, lampes et réglages de la scène.
				void BeginScene(const NkSceneContext &ctx);
				/// @brief Enregistre les passes des tracés soumis.
				/// @param cmd Liste de commandes.
				void Flush(NkICommandBuffer *cmd);

				// ── DEFERRED v1 (cf. NkRendererImpl, branche cfg.deferred) ──────
				/// @brief FlushDeferredGeometry : rend les OPAQUES simples dans le G-buffer
				/// (pipeline DeferredGeom MRT). Ne consomme PAS la scene (mInScene
				/// reste vrai) : FlushForwardRest termine la frame.
				void FlushDeferredGeometry(NkICommandBuffer *cmd);
				/// @brief RenderDeferredLighting : passe fullscreen qui lit le G-buffer +
				/// lumieres/ombres/IBL du set global et ecrit le HDR.
				void RenderDeferredLighting(NkICommandBuffer *cmd, ::nkentseu::NkTextureHandle texA,
											::nkentseu::NkTextureHandle texN, ::nkentseu::NkTextureHandle texE,
											::nkentseu::NkTextureHandle texD);
				/// @brief FlushForwardRest : tout le reste en FORWARD par-dessus le HDR
				/// (skybox, instancies, skins, grille, transparents, debug).
				void FlushForwardRest(NkICommandBuffer *cmd);

				// ── OVERLAYS 3D APRES LE POST-PROCESS (facon Blender) ───────────
				/// @brief PROBLEME RESOLU : le fil de fer, la cage d'edition, les marqueurs et
				/// les gizmos etaient emis DANS la passe Geometry, qui ecrit le HDR
				/// (`mainColor`). Or c'est ce meme HDR que lit le bright-pass du bloom :
				/// les traits d'editeur etaient donc bloomes PAR CONSTRUCTION, et un halo
				/// entourait chaque arete. Blender ne fait pas cela : ses overlays sont
				/// composites APRES le rendu, donc jamais soumis aux effets d'image.
				///
				/// Ils sont desormais emis par FlushOverlay3D dans une passe dediee,
				/// placee apres tonemap/TAA/FXAA. La profondeur de la scene y est
				/// rattachee : un overlay depth-teste reste correctement occulte.
				///
				/// NK_OVERLAY_IN_BLOOM=1 restaure l'ancien chemin (overlays dans
				/// Geometry) : utile pour comparer, et comme filet si un backend se
				/// comportait mal avec la passe supplementaire.
				void SetOverlayAfterPost(bool on) {
					mOverlayAfterPost = on;
				}

				/// @brief Dit si les surimpressions se dessinent après les post-traitements.
				/// @return Vrai si oui.
				bool IsOverlayAfterPost() const {
					return mOverlayAfterPost;
				}

				// ── VECTEURS DE MOUVEMENT PAR PIXEL (17/09/2026) ────────────────
				// Redessine les OPAQUES dans une cible RG16F en n'ecrivant que le
				// deplacement a l'ecran de chaque pixel entre l'image -1 et l'image
				// courante, en fraction d'ecran (UV).
				//
				// UNE PASSE DEDIEE, ET NON UNE CIBLE DE PLUS SUR `Geometry`. Le
				// choix se paie d'un dessin supplementaire de la geometrie opaque,
				// et il s'achete trois choses : aucun nuanceur d'objet existant
				// n'est touche (donc aucune des applications n'est mise en jeu, ni
				// le palier du cache NkSL), la passe se mesure SEULE, et elle
				// s'eteint seule. Le cout est mesure, pas suppose.
				//
				// ⚠️ Ne fait RIEN a la premiere image : sans image -1, un vecteur
				// calcule contre une matrice identite serait une aberration plein
				// ecran, et le consommateur n'aurait aucun moyen de le savoir.
				// void FlushMotionVectors(NkICommandBuffer *cmd, NkRenderPassHandle rp); //
				/**
				 * @brief La passe des vecteurs de mouvement (voir ci-dessus).
				 * @param cmd Le tampon de commandes de la passe « MotionVectors ».
				 * @param rp Le RP de cette passe (sa cible : RG16F, ou RGBA16F avec le masque).
				 * @param foliageMask (02/12/2026) Faux (le defaut) : le nuanceur Motion, la passe
				 * d'avant au bit. Vrai : la cible est en RGBA16F et chaque dessin ecrit aussi le MASQUE DU FEUILLAGE en
				 * .b (MotionFeuillage, 1, pour un gabarit Foliage, sous-maillage par sous-maillage ; MotionMasque, 0,
				 * pour tout autre), que lit le TAA du feuillage (PP_TAAF, NkPostProcessStack::TAAMasqueFeuillage).
				 */
				void FlushMotionVectors(NkICommandBuffer *cmd, NkRenderPassHandle rp, bool foliageMask = false);

				/// @brief (20/11/2026) LA PRE-PASSE DES REFLETS DANS L'ECRAN (passe SsrGeo, apres Geometry) :
				/// redessine les SEULS dessins candidats (gabarit PBR, rugosite du dessin < 0,8 ou carte ORM) avec la
				/// variante PBRSsrGeo (pbr.frag.nksl, NK_PBR_SSR_GEO) : normale en octaedre, rugosite, poids du reflet.
				/// Profondeur LUE (LESS_EQUAL), jamais ecrite : le nuanceur de sommets est celui du rendu (PBRSsrP), la
				/// profondeur retombe au bit. Les jeux d'objets sont ceux que FlushOpaque a remplis pour CETTE image
				/// (retenus si SetSsrGeo(true)). Une pre-passe COMPLETE (comme MotionVectors) coute 2,3 a 2,5 ms sur la
				/// maison (journaux du -15) : plus que tout le budget, d'ou la restriction.
				void SetSsrGeo(bool active) {
					mSsrGeoActive = active;
				}

				/// @brief LA CIBLE DES REFLETS EN SECONDE SORTIE DE GEOMETRY (le chemin par defaut de NK_SSR=1) : le
				/// pipeline PBR opaque et ceux des gabarits PBR / archviz opaques declarent une seconde cible ecrite
				/// (la
				/// variante PBRSsrP y sort normale, rugosite et poids). A poser AVANT la creation des pipelines. Limite
				/// connue : une passe miroir (une seule cible) ne peut plus reprendre ces pipelines -- reflets plans et
				/// reflets dans l'ecran ne vont pas ensemble dans ce mode.
				void SetSsrMrt(bool active);
				/**
				 * @brief (02/12/2026) Les reflets dans l'ecran allumes ou eteints EN COURS DE ROUTE : detruit
				 * les pipelines dessines dans la passe Geometry (PBR et ses variantes blendees, peau, instances, ciel,
				 *        grille, contour toon, differe, pre-passe SsrGeo ; ils se recreent paresseusement contre la
				 * passe neuve), relit le nuanceur PBR (la variante vient d'etre posee ou retiree), pose la seconde
				 * sortie et reinitialise les pipelines du systeme de materiaux. Le jeu global, les maillages, les
				 * materiaux et les reglages (ciel, grille, matcap, contours...) restent.
				 * @param mrt La cible des reflets en seconde sortie de Geometry (comme SetSsrMrt).
				 * @note L'appelant (NkRendererImpl::BasculerReflets) attend la fin du GPU AVANT, et reconstruit le
				 * graphe APRES. Sans effet avant Init.
				 */
				void RebuildForSsr(bool mrt);

				/**
				 * @brief Les liaisons 32 a 35 (cibles des reflets) existent-elles dans le jeu global cree par
				 * Init ?
				 * @return Vrai sous Vulkan, ou si elles ont ete demandees (RequestSsrBindings) sur un dorsal qui les a.
				 */
				bool SsrBindingsPresent() const noexcept {
					return mSsrBindingsCreated;
				}

				/// @brief Dessine la géométrie nécessaire aux reflets en espace écran.
				/// @param cmd Liste de commandes.
				/// @param rp Passe de rendu.
				void FlushSsrGeo(NkICommandBuffer *cmd, NkRenderPassHandle rp);

				/// @brief Emet les overlays 3D. A appeler UNIQUEMENT depuis la passe dediee.
				void FlushOverlay3D(NkICommandBuffer *cmd);

				/// @brief Surcharge render-to-texture : utilise renderPass au lieu du RP Geometry du graph.
				void Flush(NkICommandBuffer *cmd, NkRenderPassHandle renderPass);

				/// @brief Flush la queue actuelle dans un RT donne, avec une matrice mirror
				/// pre-multipliee a chaque transform de drawcall. Utilise par
				/// NkPlanarReflectionSystem pour la passe miroir auto. Ne consomme
				/// PAS les queues (les memes drawcalls seront re-flushed par Flush
				/// principal) et ne reset PAS mInScene.
				/// mirrorMat : typiquement diag(1,-1,1,1) pour un sol Y=0.
				/// mirrorViewProj : viewProj mirror passe au shader via uCam pour
				/// l'echantillonnage RT cote materiau reflechissant. Optionnel.
				/// clipPlane = (Nx, Ny, Nz, d) : si ||N|| > 0, les drawcalls dont
				/// le centre AABB verifie dot(N, center) + d <= 0 sont skip
				/// (utilise par PlanarReflection pour ne miroirser que les objets
				/// du cote actif du plan ; le sol lui-meme et les objets de l'autre
				/// cote sont exclus).
				/// (09/12/2026) planPbr : le plan (clipPlane) part avec CHAQUE dessin opaque, dans la colonne 3
				/// de normalMatrix (le PBR n'en lit que la 3x3) ; pbr.vert / pbr.frag y lisent un plan QUELCONQUE
				/// (dé-miroir, camera reflechie, coupe au plan, distance au plan en alpha). Faux : le chemin d'avant
				/// (le
				/// plan y = 0), au bit.
				void FlushIntoRT(NkICommandBuffer *cmd, NkRenderPassHandle renderPass, const NkMat4f &mirrorMat,
								 const NkMat4f &mirrorViewProj, const NkVec4f &clipPlane = {0.f, 0.f, 0.f, 0.f},
								 bool planPbr = false);

				/// @brief Renvoie true entre BeginScene et le Flush principal.
				bool IsInScene() const {
					return mInScene;
				}

				/// @brief Override mCtx.mirrorViewProj depuis l'exterieur (NkPlanarReflection
				/// System notamment) : permet d'injecter la viewProj miroir dans le
				/// CameraUBO sans toucher au context utilisateur. Utile pour les
				/// materiaux qui samplent un RT planar via screen-UV (ReflFloor).
				void SetMirrorViewProj(const NkMat4f &m) {
					mCtx.mirrorViewProj = m;
				}

				/// @brief Phase M.2 : Material Parameter Collection (pool de params
				/// partages, set=0 binding=25). Bind l'UBO dans tous les global
				/// set rings. Si nullptr, le binding=25 reste invalide -> les
				/// shaders qui en dependent ne fonctionnent pas (mais ceux qui
				/// ne le declarent pas continuent de tourner normalement).
				void SetMaterialCollection(class NkMaterialCollection *mpc);

				/// @brief Phase H.6 : injecter le NkVoxelAOSystem. Bind immediatement
				/// la texture 3D voxel au binding=27 sur tous les sets du ring.
				/// Le pre-bind du Init est skip car mVoxelAO=nullptr a ce moment.
				void SetVoxelAO(class NkVoxelAOSystem *vao);

				/// @brief (10/11/2026) SONDES D'IRRADIANCE (NkSondesIrradiance, cuites par le traceur) : leur
				/// texture 3D au binding 1 (a cote de la grille voxel, binding 27), et l'UBO camera porte
				/// leur grille (probeMin = premiere sonde + pas, probeMax = derniere sonde + mode :
				/// voir NkSondes.glsli). Texture invalide : eteintes. Sans appel, RIEN ne change.
				/// (09/12/2026) `cardSlices` : les tranches de la CARTE DE LUMIERE rangees apres les sondes dans la
				/// meme
				/// texture (NkLightMap.h) ; 0 : aucune, rien ne change.
				/// `reflets` : les sondes de REFLET rangees apres la carte, 2 tranches chacune (NkReflectionProbes.h) ;
				/// 0 :
				/// aucune.
				void SetSondes(NkTextureHandle tex, NkSamplerHandle samp, const NkVec4f &first,
							   const NkVec4f &lastOne, float32 cardSlices = 0.f, float32 reflets = 0.f);

				/// @brief (09/12/2026) LE POIDS DU REFLET AMBIANT (sondes, ciel, cones, reflets dans l'ecran et
				/// plans) : vrai, F0 x A + B, la reflectance du lobe GGX de la table (A et B integrent deja le Fresnel)
				/// ; faux, Fi x A + B d'avant (le Fresnel compte deux fois au rasant). uCam.reflectionFlags.y. Sans
				/// appel : faux, rien ne change.
				void SetReflectionWeightF0(bool f0) {
					mReflectionWeightF0 = f0;
				}

				/// @brief (09/12/2026) LA TABLE (A, B) DU TRACEUR (NkEnvironmentSystem::SetTracerBrdfTable) :
				/// vrai, la table integre l'ombrage de Smith exact du traceur (la table d'avant, Karis k = a/2, rendait
				/// F0 x A + B de 6 a 22 % trop bas au rasant) ; faux, la table d'avant. Sans environnement : rien.
				void SetTracerBrdfTable(bool tracer);

				// (12/11/2026) LE MSAA : les echantillons de la passe Geometry (le graphe le dit a sa construction) ;
				// 1 : rien ne change.
				/// @brief Fixe le nombre d'échantillons de la passe de géométrie.
				/// @param n Nombre.
				void SetSceneSamples(uint32 n) {
					mSceneSamples = n < 1 ? 1u : n;
				}

				/// @brief Le nombre d'échantillons de la passe de géométrie.
				/// @return Le nombre.
				uint32 SceneSamples() const {
					return mSceneSamples;
				}

				/// @brief Dit si les sondes sont actives.
				/// @return Vrai si oui.
				bool ActiveProbes() const {
					return mActiveProbes;
				}

				/// @brief (20/11/2026) LES REFLETS DANS L'ECRAN (variante PBRSsr, Include/NkSsr.glsli) :
				/// les quatre cibles de l'image PRECEDENTE (SsrCouleur, SsrNiv1-3 : bindings 32 a 35 du jeu global),
				/// la viewProj reelle de cette image, et les parametres (voir NkSsr.glsli : ssrParams, ssrParams2).
				/// Appele par NkRendererImpl dans la passe Geometry, AVANT Flush ; les cibles se lient au debut de
				/// Flush, avant que le jeu ne soit lie (Vulkan : pas de mise a jour d'un jeu deja lie). Sans appel,
				/// ou apres SsrCut : les champs a zero (le nuanceur PBR par defaut ne les lit pas).
				void SetSsr(const NkTextureHandle targets[4], const NkMat4f &prevViewProj, const NkVec4f &params,
							const NkVec4f &params2);

				/// @brief Coupe les reflets en espace écran.
				void SsrCut() {
					mSsrActive = false;
				}

				/**
				 * @brief Demande, hors Vulkan, les liaisons 32 a 35 du jeu global (les cibles des reflets dans
				 * l'ecran).
				 * @param enabled Vrai si les reflets seront actifs (NkRendererImpl::Init le decide avant d'appeler Init).
				 * @note (02/12/2026) A appeler AVANT Init : le jeu global se cree dans Init (apres, sans effet
				 *       jusqu'au prochain Init). Sous Vulkan les liaisons existent toujours, comme avant. Sans appel :
				 *       faux, et le jeu global des autres dorsaux reste celui d'avant, au binding pres (PV3DE, et toute
				 *       application qui ne demande pas les reflets). SetSsr suit la meme garde.
				 */
				void RequestSsrBindings(bool enabled) noexcept {
					mSsrBindingsRequested = enabled;
				}

				/**
				 * @brief Le signe du Y de l'ecran du dorsal : +1 si la premiere ligne de pixels est en HAUT (Vulkan,
				 * Metal, DX11, DX12), -1 si elle est en bas (OpenGL). Le seul endroit qui connait cette convention.
				 * @return +1 ou -1 ; -1 sans device (OpenGL, le defaut historique de ce fichier).
				 * @note (01/12/2026) Lu par le ciel SEUL (yFlipNDC), pour passer d'un point de l'ecran (NDC) a
				 * son pixel : pixelY = (0,5 - 0,5 x signe x ndc.y) x H. (02/12/2026) La premiere version de
				 * cette note disait « et par les reflets dans l'ecran (ssrParams.y) » : REFUTE par la mesure
				 * (critere_ssr19, mutation NK_SSR_SIGNE) : sous OpenGL la geometrie de la scene est deja retournee a la
				 * compilation (flip_vert_y), ses cibles sont donc dans le meme sens que sous Vulkan ; seul le nuanceur
				 * plein ecran du ciel ne l'est pas. Le signe des reflets est NK_SSR_SIGNE seul (NkRendererImpl.cpp,
				 * NkSsrSignY), +1 par defaut sur tous les dorsaux.
				 */
				float32 ScreenYSign() const noexcept;

				/// @brief Render des opaques castShadow=true depuis la perspective de la
				/// lumiere (lightVP = lightProj * lightView), dans le FBO shadow
				/// currentement bindé. Appele par NkShadowSystem dans la passe
				/// Shadows du RenderGraph. Reutilise mUBOObject pour le model.
				void RenderShadowPass(NkICommandBuffer *cmd, const NkMat4f &lightVP);

				/// @brief Variante DISTANCE LINEAIRE (faces omni dont la lumiere a choisi ce
				/// mode, cf. NkLightDesc.pointShadowLinear) : le fragment ecrit
				/// dist(monde, lumiere)/portee au lieu de la profondeur projetee.
				/// posFar = {position lumiere, portee}. V1 : tous les casters passent
				/// par le pipeline lineaire de base (l'alpha-test perd son decoupage)
				/// et les INSTANCIES ne deposent pas encore dans ces faces : a
				/// decliner si le besoin apparait.
				void RenderShadowPassLinear(NkICommandBuffer *cmd, const NkMat4f &lightVP, const NkVec4f &posFar);

				/// @brief AABB monde englobant TOUS les casters d'ombre de la frame courante
				/// (mShadowCasters + mInstanced). Utilise par NkVirtualShadowMaps pour
				/// auto-fitter la cascade directionnelle a la scene (couverture complete
				/// + resolution optimale, sans clipping ni swimming). Fallback [-1,1]^3
				/// si aucun caster.
				NkAABB GetShadowCasterBounds() const;

				/// @brief EMPREINTE des casters d'ombre de la frame (pose + identite de
				/// chacun). Change des qu'un objet bouge, apparait ou disparait :
				/// c'est le signal qui permet a NkVirtualShadowMaps d'invalider son
				/// cache. Sans lui, le cache ne surveillait que les LUMIERES et une
				/// ombre restait figee a l'ancienne place de son objet.
				uint64 GetShadowCasterStamp() const {
					return mShadowStamp;
				}

				/// @brief (21/12/2026) Combien de fois, depuis le depart, une passe s'est arretee faute de bloc d'objet
				///        (0
				/// attendu : voir AvailableObjects). Chaque fois, un dessin au moins manque a l'image.
				uint32 GetRefusedObjects() const {
					return mRefusedObjects;
				}

				/// @brief Nombre d'objets que la passe d'ombre va reellement dessiner.
				/// Zero ici avec des slots alloues = l'atlas se remplit de vide.
				/// (08/10/2026) Les maillages a squelette qui projettent en font partie.
				uint32 GetShadowCasterCount() const {
					uint32 n = (uint32)mShadowCasters.Size();
					for (const auto &dc : mSkinned) {
						n += SkinnedCastsShadow(dc) ? 1u : 0u;
					}
					return n;
				}

				// ── Stats frustum culling (frame en cours de soumission) ────────
				/// @brief Opaque : cull au Submit (les casters d'ombre sont collectes
				/// AVANT le cull). Instancie : cull par batch au Flush (la passe
				/// shadow itere mInstanced complet ; la passe miroir ne cull pas).
				struct NkCullStats {
						uint32 opaqueSubmitted = 0; ///< Objets opaques soumis.
						uint32 opaqueCulled = 0; ///< Objets opaques écartés hors champ.
						uint32 instancedBatches = 0; ///< Lots d'objets répétés.
						uint32 instancedCulled = 0; ///< Lots écartés hors champ.
						/// @brief SOUMISSIONS DONT L'ETENDUE N'A PAS ETE RENSEIGNEE.
						/// `NkAABB` naît INVERSEE (min=+1e30, max=-1e30) et `Submit`
						/// cull dessus : un appelant qui oublie `dc.aabb` voit donc
						/// sa geometrie ECARTEE EN SILENCE. Ce compteur existe pour
						/// repondre a « combien d'objets disparaissent aujourd'hui
						/// sans que personne ne le sache », avant de decider quoi
						/// que ce soit. MESURE SEULE : il ne change aucun rendu.
						uint32 aabbNonRenseignee = 0;
				};

				/// @brief Une etendue est NON RENSEIGNEE si elle est restee inversee. Ce
				/// n'est pas la meme chose qu'une etendue VIDE mais coherente
				/// (min == max, un point) : celle-la a ete ecrite par quelqu'un.
				static bool AABBNonRenseignee(const NkAABB &b) noexcept {
					return b.min.x > b.max.x || b.min.y > b.max.y || b.min.z > b.max.z;
				}

				/// @brief Les compteurs d'élimination de la dernière image.
				/// @return Les compteurs.
				const NkCullStats &GetCullStats() const noexcept {
					return mCullStats;
				}

				/// @brief Acces au scene context courant (pour NkShadowSystem qui a besoin
				/// de la light direction + camera frustum pour le fitting).
				const NkSceneContext &GetSceneContext() const noexcept {
					return mCtx;
				}

				// ── TAA (Phase L, 2026-07-30) ─────────────────────────────────
				/// @brief Jitter de projection SUB-PIXEL : a chaque frame la projection est
				/// decalee d'une fraction de pixel (suite de Halton 2,3 sur 8 phases).
				/// Seul, ce decalage est invisible (il reste dans le pixel) ; combine
				/// a l'accumulation temporelle du TAA il realise un vrai
				/// super-echantillonnage, la ou le FXAA ne fait que flouter un
				/// contraste. Sans TAA actif, laisser a false.
				void SetTAAJitterEnabled(bool e) noexcept {
					mTAAJitter = e;
				}

				/// @brief Dit si la gigue de l'anticrénelage temporel est active.
				/// @return Vrai si oui.
				bool IsTAAJitterEnabled() const noexcept {
					return mTAAJitter;
				}

				/// @brief (08/12/2026) LA PHASE DE LA GIGUE, posee de l'exterieur : la sortie transparente de
				/// NKCraft (fond noir puis fond blanc, HostOutTick) rejoue la MEME suite de gigue a chaque passe, sinon
				/// les deux images echantillonnent autrement les frontieres internes et l'alpha reconstruit
				/// (a = 1 - (blanc - noir)) sort partiel a l'interieur. BeginScene incremente AVANT l'usage :
				/// SetTAAJitterIndex(0) => la premiere image rendue ensuite prend la phase 1.
				void SetTAAJitterIndex(uint32 idx) noexcept {
					mTAAJitterIdx = idx;
				}

				/// @brief La phase courante de la gigue.
				/// @return La phase.
				uint32 GetTAAJitterIndex() const noexcept {
					return mTAAJitterIdx;
				}

				/// @brief (25/11/2026) E1, L'AGRANDISSEMENT TEMPOREL (NkTAAVersion.h, NK_AGRANDIR) : la scene
				/// est rendue a la taille CALCULEE (w x h), plus petite que celle d'OnResize ; la gigue s'exprime en
				/// pixels calcules et parcourt `phases` phases de Halton (2, 3) au lieu de 8 ; le viewport de la camera
				/// (UBO) suit la taille calculee. (0, 0, 8) = le chemin d'avant, a l'identique.
				void SetRenderSize(uint32 w, uint32 h, uint32 phases) noexcept {
					mRenderW = w;
					mRenderH = h;
					mTAAPhases = phases > 0u ? phases : 8u;
				}

				/// @brief la gigue SEULE de l'image (translation en NDC : [3][0], [3][1] ; identite sans gigue)
				const NkMat4f &GetRenderJitter() const noexcept {
					return mRenderJitter;
				}

				/// @brief Matrices EXACTEMENT celles utilisees pour rendre la frame courante
				/// (jitter TAA ET correction clip-Z [0,1] par backend comprises). Le
				/// TAA doit reprojeter avec ces matrices-la : les recalculer depuis la
				/// camera dupliquerait ces deux corrections et derivereait
				/// silencieusement (la profondeur lue vient de CETTE projection).
				const NkMat4f &GetRenderViewProj() const noexcept {
					return mRenderViewProj;
				}

				/// @brief (20/11/2026) la PROJECTION reellement utilisee (clip-Z et jitter compris) : les reflets dans
				/// l'ecran en tirent la profondeur lineaire (w = proj[3][2] / (d + proj[2][2]))
				const NkMat4f &GetRenderProj() const noexcept {
					return mRenderProj;
				}

				/// @brief L'inverse de la matrice vue-projection employée au rendu.
				/// @return La matrice.
				const NkMat4f &GetRenderInvViewProj() const noexcept {
					return mRenderInvViewProj;
				}

				// ── Le meme couple SANS le jitter (17/09/2026) ───────────────────
				/// @brief L'historique du TAA est ecrit par TAA_Store a la position PIXEL, pas
				/// sur la grille jittee : le lire demande donc des UV NON jittes.
				/// `pp_taa.frag.nksl` le dit en tete de fichier (« les deux matrices
				/// sont DE-JITTREES : le jitter ne doit pas entrer dans la
				/// correspondance geometrique, seulement dans l'echantillonnage »), et
				/// le C++ lui envoyait les matrices JITTEES. Ces accesseurs existent
				/// pour trancher par la MESURE plutot que par le raisonnement ; ils ne
				/// sont consommes que sous NK_TAA_DEJITTER=1, donc inertes par defaut.
				/// ⚠️ Ils ne conviennent PAS a la reconstruction de position monde du
				/// rendu differe, qui lit une profondeur produite par la projection
				/// JITTEE : celle-la doit continuer d'utiliser les accesseurs du dessus.
				const NkMat4f &GetRenderViewProjNoJitter() const noexcept {
					return mRenderViewProjNoJitter;
				}

				/// @brief (28/11/2026) l'origine flottante (NkRenderer::ShiftHistory) : la vue x projection
				/// de l'image d'avant, que BeginScene archive pour les vecteurs de mouvement, passe dans le nouveau
				/// repere (VP x Translation(d)) ; appele entre deux images, avant BeginScene.
				void ShiftHistory(const math::NkVec3f &d) noexcept {
					const NkMat4f t = NkMat4f::Translation(d);
					mRenderViewProjNoJitter = mRenderViewProjNoJitter * t;
					mPrevRenderViewProjNoJitter = mPrevRenderViewProjNoJitter * t;
					mSsrPrevViewProj = mSsrPrevViewProj * t;
				}

				/// @brief La même inverse sans la gigue.
				/// @return La matrice.
				const NkMat4f &GetRenderInvViewProjNoJitter() const noexcept {
					return mRenderInvViewProjNoJitter;
				}

				/// @brief Accesseurs pour NkVirtualShadowMaps (ring UBO multi-frame).
				uint32 GetFrameSlot() const noexcept {
					return mFrameSlot;
				}

				/// @brief Le nombre d'images en vol.
				/// @return Le nombre.
				uint32 GetFramesInFlight() const noexcept {
					return mFramesInFlight;
				}

				// ── Submit ───────────────────────────────────────────────────────────
				/// @brief Soumet un tracé.
				/// @param dc Le tracé.
				void Submit(const NkDrawCall3D &dc);
				/// @brief Soumet plusieurs tracés.
				/// @param dcs Les tracés.
				/// @param count Leur nombre.
				void SubmitMany(const NkDrawCall3D *dcs, uint32 count);
				/// @brief Soumet un tracé répété.
				/// @param dc Le tracé.
				void SubmitInstanced(const NkDrawCallInstanced &dc);
				/// @brief Soumet un tracé déformé par des os.
				/// @param dc Le tracé.
				void SubmitSkinned(const NkDrawCallSkinned &dc);
				/// @brief Soumet un tracé déformé avec une teinte imposée.
				/// @param dc Le tracé.
				/// @param tint Teinte.
				/// @param alpha Opacité.
				void SubmitSkinnedTinted(const NkDrawCallSkinned &dc, NkVec3f tint, float32 alpha = 1.f);

				/// @brief Active ou coupe l'affichage en fil de fer.
				/// @param e Vrai pour l'activer.
				void SetWireframe(bool e) {
					mWireframe = e;
				}

				/// @brief Dit si le fil de fer est actif.
				/// @return Vrai s'il l'est.
				bool IsWireframe() const {
					return mWireframe;
				}

				// ── WIREFRAME N-GON (sans diagonales de triangulation) ──────────────
				/// @brief Le wireframe RASTERISEUR (SetWireframe) ne connait que des triangles : il
				/// dessine donc la DIAGONALE de chaque quad, ce que Blender ne montre pas.
				/// Ce mode-ci remplace le rendu des maillages opaques/instancies/skinnes par
				/// un BATCH PERSISTANT d'aretes N-GON fourni par l'application
				/// (SetNgonWireLines) : les aretes d'une primitive sont calculees UNE fois
				/// (quadify) puis re-emises pour chacune de ses instances, et le buffer GPU
				/// n'est reecrit que pour les objets dont la transform a change.
				/// LIMITE INTRINSEQUE (vraie aussi dans Blender) : un maillage purement
				/// TRIANGULE n'a aucune diagonale a cacher : toutes ses aretes sont reelles.
				void SetNgonWireframe(bool e) {
					mNgonWire = e;
				}

				/// @brief Dit si le fil de fer des polygones est actif.
				/// @return Vrai s'il l'est.
				bool IsNgonWireframe() const {
					return mNgonWire;
				}

				/// @brief Batch complet (vertices = { x,y,z, r,g,b,a }, stride 28) : (re)cree le buffer.
				void SetNgonWireLines(const float *verts, uint32 vertexCount);
				/// @brief Mise a jour PARTIELLE d'une tranche (un objet qui a bouge) : aucune
				/// reconstruction du reste du batch.
				void UpdateNgonWireLines(const float *verts, uint32 firstVertex, uint32 vertexCount);
				/// @brief Oublie le fil de fer des polygones.
				void ClearNgonWire();

				/// @brief Mode de shading (indépendant du wireframe) : 0=RENDERED (PBR éclairé),
				/// 1=SOLID/UNLIT (plat, phare caméra, sans lumières de scène). Écrit dans
				/// le CameraUBO (uCam.viewMode) et consommé par pbr.frag.
				void SetViewMode(int32 m) {
					mViewMode = m;
				}

				/// @brief Le mode d'affichage.
				/// @return Le numéro du mode.
				int32 ViewMode() const {
					return mViewMode;
				}

				// MatCap (mode SOLID/WIREFRAME) : index 0..29 dans l'ATLAS des 30 boules
				// generees par NkMatcapLibrary (basiques, ceramiques, damiers de controle
				// des normales et des reflexions, argiles, jade/resine/nacre/peau, metaux
				// dont un anisotrope brosse, toon). NkMatcapLibrary::Name(id) donne le nom
				// affichable, et GenerateBall() la vignette pour un selecteur d'interface.
				static const int32 kMatcapCount = 34; ///< 30 Blender + 4 historiques (fin d'atlas)

				/// @brief Choisit la capture de matière.
				/// @param id Son numéro.
				void SetMatcap(int32 id) {
					mMatcapId = ((id % kMatcapCount) + kMatcapCount) % kMatcapCount;
				}

				/// @brief La capture de matière choisie.
				/// @return Son numéro.
				int32 Matcap() const {
					return mMatcapId;
				}

				/// @brief Remplace À CHAUD la boule matcap texture (preset Chrome/binding 28) par une
				/// texture chargée par l'utilisateur (.exr/.png décodé). tex invalide -> revient
				/// à la boule chrome générée. Rebinde tous les sets globaux immédiatement.
				void SetMatcapTexture(NkTextureHandle tex);

				/// @brief Contrôle de la force du terme ambient IBL (0=aucun, 1=complet).
				/// Défaut 0.3 : réduit le blanchiment par le ciel procédural.
				void SetIBLStrength(float32 s) {
					mIBLStrength = s;
				}

				/// @brief Couleur de l'ambiance (pendant du « World > Color » de Blender).
				/// L'intensite dit COMBIEN la scene recoit de son environnement,
				/// celle-ci dit DE QUELLE TEINTE. Blanc = neutre.
				void SetIBLColor(const NkVec3f &c) {
					mIBLColor = c;
				}

				/// @brief La couleur de l'éclairage ambiant.
				/// @return La couleur.
				NkVec3f GetIBLColor() const {
					return mIBLColor;
				}

				/// @brief Ambiance issue de l'environnement (ciel / HDRI) plutot que d'une
				/// couleur unie. Faux = aplat parfait, comme le monde par defaut de
				/// Blender.
				void SetIBLUseEnv(bool on) {
					mIBLUseEnv = on;
				}

				/// @brief A APPELER APRES avoir change d'environnement (ciel regenere,
				/// HDRI charge). Les cubemaps sont RECREEES a cette occasion, et les
				/// jeux de descripteurs pointent encore sur les anciennes : sans ce
				/// rafraichissement, le changement reste invisible.
				void RefreshEnvironmentBindings() {
					if (mRebindGlobals)
						mRebindGlobals();
				}

				/// @brief Dit si l'éclairage ambiant vient de l'environnement.
				/// @return Vrai si oui.
				bool GetIBLUseEnv() const {
					return mIBLUseEnv;
				}

				/// @brief Phase N v0.5 : active/desactive le rendu de la skybox HDR en
				/// background. Necessite un NkEnvironmentSystem charge (HDR ou
				/// procedural) pour avoir un cubemap a sampler.
				void SetSkyboxEnabled(bool e) {
					mDrawSkybox = e;
				}

				/// @brief Dit si le ciel est affiché.
				/// @return Vrai si oui.
				bool IsSkyboxEnabled() const {
					return mDrawSkybox;
				}

				/// @brief LUMINOSITE DU CIEL AFFICHE : grandeur PROPRE, distincte de
				/// l'intensite d'ambiance (SetIBLStrength).
				///
				/// Le shader Skybox multipliait son echantillon par iblStrength.
				/// Or celle-ci vaut 0.05 par defaut, valeur choisie pour que
				/// l'ambiance ne delave pas les objets : le ciel etait donc dessine
				/// a 5 % de sa luminosite, donc quasi noir. Il paraissait absent
				/// alors qu'il etait correctement genere et rendu (constate par
				/// Rihen). « Combien l'environnement ECLAIRE » et « a quel point le
				/// ciel SE VOIT » sont deux grandeurs differentes ; les faire porter
				/// par le meme nombre rendait l'une des deux inutilisable.
				void SetSkyIntensity(float32 s) {
					mSkyIntensity = s;
				}

				/// @brief L'intensité du ciel.
				/// @return L'intensité.
				float32 GetSkyIntensity() const {
					return mSkyIntensity;
				}

				// ── LE CIEL VISIBLE, EVALUE EN TEMPS REEL ──────────────────
				/// @brief Ces parametres descendent au shader Skybox a CHAQUE image, dans
				/// leur propre bloc (binding 29). Les changer est donc IMMEDIAT :
				/// aucune convolution, aucune regeneration.
				///
				/// C'est ce qui rend le ciel ANIMABLE : nuages qui defilent, cycle
				/// jour/nuit, lunes qui se levent. La cuisson en cubemaps reste,
				/// mais elle ne sert plus qu'a l'ECLAIRAGE (irradiance et reflets),
				/// qui est le seul calcul qui la justifie.
				///
				/// Le meme NkSkyParams sert aux deux chemins : c'est voulu. Deux
				/// descriptions separees d'un meme ciel finiraient par diverger.
				void SetSkyParams(const NkSkyParams &p) {
					mSkyParams = p;
				}

				/// @brief Les paramètres du ciel.
				/// @return Les paramètres.
				const NkSkyParams &GetSkyParams() const {
					return mSkyParams;
				}

				/**
				 * @brief La carte du soleil voilé par les nuages, liée à la prise du motif de lumière 7.
				 * @details Rend une texture invalide si l'application occupe déjà cette prise : ses motifs passent
				 *          avant les ombres des nuages.
				 * @return La texture, à écrire par CastCloudShadow.
				 */
				NkTextureHandle AcquireCloudShadow();

				/// @brief Rend la prise du motif 7 : plus de nuages.
				void ReleaseCloudShadow();

				/**
				 * @brief Écrit la carte du soleil voilé, dans la passe « CloudShadow ».
				 * @param cmd Le tampon de commandes.
				 * @param renderPass La passe de rendu ouverte.
				 */
				void CastCloudShadow(NkICommandBuffer *cmd, NkRenderPassHandle renderPass);

				/// @brief Dit si la pluie (NkSceneRain) a besoin de ses passes : elle tombe, ou le sol n'est pas sec.
				/// @return Vrai si le graphe doit les porter.
				bool RainPresent() const {
					return mRainEnabled && (NkSceneRain().Active() || mRain.Present());
				}

				/**
				 * @brief Dit si ce rendu montre la pluie de la scène (oui par défaut).
				 * @details NkSceneRain() vaut pour tout le processus : un rendu d'à côté, comme l'aperçu d'une matière en
				 *          studio, s'en retire ici.
				 * @param enabled Faux : ni gouttes, ni voile, ni sol mouillé.
				 */
				void SetRainEnabled(bool enabled) {
					mRainEnabled = enabled;
				}

				/**
				 * @brief Lie la carte de l'abri de la pluie à la prise du motif de lumière 6, ou la rend.
				 * @param wanted Vrai pour la lier ; un motif posé par l'application dans cette prise l'emporte.
				 */
				void BindRainShelter(bool wanted);

				/**
				 * @brief Dessine la scène vue d'en haut, le long de la pluie (la passe de rendu est ouverte ici).
				 * @param cmd Le tampon de commandes.
				 */
				void CastRainShelter(NkICommandBuffer *cmd);

				/**
				 * @brief Dessine les gouttes, les éclaboussures et le voile, dans la passe « Rain ».
				 * @param cmd Le tampon de commandes.
				 * @param depth La profondeur de la scène.
				 * @param width Largeur de la cible.
				 * @param height Hauteur de la cible.
				 * @param renderPass La passe de rendu ouverte.
				 */
				void DrawRain(NkICommandBuffer *cmd, NkTextureHandle depth, uint32 width, uint32 height,
							  NkRenderPassHandle renderPass);

				/**
				 * @brief Calcule les nuages en volume (NkSceneClouds) de la vue courante, dans la passe « Clouds ».
				 * @details La scène doit être ouverte (BeginScene). Rien ne se passe sans ciel procédural affiché : une
				 *          image HDRI porte déjà ses nuages.
				 * @param cmd Le tampon de commandes.
				 * @param target La cible de la passe ; la passe Geometry qui suit la pose sur le ciel.
				 * @param width Largeur de la cible.
				 * @param height Hauteur de la cible.
				 * @param renderPass La passe de rendu ouverte.
				 */
				void TraceClouds(NkICommandBuffer *cmd, NkTextureHandle target, uint32 width, uint32 height,
								 NkRenderPassHandle renderPass);

				/// @brief LE CIEL VISIBLE VIENT-IL D'UNE IMAGE plutot que d'un modele ?
				/// Vrai pour un HDRI : l'image vient d'un fichier, elle ne peut pas
				/// etre calculee, le shader lit alors la cubemap telle quelle.
				///
				/// C'est un choix de RENDU, pas une propriete du ciel : il n'a donc
				/// rien a faire dans NkSkyParams, qui decrit un ciel PROCEDURAL et
				/// sert aussi a la cuisson CPU.
				void SetSkyFromCubemap(bool on) {
					mSkyFromCubemap = on;
				}

				/// @brief Dit si le ciel vient d'une carte cubique.
				/// @return Vrai si oui.
				bool IsSkyFromCubemap() const {
					return mSkyFromCubemap;
				}

				/// @brief Grille infinie style Blender (plan y=0). Activer + configurer :
				///   grid.cellColor.w  = opacité de l'intérieur (0 = voir à travers, 1 = opaque)
				///   grid.lineColor.w  = alpha des lignes (restent visibles indépendamment)
				///   axes X rouge / Z bleu ; cellSize / majorEvery / fadeEnd réglables.
				void SetInfiniteGridEnabled(bool e) {
					mDrawGrid = e;
				}

				/// @brief Dit si la grille infinie est affichée.
				/// @return Vrai si oui.
				bool IsInfiniteGridEnabled() const {
					return mDrawGrid;
				}

				/// @brief Change les paramètres de la grille infinie.
				/// @param p Les paramètres.
				void SetInfiniteGridParams(const NkInfiniteGridParams &p) {
					mGridParams = p;
				}

				/// @brief Les paramètres de la grille infinie, modifiables.
				/// @return Les paramètres.
				NkInfiniteGridParams &GetInfiniteGridParams() {
					return mGridParams;
				}

				/// @brief La force de l'éclairage par image.
				/// @return La force.
				float32 GetIBLStrength() const {
					return mIBLStrength;
				}

				// Phase E.6 : bind une texture comme cookie 3D au slot [0..7].
				// Le `cookieIdx` dans NkLightDesc reference ce slot. Surtout
				// utile pour les SPOT lights qui projettent un motif
				// (faisceau de fenetre, lampe-torche pattern, gobo etc).
				static constexpr uint32 kMaxCookies3D = 8;	   ///< sampler2D, spot+directional
				static constexpr uint32 kMaxCookiesCube3D = 4; ///< samplerCube, point lights

				/// @brief Phase F.B.1 : taille du pool d'ObjectUBO par frame. Chaque drawcall
				/// (shadow + opaque + skinned) consume un slot. Si le total des draws
				/// d'une frame > kMaxObjectsPerFrame, on overflow et on log un warning.
				/// NkVSM v0 (2026-05-23) : avec multi-light shadows, le total scale
				/// = (4 cascades + 6*Npoint_casters + Nspot_casters) * objets +
				/// geometry pass. Pour Demo3D : 17 slots * 20 objets + 20 = 360.
				/// 1024 = marge 3x sans exploser le descriptor pool Vulkan (qui
				/// alloue maxSets=8192 et UNIFORM_BUFFER=4096 dans NkVulkanDevice).
				/// V1 future : dynamic offsets UBO (1 buffer + per-draw offset) pour
				/// scale a 10k+ draws sans alloc de descriptor sets supplementaires.
				/// Capacité INITIALE du pool object-UBO. La capacité courante
				/// (mObjectPoolCap) CROÎT dynamiquement (GrowObjectPool) quand une frame
				/// dépasse la capacité : cf. ResetFrame. Le plafond dur borne la conso
				/// mémoire ET reste sous le descriptor pool VK (bumpé en conséquence).
				static constexpr uint32 kObjectPoolInitial = 1024;
				/// @brief Plafond = 4096 : à 2 frames, 2 UBO/set → 16384 descripteurs UBO,
				/// exactement ce que le pool descriptor VK bumpé (20480) autorise.
				/// (21/12/2026) 16384, avant 4096 (dont 3 775 seulement sous Vulkan : son pool de descripteurs ne
				/// donnait que 12 288 jeux ; il en ouvre maintenant un autre, NkVulkanDevice::OuvrirDescPool). Une
				/// image
				/// compte un dessin par objet visible, plus un par porteur d'ombre. Le pool ne grandit que si une image
				/// l'a rempli.
				static constexpr uint32 kObjectPoolHardMax = 16384;
				// (16/10/2026) 224 avant : perime (ObjectUBO fait 240 octets depuis
				// wetParams), et le bloc du nuanceur Skin en fait 304 (couches de la
				// peau, zones de l'atlas). Les DEUX allocations du pool la prennent ;
				// des static_assert dans NkRender3D.cpp verifient que chaque bloc y tient.
				static constexpr uint32 kObjectUBOBytes = 304; ///< Taille du bloc de paramètres d'un objet, en octets.
				uint32 mObjectPoolCap = kObjectPoolInitial; ///< capacité courante (dynamique)
				bool mObjectPoolBloque = ///< Vrai quand le pool des blocs d'objet ne peut plus grandir.
					false; // (20/11/2026) un refus d'allocation a plafonne le pool (GrowObjectPool)
				// les blocs d'objet des projeteurs d'ombre, ecrits UNE fois par image et partages par les
				// tuiles : le premier indice du pool, par passe (0 : RenderShadowPass, 1 : RenderShadowPassLinear) ;
				// remis a kShadowNoSlots par ResetFrame
				/// @brief Valeur d'une place d'ombre non encore réservée.
				static constexpr uint32 kShadowNoSlots = 0xFFFFFFFFu;
				/// @brief Premier rang des blocs des projeteurs d'ombre, par passe.
				uint32 mShadowSlots[2] = {kShadowNoSlots, kShadowNoSlots};

				/// @brief Nombre max de bones par skeleton (taille de l'UBO bones[N],
				/// std140). DOIT matcher mat4 bones[64] dans skin.vert.vk.glsl.
				/// Squelettes plus grands : clamp cote FlushSkinned (les indices
				/// > 63 sont clampes a 63 dans le shader). 64 mat4 = 4096 octets,
				/// sous la limite UBO 16 Ko garantie partout (VK/GL/DX).
				static constexpr uint32 kMaxBonesUBO = 64;
				static constexpr uint32 kMaxInstancesUBO = 128; ///< instances/draw (cf instanced.nksl)
				/// @brief Fixe le gobo d'une lampe.
				/// @param slot Rang de la lampe.
				/// @param tex Texture.
				void SetLightCookie3D(uint32 slot, NkTextureHandle tex);

				/// @brief E.6b : bind une cubemap comme cookie pour point lights
				/// (slot [0..3]). Utiliser cookieIdx dans NkLightDesc pour
				/// referencer ce slot. Sample base sur la direction light→frag.
				void SetLightCookieCube3D(uint32 slot, NkTextureHandle cubeTex);

				/// @brief ── DEBUG : dessin direct dans swapchain (bypass Geometry pass) ──
				/// Cree un pipeline minimal (shader trivial, pas d'UBO, pas de set,
				/// depthTest=off) compatible avec swapchain RP fallback et dessine
				/// un triangle NDC. Permet d'isoler si le bug est dans le Geometry
				/// pass / HDR transient FB ou plus profond.
				void DebugDrawDirectSwapchain(NkICommandBuffer *cmd);

				// ── Debug gizmos ─────────────────────────────────────────────────────
				/// @brief overlay=true : ligne dessinée SANS depth-test (toujours au-dessus de la
				/// scène, façon gizmo Blender). Défaut false = depth-test normal (occlusion).
				void DrawDebugLine(NkVec3f a, NkVec3f b, NkVec4f color, float32 life = 0.f, bool overlay = false);
				/// @brief Triangle debug PLEIN (alpha-blend). Utile pour surligner des faces
				/// sélectionnées (éditeur), des zones, etc. overlay=true -> sans depth-test.
				void DrawDebugTriangle(NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f color, float32 life = 0.f,
									   bool overlay = false);

				// ── Edit overlay PERSISTANT (cage/faces/points d'un Edit Mode) ───────
				/// @brief Buffers GPU gardés d'une frame à l'autre : on N'UPLOADE QUE quand la
				/// donnée change (entrée/sélection/drag). Rendu chaque frame par le GPU
				/// sans reconstruction CPU -> reste fluide même sur mesh dense. Les
				/// vertices sont { pos.x,pos.y,pos.z, r,g,b,a } (7 float, stride 28).
				/// depthTest=false -> mode X-ray (dessiné au-dessus de tout).
				void SetEditOverlayLines(const float *verts, uint32 vertexCount);
				/// @brief Fixe les triangles de la surimpression d'édition.
				/// @param verts Sommets.
				/// @param vertexCount Nombre de sommets.
				void SetEditOverlayTris(const float *verts, uint32 vertexCount);
				/// @brief Fixe les points de la surimpression d'édition.
				/// @param verts Sommets.
				/// @param vertexCount Nombre de sommets.
				void SetEditOverlayPoints(const float *verts, uint32 vertexCount);
				/// @brief Choisit si la surimpression d'édition se voit à travers les surfaces.
				/// @param xray Vrai pour la voir.
				void SetEditOverlayXray(bool xray);
				/// @brief Efface la surimpression d'édition.
				void ClearEditOverlay();
				/// @brief Trace une sphère de mise au point.
				/// @param c Centre.
				/// @param r Rayon.
				/// @param color Couleur.
				void DrawDebugSphere(NkVec3f c, float32 r, NkVec4f color);
				/// @brief Trace un cercle de mise au point.
				/// @param c Centre.
				/// @param r Rayon.
				/// @param normal Normale du cercle.
				/// @param color Couleur.
				void DrawDebugCircle(NkVec3f c, float32 r, NkVec3f normal, NkVec4f color);
				/// @brief Trace une boîte de mise au point.
				/// @param box La boîte.
				/// @param color Couleur.
				void DrawDebugAABB(const NkAABB &box, NkVec4f color);
				/// @brief Trace les axes d'un repère.
				/// @param t Matrice du repère.
				/// @param size Longueur des axes.
				void DrawDebugAxes(const NkMat4f &t, float32 size = 1.f);
				/// @brief Trace une grille.
				/// @param origin Origine.
				/// @param spacing Pas.
				/// @param lines Nombre de lignes.
				/// @param color Couleur.
				void DrawDebugGrid(NkVec3f origin, float32 spacing, int32 lines, NkVec4f color);
				/// @brief Trace une flèche.
				/// @param from Départ.
				/// @param to Arrivée.
				/// @param color Couleur.
				void DrawDebugArrow(NkVec3f from, NkVec3f to, NkVec4f color);

				// ── Sélection « outline silhouette » façon Blender ───────────────────
				// OPTION DISTINCTE des marqueurs AABB du gizmo (SetDrawObjectBounds /
				// NK_GIZMO_OBB, qui restent disponibles en parallèle). Un fin liseré
				// (défaut orange ~{1,0.45,0.05}) SUIT LA SILHOUETTE des maillages soumis
				// via SubmitSelection, obtenu par un post-process de détection de bord :
				//   1) passe MASQUE : les objets sélectionnés sont rendus SEULS (blanc plein)
				//      dans une cible offscreen R8 (silhouette) ;
				//   2) passe PLEIN ÉCRAN : dilatation-différence du masque -> liseré composité
				//      par-dessus l'image finale (alpha-blend), épaisseur constante en pixels.
				// Les deux passes sont ajoutées au RenderGraph (SelectionMask + SelectionOutline)
				// quand l'option est active ; un changement d'état déclenche un rebuild du graph
				// (cf. ConsumeSelOutlineGraphDirty, consommé par NkRendererImpl::BeginFrame).
				// color : teinte de BASE du liseré. Le shader en dérive deux nuances
				// l'objet ACTIF (dernier sélectionné) ressort plus clair, les autres plus
				// sombres, comme dans Blender. La dérivation se fait côté shader et non
				// par un second push-constant : au-delà de deux vec4, les push-constants
				// ne sont pas livrés de façon fiable sur le chemin OpenGL.
				/// @brief Active le contour de la sélection.
				/// @param enabled Vrai pour l'afficher.
				/// @param color Couleur.
				/// @param thicknessPx Épaisseur en pixels.
				void SetSelectionOutline(bool enabled, NkVec4f color = {1.f, 0.45f, 0.05f, 1.f},
										 float32 thicknessPx = 2.5f);

				/// @brief Dit si le contour de sélection est actif.
				/// @return Vrai s'il l'est.
				bool IsSelectionOutlineEnabled() const {
					return mSelOutline;
				}

				/// @brief La couleur du contour.
				/// @return La couleur.
				NkVec4f SelectionOutlineColor() const {
					return mSelOutlineColor;
				}

				/// @brief L'épaisseur du contour.
				/// @return L'épaisseur en pixels.
				float32 SelectionOutlineThickness() const {
					return mSelOutlineThickness;
				}

				/// @brief Soumet un mesh à la file de sélection de la frame (rendu SEUL dans le
				/// masque de silhouette). À rappeler chaque frame : la file est vidée par
				/// BeginScene comme les autres files de soumission.
				/// isActive : true pour l'objet ACTIF (dernier sélectionné) -> liseré de
				/// couleur distincte. Un seul actif à la fois, comme dans Blender.
				void SubmitSelection(const NkDrawCall3D &dc, bool isActive = false);

				/// @brief Dit si quelque chose est sélectionné.
				/// @return Vrai si oui.
				bool HasSelection() const {
					return !mSelection.Empty();
				}

				/// @brief true si l'état enable a changé depuis le dernier appel (consommé par
				/// NkRendererImpl::BeginFrame pour rebuild le RenderGraph au bon moment).
				bool ConsumeSelOutlineGraphDirty() {
					bool d = mSelOutlineGraphDirty;
					mSelOutlineGraphDirty = false;
					return d;
				}

				/// @brief Appelées par le RenderGraph (NkRendererImpl) :
				///  - RenderSelectionMask : rend la file de sélection (blanc) dans la cible masque.
				///  - CompositeSelectionOutline : liseré plein écran sur la cible finale (maskTex lu).
				void RenderSelectionMask(NkICommandBuffer *cmd);
				/// @brief Compose le contour de la sélection depuis son masque.
				/// @param cmd Liste de commandes.
				/// @param maskTex Masque.
				void CompositeSelectionOutline(NkICommandBuffer *cmd, NkTextureHandle maskTex);

				/// @brief ── RENDU DESSINE : l'ENCRE D'ECRAN (07/12/2026) ──
				/// Deux passes du graphe (DessinMasque puis DessinEncre), ajoutees
				/// SEULEMENT des qu'un objet opaque soumis porte un materiau Toon a
				/// encre (SetInk) : une scene sans encre garde son graphe et son
				/// image au bit. L'activation est collante (aucun va-et-vient de
				/// reconstruction) et se consomme comme celle du lisere de selection.
				bool IsDrawingActive() const {
					return mDrawingActive;
				}

				/// @brief Lit et efface le drapeau qui demande de reconstruire le graphe.
				/// @return Vrai si une reconstruction est demandée.
				bool ConsumeDrawGraphDirty() {
					bool d = mDrawGraphDirty;
					mDrawGraphDirty = false;
					return d;
				}

				/// @brief Masque : les objets a encre, sur la profondeur principale (lecture).
				void RenderDrawingMask(NkICommandBuffer *cmd);
				/// @brief Trait : plein ecran sur la couleur de scene, d'apres le masque.
				void CompositeInkDraw(NkICommandBuffer *cmd, NkTextureHandle maskTex, uint32 w, uint32 h);

			private:
				// Note les objets a encre d'une soumission opaque (largeurs de l'image,
				// activation des passes).
				void RecordInk(const NkDrawCall3D &dc);
				bool EnsureMaskDrawPipeline(NkRenderPassHandle currentRP);
				bool EnsureInkDrawPipeline(NkRenderPassHandle currentRP);
				bool mDrawingActive = false;
				bool mDrawGraphDirty = false;
				float32 mDrawingRadiusPx = 0.f; // max des largeurs d'encre de l'image (px)
				float32 mDrawingInnerPx = 0.f;	// max des traits interieurs de l'image (px)
				::nkentseu::NkShaderHandle mMaskDrawShader;
				NkPipelineHandle mMaskDrawPipeline;
				NkRenderPassHandle mMaskDrawRP{};
				::nkentseu::NkShaderHandle mInkDrawShader;
				NkPipelineHandle mInkDrawPipeline;
				NkRenderPassHandle mInkDrawRP{};
				NkDescSetHandle mDrawTexLayout;
				NkDescSetHandle mDrawTexSet;

			private:
				struct SortedDC {
						NkDrawCall3D dc;
						float32 depth;
				};

				struct DebugLine {
						NkVec3f a, b;
						NkVec4f color;
						float32 life;
						bool overlay;
				};

				struct DebugTri {
						NkVec3f a, b, c;
						NkVec4f color;
						float32 life;
						bool overlay;
				};

				// ECLAIRAGE D'AMBIANCE. Etait a 0.3 : comme la cubemap
				// d'irradiance par defaut est BLANCHE tant qu'aucun environnement
				// n'est charge, tout objet recevait 30 % de blanc sur TOUTES ses
				// faces -- un cube restait gris clair et parfaitement plat meme
				// sans la moindre lumiere dans la scene. 0.05 laisse voir la forme
				// sans se substituer a l'eclairage ; le panneau Rendu l'expose.
				float32 mIBLStrength = 0.05f;
				NkVec3f mIBLColor = {1.f, 1.f, 1.f}; // neutre par defaut
				// L'ambiance vient-elle de l'ENVIRONNEMENT (ciel procedural ou
				// HDRI) ou d'une COULEUR UNIE ? Le moteur genere toujours un ciel
				// de repli, si bien que l'ambiance etait forcement directionnelle :
				// trois faces d'un cube plus claires que les trois autres, sans
				// aucune lumiere dans la scene. Blender part d'une couleur unie et
				// l'environnement est un choix -- on fait pareil.
				bool mIBLUseEnv = false;
				// Refait les liaisons d'environnement des jeux de descripteurs
				// (cf. RefreshEnvironmentBindings).
				std::function<void()> mRebindGlobals;
				NkIDevice *mDevice = nullptr;
				NkMeshSystem *mMesh = nullptr;
				NkMaterialSystem *mMat = nullptr;
				NkRenderGraph *mGraph = nullptr;
				NkVirtualShadowMaps *mShadow = nullptr;
				NkEnvironmentSystem *mEnv = nullptr;
				class NkVoxelAOSystem *mVoxelAO = nullptr; // Phase H.6
				// (10/11/2026) sondes d'irradiance (SetSondes)
				bool mActiveProbes = false;
				NkTextureHandle mSondesTex;
				NkSamplerHandle mSondesSamp;
				NkVec4f mFirstProbe{0.f, 0.f, 0.f, 1.f}, mProbesLast{0.f, 0.f, 0.f, 2.f};
				float32 mProbesCard = 0.f;		  // (09/12/2026) les tranches de la carte de lumiere (giFlags.y)
				float32 mSondesReflets = 0.f;	  // (09/12/2026) le nombre de sondes de reflet (giFlags.z)
				bool mReflectionWeightF0 = false; // (09/12/2026) SetReflectionWeightF0 (reflectionFlags.y)
				uint32 mSceneSamples = 1;		  // (12/11) MSAA de la passe Geometry
				NkTextureHandle mProbesEmpty;	  // 1x1x1 : le binding 1 reste valide sans sondes
				// (20/11/2026) les reflets dans l'ecran (SetSsr) ; mSsrBound : ce qui est lie a chaque jeu du
				// cycle (on ne remet a jour un jeu que si ses cibles ont change : apres une reconstruction du graphe)
				bool mSsrActive = false;
				bool mSsrBindingsRequested = false; // (02/12/2026) RequestSsrBindings, lu par Init et SetSsr
				bool mSsrBindingsCreated = false;	// le jeu global cree par Init les a (SsrBindingsPresent)
				NkTextureHandle mSsrTargets[4];
				NkMat4f mSsrPrevViewProj = NkMat4f::Identity();
				NkVec4f mSsrParams{0.f, 0.f, 0.f, 0.f}, mSsrParams2{0.f, 0.f, 0.f, 0.f};
				static constexpr uint32 kSsrMaxSets = 8;
				NkTextureHandle mSsrBound[kSsrMaxSets][4];
				// la pre-passe des reflets (FlushSsrGeo) : le jeu d'objet de chaque dessin opaque de la passe
				// principale (indice dans mOpaque ; invalide : pas dessine), retenu par FlushOpaque
				bool mSsrGeoActive = false;
				bool mSsrMrt = false;
				NkVector<NkDescSetHandle> mSsrGeoObjects;
				::nkentseu::NkShaderHandle mSsrGeoShader;
				NkPipelineHandle mSsrGeoPipeline;
				bool mSsrGeoFailed = false;
				NkSamplerHandle mProbesEmptySamp;
				NkShaderLibrary *mShaderLib = nullptr;
				NkResources *mResources = nullptr;

				NkSceneContext mCtx;

				// TAA : etat du jitter + matrices de rendu de la frame courante
				// (cf. SetTAAJitterEnabled / GetRenderViewProj).
				bool mTAAJitter = false;
				uint32 mTAAJitterIdx = 0;
				NkMat4f mRenderViewProj = NkMat4f::Identity();
				NkMat4f mRenderInvViewProj = NkMat4f::Identity();
				NkMat4f mRenderProj = NkMat4f::Identity(); // GetRenderProj
				// Le meme couple sans le jitter (cf. GetRenderViewProjNoJitter).
				NkMat4f mRenderViewProjNoJitter = NkMat4f::Identity();
				NkMat4f mRenderInvViewProjNoJitter = NkMat4f::Identity();
				// (17/11/2026) le jitter SEUL de l'image (identite sans TAA) : mRenderViewProj = mRenderJitter x
				// mRenderViewProjNoJitter. La passe des vecteurs de mouvement en a besoin (cf. FlushMotionVectors).
				NkMat4f mRenderJitter = NkMat4f::Identity();
				// ── Vecteurs de mouvement (17/09/2026) ───────────────────────────
				// La vue-projection de l'image PRECEDENTE, de-jittree, archivee UNE
				// FOIS PAR IMAGE dans BeginScene (cf. le commentaire qui s'y trouve).
				// `mHasPrevRenderViewProj` est faux a la toute premiere image : il
				// n'y a alors pas d'image -1, et calculer un vecteur contre une
				// matrice identite produirait une aberration plein ecran que le TAA
				// avalerait sans broncher.
				NkMat4f mPrevRenderViewProjNoJitter = NkMat4f::Identity();
				bool mHasPrevRenderViewProj = false;
				uint64 mFrameCountSeen = 0;
				// Passe des vecteurs de mouvement : nuanceur et pipeline, crees
				// paresseusement (le RP de la passe n'existe qu'au premier Execute).
				::nkentseu::NkShaderHandle mMotionShader;
				NkPipelineHandle mMotionPipeline;
				// (02/12/2026) la meme passe AVEC le masque du feuillage : [0] MotionMasque (0), [1]
				// MotionFeuillage (1)
				::nkentseu::NkShaderHandle mMotionMaskShader[2];
				NkPipelineHandle mMotionMaskPipeline[2];
				bool mMotionMaskTried = false;
				bool mInScene = false;
				bool mWireframe = false;
				int32 mViewMode = 0;		// 0=rendered(lit) 1=solid(unlit)
				int32 mMatcapId = 0;		// index de matcap dans l'atlas (mode solid)
				bool mMatcapCustom = false; // true = texture utilisateur (boule SEULE, pas l'atlas)
				uint32 mW = 0, mH = 0;		// taille courante (mise a jour par OnResize)
				// (25/11/2026) E1 : la taille CALCULEE (0 = mW x mH) et les phases de la gigue (8 = le TAA
				// natif)
				uint32 mRenderW = 0, mRenderH = 0;
				uint32 mTAAPhases = 8;
				NkCullStats mCullStats; // stats frustum culling (reset par frame)

				// Fallback material instance : utilise pour les drawcalls sans
				// material custom. Le shader PBR canonical sample tAlbedo dans
				// set=2 binding=3 (convention NkMaterialSystem), donc set=2 doit
				// toujours etre bind. Cree lazy au premier FlushOpaque a partir
				// de mMat->DefaultPBR().
				NkMatInstHandle mFallbackMatInst;

				NkVector<SortedDC> mOpaque;
				// Casters d'ombre : liste DISTINCTE de mOpaque. Un objet hors du
				// frustum CAMERA est cull de mOpaque (pas rendu a l'ecran), mais
				// son ombre peut malgre tout tomber dans la zone visible. La
				// passe shadow doit donc voir TOUS les casters, pas seulement
				// ceux visibles a la camera -> on les collecte ici sans culling
				// camera (RenderShadowPass itere sur cette liste).
				NkVector<SortedDC> mShadowCasters;
				uint64 mShadowStamp = 0; // empreinte des casters (cf. GetShadowCasterStamp)
				NkVector<SortedDC> mTransparent;
				NkVector<NkDrawCallInstanced> mInstanced;
				NkVector<NkDrawCallSkinned> mSkinned;
				NkVector<DebugLine> mDebugLines;
				NkVector<DebugTri> mDebugTriangles;

				// Ring buffers per-frame UBOs (taille = NkRendererConfig::framesInFlight,
				// clampe a [1,3]). mFrameSlot tourne 0..N-1 a chaque BeginScene.
				// Camera + Lights : 1 UBO par frame (donnees globales, ecrites une fois
				// par frame dans UploadUBOs).
				NkVector<NkBufferHandle> mUBOCameraRing;
				NkVector<NkBufferHandle> mUBOLightsRing;
				// Phase Planar Reflection fix 2026-05-24 : UBO Camera dedie pour
				// la mirror pass. Sans ca, FlushIntoRT (mirror) puis Flush
				// principal ecrasent le meme UBO -> mirror pass lit le state
				// final (main) au lieu du state mirror.
				NkVector<NkBufferHandle> mUBOCameraMirrorRing;

				// Phase F.B.1 : pool d'ObjectUBO (frame x drawIdx). Vulkan interdit
				// vkCmdUpdateBuffer dans un renderPass actif, donc on ne peut pas
				// re-uploader le meme UBO entre deux draws. Solution : 1 UBO + 1
				// descriptor set par drawcall, tous pre-alloues a Init. WriteBuffer
				// (memcpy via mapped pointer) est legal dans le renderPass.
				// mObjectDrawIdx compte les draws consommes pour la frame courante,
				// reset a 0 dans BeginScene. Shadow + opaque + skinned partagent le
				// meme compteur monotone (ordre : shadow d'abord, puis opaque, puis
				// skinned).
				NkVector<NkVector<NkBufferHandle>> mUBOObjectPool; // [frame][drawIdx]
				// Bones UBO : UN uniform buffer (mat4 bones[64], std140) PAR
				// frame-in-flight (ring), bind au binding=2 des sets objet de la
				// frame i a Init. Sans ring (1 seul buffer partage), la frame N+1
				// reecrivait le buffer pendant que le GPU lisait encore la frame N
				// (Vulkan multi-frame) -> course -> clignotement. Indexe par
				// mFrameSlot comme mUBOCameraRing/mUBOObjectPool.
				// Migration UBO (ex-SSBO) : un UBO est portable et solide sur les
				// 4 backends (GL/VK/DX11/DX12) : le SSBO StructuredBuffer/SRV ne
				// remontait pas au shader sur DX11/DX12 (skin invisible) et
				// creait une course sur Vulkan. 64 bones max (=4096 octets).
				NkVector<NkBufferHandle> mUBOBonesRing; // [frame]
				// (05/10) LES OS DE CHAQUE DRAW SKINNE : le ring ne porte qu'UN jeu
				// d'os par image ; avec deux personnages, le dernier WriteBuffer
				// gagnait et TOUS les draws skinnes lisaient ses os (le premier
				// personnage s'affichait avec les os du second : couche, ecrase).
				// Le draw skinne k >= 1 d'une image lit mUBOBonesPool[frame][k - 1],
				// branche au binding 4 de SES sets objet.
				NkVector<NkVector<NkBufferHandle>> mUBOBonesPool; // [frame][draw skinne - 1]
				NkBufferHandle BonesDuDraw(uint32 k);
				NkVector<NkBufferHandle> mUBOInstanceRing; // [frame] models[128]+tints[128] (instancing GPU)
				NkTextureHandle mDefaultCubeWhite;		   // E.6b : fallback cube cookie
				NkTextureHandle mMatcapTex;				   // boule matcap (mode solid, binding 28)
				NkTextureHandle mLTC1Tex;				   // table LTC M^-1 (binding 29)
				NkTextureHandle mLTC2Tex;				   // table LTC norm/Fresnel (binding 30)
				uint32 mFramesInFlight = 1;
				uint32 mFrameSlot = 0;
				uint32 mObjectDrawIdx = 0;

				// Jeux de liaisons : set 0 = par image (caméra, lampes, ombres, environnement, carte d'ombre),
				//                  set 1 = par objet (modèle et os)
				NkDescSetHandle mGlobalLayout;
				NkVector<NkDescSetHandle> mGlobalSetRing;
				// Phase Planar Reflection fix : descriptor set mirror dedie,
				// bind a mUBOCameraMirrorRing[slot] au lieu de mUBOCameraRing.
				// Tous les autres bindings (lights, shadow, env, voxel, etc.)
				// sont identiques au ring main.
				NkVector<NkDescSetHandle> mGlobalSetMirrorRing;
				NkDescSetHandle mObjectLayout;
				// Phase F.B.1 : pool de descriptor sets per-object (frame x drawIdx).
				// Chaque set est pre-bind a son UBO du pool a Init (1:1).
				NkVector<NkVector<NkDescSetHandle>> mObjectSetPool;

				// RP override pour Flush(cmd, rp) : permet aux passes RT (planar
				// reflection) de compiler leurs pipelines avec le RP du RT au
				// lieu du Geometry RP qui n'existe pas encore a la 1re frame
				// (FB cree lazy par le RenderGraph). Reset apres chaque Flush.
				NkRenderPassHandle mPendingRP{};

				// Mirror matrix pre-multipliee aux transforms de drawcalls quand
				// != identity. Utilisee par FlushIntoRT (NkPlanarReflectionSystem)
				// pour reflechir la scene dans un RT sans toucher les drawcalls
				// d'origine. Reset apres chaque FlushIntoRT.
				NkMat4f mPendingMirror = NkMat4f::Identity();
				bool mPendingMirrorActive = false;
				NkMat4f mPendingMirrorViewProj = NkMat4f::Identity();
				// Clip plane = (Nx, Ny, Nz, d). Si ||N|| > 0, les drawcalls dont
				// le centre AABB verifie dot(N, center) + d <= 0 sont skip
				// (filtre cote actif du plan dans la passe miroir).
				NkVec4f mPendingClipPlane = {0.f, 0.f, 0.f, 0.f};
				// (09/12/2026) le plan part avec chaque dessin opaque (FlushIntoRT, planPbr)
				bool mPendingMirrorPlan = false;

				// PBR pipeline + shader (charges depuis Resources/Shaders/PBR/GL/).
				// Le pipeline est cree paresseusement au 1er FlushOpaque, quand
				// le RP de la pass Geometry du RenderGraph est connu (Vulkan/DX12
				// exigent la compatibilite RP a la creation). mPBRPipelineRP
				// track quel RP a servi a creer le pipeline pour le recreer si
				// le RP change (ex : resize swapchain, toggle PostProcess).
				::nkentseu::NkShaderHandle mPBRShader; // RHI shader handle
				NkPipelineHandle mPBRBlendPipeline;	   // transparents : faces AVANT
				// Faces ARRIERE des transparents (cull FRONT), dessinees en
				// premier : sans elles un volume n'avait qu'une paroi visible.
				NkPipelineHandle mPBRBlendBackPipeline;
				NkPipelineHandle mPBRPipeline; // pipeline graphics PBR
				NkRenderPassHandle mPBRPipelineRP{};

				// Shadow pipeline + shader (depth-only, reutilise dans les passes
				// de shadow map du NkShadowSystem). Partage mObjectLayout avec PBR.
				::nkentseu::NkShaderHandle mShadowShader;
				NkPipelineHandle mShadowPipeline;
				// Depot d'ombre omni en DISTANCE LINEAIRE (option par lumiere).
				::nkentseu::NkShaderHandle mShadowLinearShader;
				NkPipelineHandle mShadowLinearPipeline;

				// NkVSM v2 : shadow ALPHA-TESTED (feuillage/masked). Variante du
				// pipeline Shadow qui sample l'albedo du material (set=2 = layout
				// universel NkMaterialSystem) et discard sous cutoff 0.5. Selectionne
				// par-caster dans RenderShadowPass quand matInst->mCastShadowAlphaTest.
				::nkentseu::NkShaderHandle mShadowAlphaShader;
				NkPipelineHandle mShadowAlphaPipeline;

				// ── DEFERRED v1 ───────────────────────────────────────────────
				// Pipeline G-buffer fill (DeferredGeom, MRT 3 cibles + depth) +
				// pipeline lighting fullscreen (DeferredLight, lit le G-buffer).
				// Voir NkRendererImpl::RebuildRenderGraph (branche cfg.deferred).
				::nkentseu::NkShaderHandle mDeferredGeomShader;
				NkPipelineHandle mDeferredGeomPipeline;
				::nkentseu::NkShaderHandle mDeferredLightShader;
				NkPipelineHandle mDeferredLightPipeline;
				NkDescSetHandle mGBufLayout; // set=1 du lighting : 4 samplers (A/N/E/depth)
				NkDescSetHandle mGBufSet;
				bool EnsureDeferredGeomPipeline(NkRenderPassHandle rp);
				bool EnsureDeferredLightPipeline(NkRenderPassHandle rp);

				// Shadow INSTANCIÉ : projette les instances (mInstanced) dans l'atlas
				// d'ombre en 1 draw/batch (InstanceUBO set=1 binding=4 + lightVP push
				// constant), au lieu d'un slot d'ObjectUBO par instance (qui débordait
				// le pool). Pool de buffers d'instances dédié (data indépendante de la
				// lumière → write-once par batch/invocation, pas de hazard). Le set
				// objet (binding1 identité + binding4 = buffer d'instances) est pris
				// dans mObjectSetPool (1 slot/batch, négligeable).
				::nkentseu::NkShaderHandle mShadowInstanceShader;
				NkPipelineHandle mShadowInstancePipeline;

				// ── OMBRE DES MAILLAGES A SQUELETTE (08/10/2026) ────────────────
				// La passe d'ombre ne parcourait que mShadowCasters (statiques) et
				// mInstanced : un NkDrawCallSkinned portait `castShadow = true` par
				// defaut et ne projetait RIEN (constate dans PV3DE : le patient sans
				// ombre dans sa salle). Ce pipeline est la version depth-only du
				// pipeline Skin (meme vertex layout NkVertexSkinned, memes os en
				// set=1 binding=4), projetee par lightVP (push constant) -- shader
				// « ShadowSkinned ». Un draw par maillage ; il lit SES os dans le
				// tampon que FlushSkinned remplira du meme contenu (meme rang).
				// LIMITES : les sous-maillages d'un materiau TRANSPARENT (cheveux et
				// cils en cartes) ne projettent pas ; les faces d'omni en distance
				// lineaire (RenderShadowPassLinear) ne recoivent pas ces ombres.
				::nkentseu::NkShaderHandle mShadowSkinShader;
				NkPipelineHandle mShadowSkinPipeline;

				// Ce draw projette-t-il ? (des os, `castShadow`, et pas un fantome
				// semi-transparent).
				static bool SkinnedCastsShadow(const NkDrawCallSkinned &dc) {
					return dc.castShadow && !dc.boneMatrices.Empty() && dc.alpha >= 0.999f;
				}

				// L'empreinte d'un maillage a squelette qui projette (pose, os,
				// identite) : le cache des cartes d'ombre s'invalide quand il bouge.
				void StampSkinnedCaster(const NkDrawCallSkinned &dc);
				NkVector<NkVector<NkBufferHandle>> mUBOShadowInstPool; // [frame][idx] models[128]+tints[128]
				uint32 mShadowInstIdx = 0;
				static constexpr uint32 kShadowInstPoolCap = 128; // batches×invocations/frame

				// Skinning GPU : shader + pipeline dedies. Le pipeline skin utilise
				// un vertex layout NkVertexSkinned (pos/nrm/tan/uv/uv2/color +
				// boneIdx vec4 + boneWeight vec4) et lit l'UBO de bones (mUBOBonesRing)
				// bind dans le set objet (set=1, binding=2). Pipeline lazy comme PBR.
				::nkentseu::NkShaderHandle mSkinShader;
				NkPipelineHandle mSkinPipeline;
				NkRenderPassHandle mSkinPipelineRP{};

				// ── GPU instancing 1-draw (instanced.nksl, opt-in NK_INSTANCING_GPU) ──
				// Shader instancié : layout vertex STANDARD (NkVertex3D) + lit la
				// matrice modèle/tint par instance dans mUBOInstanceRing[frame]
				// (bindé au set objet, comme les bones). Si le pipeline n'est pas
				// créé, FlushInstanced retombe sur l'expansion object-UBO (correcte).
				::nkentseu::NkShaderHandle mInstanceShader;
				NkPipelineHandle mInstancePipeline;
				NkRenderPassHandle mInstancePipelineRP{};

				// ── Phase N v0.5 : Background HDR Skybox ───────────────────────
				// Skybox dessinee en debut de Flush (avant FlushOpaque) avec
				// depth=1.0 LEQUAL, donc cachee par tout objet opaque dessine
				// apres. Sample le cubemap prefilter (binding=9) du set global.
				// mDrawSkybox = true active le rendu, mis par SetSkyboxEnabled().
				::nkentseu::NkShaderHandle mSkyboxShader;
				NkPipelineHandle mSkyboxPipeline;
				NkRenderPassHandle mSkyboxPipelineRP{};
				// (14/12/2026, rendu-tr-socle, D4) LE CIEL DE LA PASSE MIROIR D'UN PLAN PBR : la variante SkyboxMiroir
				// (skybox.frag, NK_CIEL_PLAN) lit le plan du dessin dans l'ObjectUBO (set 1), d'ou un pipeline a deux
				// jeux.
				::nkentseu::NkShaderHandle mSkyboxMiroirShader;
				NkPipelineHandle mSkyboxMiroirPipeline;
				bool mDrawSkybox = false;
				// Luminosite du ciel AFFICHE (cf. SetSkyIntensity). 1 = le ciel tel
				// qu'il a ete genere. Transmise au shader par uCam.viewOpts.y.
				float32 mSkyIntensity = 1.f;
				// Description du ciel VISIBLE (cf. SetSkyParams), envoyee au shader
				// a chaque image dans mUBOSkyRing.
				NkSkyParams mSkyParams;
				bool mSkyFromCubemap = false; // cf. SetSkyFromCubemap (cas HDRI)
				NkVolumetricClouds mClouds;	  // cf. TraceClouds
				bool mCloudShadowBound = false; // la prise du motif 7 porte la carte du soleil voilé
				bool mCookie7Used = false;		// l'application a posé son propre motif dans cette prise
				int32 mCloudLight = -1;			// la directionnelle que les nuages voilent, -1 : aucune
				NkRain mRain;					// cf. CastRainShelter, DrawRain
				bool mRainEnabled = true;		// cf. SetRainEnabled
				bool mRainShelterBound = false; // la prise du motif 6 porte la carte de l'abri
				bool mCookie6Used = false;		// l'application a posé son propre motif dans cette prise
				uint32 mCloudFrame = 0;		  // décale les pas de la marche d'une image à l'autre

				// Grille infinie style Blender (plan y=0). Grand quad suivant la caméra,
				// rendu APRÈS l'opaque (depth test read-only + alpha blend). Params
				// (couleurs, opacité intérieur, taille cellule, fondu) via push constant.
				::nkentseu::NkShaderHandle mGridShader;
				NkPipelineHandle mGridPipeline;
				NkRenderPassHandle mGridPipelineRP{};
				bool mDrawGrid = false;
				// Overlays 3D emis dans une passe APRES le post-process (defaut : oui,
				// c'est le comportement correct). Cf. SetOverlayAfterPost.
				bool mOverlayAfterPost = true;
				NkInfiniteGridParams mGridParams;

				void UploadUBOs(NkICommandBuffer *cmd);

				// Phase N v0.5 : Skybox lazy pipeline + draw call.
				bool EnsureSkyboxPipeline(NkRenderPassHandle currentRP);
				void DrawSkybox(NkICommandBuffer *cmd);
				void DrawClouds(NkICommandBuffer *cmd, NkRenderPassHandle currentRP);
				NkVolumetricClouds::View CloudView() const;
				void FollowClouds();
				void BindCookie(uint32 slot, NkTextureHandle texture, bool texels = false);
				void FollowRain();
				bool EnsureGridPipeline(NkRenderPassHandle currentRP);
				// ── CONTOUR TOON (coque inversee) ────────────────────────────
				// Redessine les objets toon avec les faces AVANT ecartees et les
				// sommets pousses le long de leur normale : seule la bordure
				// depasse, et elle forme un trait d'epaisseur constante autour de
				// la silhouette : cube comme sphere. Un contour EPAIS ne peut pas
				// se decider dans un fragment (trois formules essayees le 12 aout,
				// cf. toon.frag.nksl) : il faut de la geometrie.
				bool EnsureToonOutlinePipeline(NkRenderPassHandle currentRP);
				void FlushToonOutline(NkICommandBuffer *cmd, NkRenderPassHandle currentRP, NkDescSetHandle globalSet);
				::nkentseu::NkShaderHandle mToonOutlineShader;
				NkPipelineHandle mToonOutlinePipeline;
				NkRenderPassHandle mToonOutlineRP{};
				void DrawGrid(NkICommandBuffer *cmd);
				void FlushOpaque(NkICommandBuffer *cmd);
				void FlushTransparent(NkICommandBuffer *cmd);
				void FlushInstanced(NkICommandBuffer *cmd);
				void FlushSkinned(NkICommandBuffer *cmd);
				void FlushDebug(NkICommandBuffer *cmd, NkRenderPassHandle currentRP, NkDescSetHandle gs);
				void SortDrawCalls();

				// Cree (ou recree) le pipeline PBR pour qu'il soit compatible
				// avec le RP courant de la pass Geometry. Lazy : appelee au
				// debut de Flush() seulement quand la pass Geometry a deja
				// execute au moins une fois (donc son fb est cache). Idempotent
				// si le RP n'a pas change. Retourne false si shader ou create
				// ont echoue.
				bool EnsurePBRPipeline(NkRenderPassHandle currentRP);

				// Agrandit le pool object-UBO (buffers + descriptor sets) à `newCap`
				// pour CHAQUE frame-in-flight. Appelé depuis ResetFrame et, (21/12/2026) au
				// besoin, depuis AvailableObjects pendant une passe (rien n'y passe par un
				// tampon de commandes). Idempotent si newCap <= capacité courante ; borné par
				// kObjectPoolHardMax.
				void GrowObjectPool(uint32 newCap);
				/// (21/12/2026) `combien` blocs d'objet de plus tiennent-ils dans cette image ? Agrandit le pool s'il
				/// le faut ; faux seulement au plafond ou si le dorsal refuse : le dessin est alors ecarte, et compte.
				bool AvailableObjects(uint32 howMany);
				uint32 mRefusedObjects = 0;

				// Cree (lazy) le pipeline de skinning GPU, compatible avec le RP
				// courant. Vertex layout NkVertexSkinned + shader "Skin". Le SSBO
				// de bones est lie au set objet (set=1, binding=2). Idempotent.
				bool EnsureSkinPipeline(NkRenderPassHandle currentRP);

				// Cree (lazy) le pipeline d'instancing GPU (shader "Instanced",
				// vertex layout STANDARD NkVertex3D). Le buffer d'instances est lie
				// au set objet (binding 2, comme les bones). Renvoie false si le
				// shader instancié n'a pas pu être chargé/compilé. Idempotent.
				bool EnsureInstancePipeline(NkRenderPassHandle currentRP);

				// ── DEBUG triangle minimal (isolation bug PBR Vulkan) ────────
				// Mode 0 = PBR normal. Mode 1 = triangle non-indexed (cmd->Draw).
				// Mode 2 = triangle indexed (cmd->DrawIndexed). Permet de tester
				// le pipeline VK le plus simple possible (pas d'UBO, pas de set,
				// shader trivial) pour isoler ou se trouve le bug.
				static constexpr int kDebugTriangleMode = 0; // 0|1|2

				bool mDebugInited = false;
				::nkentseu::NkShaderHandle mDebugShader;
				NkPipelineHandle mDebugPipeline;
				NkRenderPassHandle mDebugPipelineRP{};
				NkBufferHandle mDebugVBO; // 3 vertices vec3
				NkBufferHandle mDebugIBO; // 3 indices uint32

				bool EnsureDebugTriangle(NkRenderPassHandle currentRP);
				void DebugDrawTriangleNoIdx(NkICommandBuffer *cmd);
				void DebugDrawTriangleIdx(NkICommandBuffer *cmd);

				// ── Debug LINE renderer (gizmos, squelettes IK, axes…) ──────────
				// Vrai rendu des lignes accumulées (DrawDebugLine/Sphere/Grid/…),
				// avant : FlushDebug ne faisait que gérer la durée de vie (stub).
				// Vertex = pos vec3 + couleur vec4 (stride 28), topologie LINE_LIST,
				// VBO dynamique réuploadé par frame, transformé par la CameraUBO.
				::nkentseu::NkShaderHandle mLineShader;
				NkPipelineHandle mLinePipeline;
				NkRenderPassHandle mLinePipelineRP{};
				NkPipelineHandle mLinePipelineNoDepth; // depth-test OFF (overlay gizmo)
				// RING PAR FRAME EN VOL : ce VBO est reecrit A CHAQUE FRAME (les gizmos /
				// marqueurs sont des primitives « une frame »). Un buffer unique = le CPU
				// memcpy dans le buffer que le GPU lit encore pour une frame precedente
				// (jusqu'a framesInFlight-1 frames en vol) -> lignes dechirees. Un buffer
				// par slot supprime la course. Cf. NgonWireBufferForFrame.
				NkVector<NkBufferHandle> mLineVBORing;
				NkVector<uint32> mLineVBORingCap;
				// Triangles debug pleins (alpha-blend) : mêmes shader/VBO logique que
				// les lignes mais topologie TRIANGLE_LIST + blend.
				NkPipelineHandle mTriPipeline;
				NkPipelineHandle mTriPipelineNoDepth;
				NkRenderPassHandle mTriPipelineRP{};
				// Meme ring par frame en vol que mLineVBORing (reecrit chaque frame).
				NkVector<NkBufferHandle> mTriVBORing;
				NkVector<uint32> mTriVBORingCap;
				bool EnsureDebugTriOverlayPipeline(NkRenderPassHandle currentRP);
				// Helper commun aux deux rings ci-dessus : rend le buffer du SLOT COURANT,
				// (re)cree si trop petit, puis y ecrit `vcount` vertices.
				NkBufferHandle DebugRingUpload(NkVector<NkBufferHandle> &ring, NkVector<uint32> &caps, const void *v,
											   uint32 vcount, uint32 strideBytes);
				// Edit overlay persistant (uploadé seulement au changement).
				// Egalement RINGE : pendant un drag/une operation modale il est reconstruit
				// a chaque frame, donc soumis a la meme course que les VBO debug.
				NkVector<NkBufferHandle> mEditLineRing, mEditTriRing, mEditPointRing;
				NkVector<uint32> mEditLineRingCap, mEditTriRingCap, mEditPointRingCap;
				NkVector<float32> mEditLineCPU, mEditTriCPU, mEditPointCPU;		// copie CPU = autorite
				NkVector<uint8> mEditLineDirty, mEditTriDirty, mEditPointDirty; // 1 = slot perime
				uint32 mEditLineN = 0, mEditTriN = 0, mEditPointN = 0;			// vertices actifs
				// ── Batch persistant d'aretes n-gon (wireframe sans diagonales) ──────────
				// RING PAR FRAME EN VOL (même idiome que mUBOCameraRing / mUBOBonesRing /
				// mGlobalSetRing). CAUSE DU CLIGNOTEMENT corrigée ici : le batch était UN
				// SEUL buffer, réécrit CHAQUE FRAME (la scène contient un cube animé, donc sa
				// tranche est retransformée à chaque image). Avec framesInFlight = 2, la frame
				// N+1 écrivait dans le buffer que le GPU était encore en train de lire pour la
				// frame N -> lignes corrompues une image sur deux = scintillement rapide.
				// Désormais chaque frame en vol a SON buffer ; la copie CPU du batch est
				// l'autorité, et chaque slot est remis à niveau (uniquement sur la PLAGE
				// modifiée) juste avant d'être dessiné.
				NkVector<NkBufferHandle> mNgonWireRing;
				NkVector<uint32> mNgonWireRingCap; // capacité (vertices) par slot
				NkVector<uint32> mNgonWireDirtyLo; // plage à re-uploader par slot (en vertices)
				NkVector<uint32> mNgonWireDirtyHi; // hi <= lo => slot à jour
				NkVector<float32> mNgonWireCPU;	   // copie CPU = autorité du batch
				uint32 mNgonWireN = 0;
				bool mNgonWire = false;
				void NgonWireMarkDirty(uint32 firstVertex, uint32 count); // marque TOUS les slots
				NkBufferHandle NgonWireBufferForFrame();				  // slot courant, remis à niveau
				bool mEditOverlayNoDepth = false;						  // X-ray
				// Point sprite écran-constant (marqueurs de vertices façon Blender).
				::nkentseu::NkShaderHandle mEditPointShader;
				NkPipelineHandle mEditPointPipeline, mEditPointPipelineNoDepth;
				NkRenderPassHandle mEditPointPipelineRP{};
				bool EnsureEditPointPipeline(NkRenderPassHandle currentRP);
				// stride en OCTETS d'un vertex (7*float lignes/tris, 9*float points sprite).
				// Copie dans la copie CPU (autorite) et marque TOUS les slots perimes.
				void UploadEditBuf(NkVector<float32> &cpu, NkVector<uint8> &dirty, const float *v, uint32 vcount,
								   uint32 floatsPerVertex);
				// Slot courant remis a niveau depuis la copie CPU, juste avant le draw.
				NkBufferHandle EditBufForFrame(NkVector<NkBufferHandle> &ring, NkVector<uint32> &caps,
											   NkVector<uint8> &dirty, const NkVector<float32> &cpu, uint32 vcount,
											   uint32 floatsPerVertex);
				bool EnsureDebugLinePipeline(NkRenderPassHandle currentRP);

				// ── Sélection « outline silhouette » (post-process edge-detect) ──────
				// DÉFAUT = true : le liseré silhouette est l'indicateur de sélection PAR
				// DÉFAUT (à la place de l'AABB/OBB du gizmo, désormais opt-in). Ne coûte
				// rien tant que rien n'est soumis via SubmitSelection (masque vide). Les
				// passes SelectionMask/SelectionOutline sont ajoutées au graph tant que
				// cette option est active (cf. NkRendererImpl::BuildDefaultRenderGraph).
				bool mSelOutline = true;
				bool mSelOutlineGraphDirty = false; // enable a changé -> rebuild du graph
				NkVec4f mSelOutlineColor = {1.f, 0.45f, 0.05f, 1.f};
				float32 mSelOutlineThickness = 2.5f;
				NkVector<NkDrawCall3D> mSelection; // file de la frame (vidée par BeginScene)
				// Parallele a mSelection : 1 = objet ACTIF. Tableau separe plutot qu'un champ
				// dans NkDrawCall3D : « etre actif » est une propriete de la SELECTION, pas du
				// drawcall, et NkDrawCall3D est partage par tous les chemins de rendu.
				NkVector<uint8> mSelectionActive;
				// Passe MASQUE : rend les objets sélectionnés en blanc (silhouette).
				::nkentseu::NkShaderHandle mSelMaskShader;
				NkPipelineHandle mSelMaskPipeline;
				NkRenderPassHandle mSelMaskPipelineRP{};
				// Passe OUTLINE : fullscreen edge-detect du masque -> liseré composité.
				::nkentseu::NkShaderHandle mSelOutlineShader;
				NkPipelineHandle mSelOutlinePipeline;
				NkRenderPassHandle mSelOutlinePipelineRP{};
				NkDescSetHandle mSelTexLayout; // 1 sampler (le masque)
				NkDescSetHandle mSelTexSet;
				bool EnsureSelMaskPipeline(NkRenderPassHandle currentRP);
				bool EnsureSelOutlinePipeline(NkRenderPassHandle currentRP);
		};

	} // namespace renderer
} // namespace nkentseu
