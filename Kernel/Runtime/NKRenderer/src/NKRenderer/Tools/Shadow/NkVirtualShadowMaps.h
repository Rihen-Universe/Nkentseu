/**
 * @file NkVirtualShadowMaps.h
 * @brief Les ombres de plusieurs lumières dans un seul système (cascades directionnelles, spots, points),
 *        rangées dans un atlas.
 * @details NKRenderer Tools/Shadow (style UE5 simplifie)
 *
 *          Systeme multi-lights de shadow maps unifie. Remplace NkShadowSystem (mono
 *          directional CSM) avec support de :
 *            - Directional CSM (1 a kMaxCascades cascades)
 *            - Spot light (1 tile par spot)
 *            - Point light (6 tiles par point = cubemap virtuel unrolled)
 *
 *          Tous les tiles partagent UN SEUL atlas D32_FLOAT (4096^2 par defaut)
 *          alloue dynamiquement chaque frame via NkShadowAtlasPacker (skyline rectpack).
 *
 *          Le shader sample le tile correspondant via :
 *            1. Lookup uShadows.firstSlotPerLight[lightIdx] + sub-cascade/face
 *            2. Calcul shadowMatrix * worldPos -> UV dans le tile -> sample atlas
 *
 *          Pas de page caching (UE5 vrai VSM) ni LOD adaptatif pour V0. Refactor
 *          possible vers vrai VSM page-based plus tard sans toucher l'API publique.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVIRTUALSHADOWMAPS_H__
#define __NKENTSEU_NKRENDERER_NKVIRTUALSHADOWMAPS_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Tools/Shadow/NkShadowAtlasPacker.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"

namespace nkentseu {
	namespace renderer {
		class NkMeshSystem;
		class NkMaterialSystem;
		class NkRender3D;

		/// @brief Modes PCF/PCSS, identique a NkPCFMode dans NkShadowSystem.
		enum class NkVSMShadowQuality : uint8 {
			NK_VSMShadowQuality_None = 0, ///< Sans filtrage.
			NK_VSMShadowQuality_PCF3_X3 = 1, ///< Moyenne sur trois par trois.
			NK_VSMShadowQuality_PCF5_X5 = 2, ///< Moyenne sur cinq par cinq.
			NK_VSMShadowQuality_Poisson = 3, ///< Échantillons répartis au hasard.
			NK_VSMShadowQuality_PCSS = 4, ///< Pénombre qui grandit avec la distance.
		};

		/// @brief Type de slot, doit matcher l'enum cote shader.
		enum class NkVSMSlotType : int32 {
			NK_VSMSlotType_Dir_Cascade = 0, ///< Cascade d'une lampe directionnelle.
			NK_VSMSlotType_Spot = 1, ///< Projecteur.
			NK_VSMSlotType_Point_Face = 2, ///< Face d'une lampe ponctuelle.
		};

		/// @brief Limite hard codee, doit matcher kMaxShadowSlots cote shader.
		constexpr uint32 kMaxShadowSlots = 256;
		constexpr uint32 kMaxLightsShadow = 32; ///< doit matcher uLights array
		constexpr uint32 kMaxCascades = 4; ///< Nombre maximal de cascades.
		constexpr uint32 kInvalidSlotIdx = 0xFFFFFFFFu; ///< Indice de place invalide.

		/// @brief La configuration des ombres virtuelles.
		struct NkVirtualShadowMapsConfig {
				/// @brief Taille atlas (carre, D32_FLOAT). 4096 par defaut = 64 MB VRAM.
				/// Reduire a 2048 pour econome en VRAM, augmenter a 8192 pour qualite.
				uint32 atlasSize = 4096;
				/// @brief Nb de cascades pour les directional. Max kMaxCascades.
				uint32 numCascades = 4;
				/// @brief Mode pour tout le sampling. PCSS PAR DEFAUT (decision de Rihen,
				/// 10 aout) : contact net, penombre qui grandit avec la distance
				/// au bloqueur : le comportement d'une vraie source.
				NkVSMShadowQuality quality = NkVSMShadowQuality::NK_VSMShadowQuality_PCSS;
				/// @brief Cascade splits log+uniform blend factor (CSM Practical Cascaded Shadow).
				float32 cascadeLambda = 0.75f;
				float32 cascadeNear = 0.1f; ///< Distance proche des cascades.
				float32 cascadeFar = 200.f; ///< Distance lointaine des cascades.
				/// @brief Bias depth en NDC space (apres mapping [0,1]). Scale par 1/(N.L)
				/// cote shader (slope bias). Anti-acne FIN uniquement : c'est le
				/// normal bias en texels (ci-dessous) qui porte l'essentiel.
				///
				/// Reduit de 0.0005 a 0.00015 : dans la profondeur NON LINEAIRE
				/// d'une omni/spot (et multiplie par la croissance en distance cote
				/// shader), 0.0005 valait plusieurs CENTIMETRES au recepteur -- il
				/// poussait le sol vers la lumiere, et l'ombre RECULAIT du point de
				/// contact : l'objet semblait flotter meme avec un normal bias
				/// juste (constate par Rihen, cube au sol).
				/// ZERO PAR DEFAUT (decision de Rihen, 10 aout) : l'anti-acne est
				/// porte par le biais rasterizer du caster et le plan recepteur
				/// le biais du panneau reste un levier de secours, a zero tant
				/// qu'aucun defaut ne le reclame.
				float32 shadowBias = 0.f;
				/// @brief Normal bias en TEXELS du tile echantillonne (le shader le
				/// convertit en unites monde via la taille reelle du texel de la
				/// cascade/face choisie -- cf. NkShadowTexelWorld, glsli).
				///
				/// ANCIENNEMENT en unites monde (0.05 = 5 cm), calibre sur la
				/// cascade lointaine : sur la cascade proche, ou le texel vaut
				/// quelques millimetres, le meme decalage etait 10 a 100 fois trop
				/// grand. Applique a la normale verticale d'un sol, il testait
				/// chaque point du sol 5 cm au-dessus de lui-meme : le contact des
				/// ombres au pied des objets disparaissait (« cube qui flotte »,
				/// constate par Rihen). En texels, l'echelle est la BONNE partout,
				/// parce que c'est l'erreur de quantification de la shadow map --
				/// ~1 texel par construction -- que ce biais compense.
				///
				/// 0.15 : le PCF extrapole le PLAN DU RECEPTEUR a chaque tap (cf.
				/// NkShadowAtlas.glsli) -- l'ecart structurel centre/voisins, qui
				/// imposait le gros du biais, est corrige a la source ; l'acne du
				/// tap central est tenue par le slope bias. Et le texel n'est PAS
				/// petit partout : sur une face de point light 512 px vue a 5 m, il
				/// vaut ~2 cm -- le demi-texel d'avant soulevait donc l'ombre d'UN
				/// CENTIMETRE, tres exactement le decollement mesure par Rihen a
				/// l'oeil sur le sol infini. 0.15 texel = ~3 mm dans ce meme cas.
				/// ZERO PAR DEFAUT (meme decision) : le plan recepteur du PCF tient
				/// les taps, le biais rasterizer tient le tap central.
				float32 normalBias = 0.f;
				/// @brief Softness UV space pour PCF/PCSS. 0.0015 et non 0.003 : le noyau
				/// PCF vaut softness * largeurAtlas * 0.25 texels, soit 3 texels a
				/// 0.003 sur un atlas de 4096. Sur une face de point light, 3 texels
				/// font une penombre enorme rapportee a sa resolution -- l'ombre
				/// devenait une tache floue sans contour lisible.
				/// 0.005 PAR DEFAUT (Rihen, 10 aout : corrige de 0.05, trop large),
				/// pense pour le PCSS : c'est la TAILLE DE SOURCE (rayon de
				/// recherche des bloqueurs et penombre maximale, ~5 texels sur
				/// 4096) : le contact, lui, reste net par construction.
				float32 softness = 0.005f;
				/// @brief Stratification tile size pour cascades : tile[i] = baseTile / (1 << i).
				uint32 cascadeBaseTile = 1024;
				/// @brief Tile size pour spot (constant V0, pourra etre adaptatif distance V1).
				uint32 spotTile = 1024;
				/// @brief Tile size pour 1 face de cubemap point (6 tiles par point caster).
				///
				/// 1024 et non 256 : une omni doit couvrir 90 deg dans CHAQUE
				/// direction, la ou une cascade directionnelle cadre une tranche
				/// serree de la vue. A 256 px, un cube de 2 m vu a 5 m n'occupait
				/// qu'une poignee de texels : son ombre sortait en escalier, floue et
				/// sans contour franc -- « mal faite, ni jolie ni coherente »
				/// (Rihen). Seize fois plus de texels par face, pour ~6 Mpx d'atlas
				/// sur les 16 disponibles : le cout tient, le gain est immediat.
				uint32 pointFaceTile = 1024;
				/// @brief Stable shadows : snap au texel pour eviter shadow swimming.
				bool stable = true;
				/// @brief Mode FIXE radius par cascade (V0 stable, anti-flickering total).
				/// Si true : radius par cascade = cascadeFixedRadius[i] (en world units).
				/// Si false : sphere-fit du sub-frustum camera (qualite adaptive mais
				/// potentiel shadow swimming si la cam bouge).
				bool useFixedCascadeRadius = true;
				/// @brief Radius fixes par cascade (8/16/32/64 par defaut, croissant en
				/// distance pour couvrir near a far autour de la cam). Ignores si
				/// useFixedCascadeRadius=false.
				float32 cascadeFixedRadius[kMaxCascades] = {8.f, 16.f, 32.f, 64.f};
				/// @brief Center monde FIXE pour les cascades (anti shadow swimming total).
				/// Par defaut false : le centre de chaque cascade suit la position de
				/// la camera (les texels suivent le joueur -> bon pour de grands mondes
				/// ouverts, mais l'ombre d'un caster fixe glisse par marches de texel
				/// quand la camera translate). Si true : le centre est ancre a
				/// cascadeWorldCenter (monde), peu importe la camera. A utiliser quand
				/// UNE cascade de grand radius couvre toute une scene close (ex : arene
				/// FPS) : l'ombre reste alors parfaitement ancree au sol. N'a de sens
				/// qu'avec useFixedCascadeRadius=true (radius constant requis pour que
				/// le centre fixe couvre toujours la meme region).
				bool useFixedCascadeCenter = false;
				NkVec3f cascadeWorldCenter = {0.f, 0.f, 0.f}; ///< Centre du volume couvert par les cascades.

				/// @brief AUTO-FIT directionnel (scene close) : si true, la cascade est ajustee
				/// CHAQUE frame aux bornes reelles des casters (NkRender3D::GetShadowCasterBounds).
				/// Centre = centre des bornes (ancre monde -> pas de swimming), rayon = demi-
				/// diagonale (couverture complete -> pas de clipping), au plus serre (resolution
				/// OPTIMALE, contrairement a un rayon fixe trop grand qui perd les petites ombres).
				/// Prioritaire sur useFixedCascadeCenter/useFixedCascadeRadius quand actif.
				/// A laisser false pour les grands mondes ouverts (cascade qui suit la camera).
				bool autoFitDirectional = false;
				/// @brief (18/11/2026) AUTO-FIT SERRE (avec autoFitDirectional) : l'ombre ne s'etend
				/// que du cote oppose au soleil (H x L.xz / |L.y|, pas +- H / |L.y| en x ET en z), et le rayon est la
				/// demi-etendue de la boite VUE DU SOLEIL (plan de la lumiere), pas sa demi-diagonale 3D. Sejour
				/// archviz : texel 6,1 -> ~3 cm a 2048 (listes\critere_t_tache.txt, T6). False : l'ajustement d'avant.
				bool tightAutoFit = false;
				/// @brief (19/11/2026) LES BORNES IMPOSEES (avec autoFitDirectional) : la boite des
				/// porteurs est coupee a [autoFitMin, autoFitMax]. La maison assemblee de l'archviz : un paysage de 4
				/// km
				/// porte ombre, la cascade s'ajustait a 4 km (texel de plusieurs metres) et la tache de soleil du
				/// sejour
				/// disparaissait. Une intersection vide garde la boite des porteurs. False : l'ajustement d'avant.
				bool autoFitBornes = false;
				NkVec3f autoFitMin = {0.f, 0.f, 0.f}; ///< Coin minimal de la boîte ajustée.
				NkVec3f autoFitMax = {0.f, 0.f, 0.f}; ///< Coin maximal de la boîte ajustée.
				/// @brief (28/11/2026) LA SPHERE STABLE (mondes ouverts ; la configuration de Noge,
				/// Noge/Rendu/NkRenduNoge.h). Chaque cascade est la sphere qui englobe SA tranche de vue
				/// [decoupe c-1, decoupe c] : son rayon ne depend que des decoupes, du champ et du rapport d'aspect (ni
				/// de la position ni de l'orientation de la camera), donc le texel est constant et l'accroche au texel
				/// le fixe dans le monde ; son centre est sur l'axe de vue. Avant (rayons fixes 8/16/32/64 m centres
				/// sur
				/// la camera, tranches 8/19/48/200 m) : un point de la tranche hors du rayon sortait ECLAIRE (le
				/// nuanceur rend 1 hors de la carte), l'ombre apparaissait en s'approchant. Apres autoFitDirectional,
				/// avant useFixedCascadeRadius. False : rien ne change.
				bool stableSphereFit = false;
				/// @brief (28/11/2026) toutes les cascades a cascadeBaseTile pixels (false : base, base/2, base/4,
				///        base/8 ; la
				/// cascade 3 de 200 m avait des texels de plusieurs metres).
				bool uniformCascadeTiles = false;
		};

		/// @brief Slot CPU (info de quoi rendre et ou).
		struct NkShadowSlot {
				NkMat4f shadowMatrix = NkMat4f::Identity(); ///< T * lightProj * lightView
				NkMat4f renderMatrix = NkMat4f::Identity(); ///< lightProj * lightView (pour render)
				NkShadowTileRect tileRect;					///< pixel rect dans l'atlas
				NkVec4f tileUV = {0, 0, 0, 0};				///< version UV [0,1]
				NkVec4f lightPosOrDir = {0, 0, 0, 0};		///< pos (POINT/SPOT) ou dir (DIR), .w = range/split
				uint32 lightIdx = 0;						///< index dans uLights
				NkVSMSlotType slotType = NkVSMSlotType::NK_VSMSlotType_Dir_Cascade; ///< Genre de la place.
				uint32 subIdx = 0;	 ///< cascade idx (DIR) ou face idx (POINT)
				uint32 tileSize = 0; ///< pixels (viewport/scissor)
				/// @brief Multiplicateur de DOUCEUR par lumiere (packedIds.w cote GPU) :
				/// 1 partout, > 1 pour les surfaciques (penombre ~ taille du panneau).
				float32 softMul = 1.f;
				/// @brief NkVSM v1 caching : si true, le tile est deja a jour dans l'atlas
				/// (rendu lors d'une frame precedente) et on peut skip son re-render
				/// pendant la passe Shadow. Set par AllocSlotsForLights en comparant
				/// l'etat de la light vs le cache mLightCache.
				bool cached = false;
		};

		/// @brief NkVSM v1 caching : etat persistant per-light (survit BeginFrame).
		/// Compare avec l'etat actuel pour detecter les changements pos/dir/range.
		struct NkLightShadowCache {
				NkVec3f lastPosition = {0, 0, 0}; ///< Position de la lampe au dernier rendu.
				NkVec3f lastDirection = {0, 0, 0}; ///< Direction au dernier rendu.
				float32 lastRange = 0.f; ///< Portée au dernier rendu.
				/// @brief Empreinte de la geometrie au dernier RENDU : sert a detecter,
				/// en mode statique, qu'un recalcul serait utile (bouton bleu).
				uint64 casterStamp = 0;
				bool renderedOnce = false; ///< Vrai si la place a été rendue au moins une fois.
				bool wasStatic = false; ///< Vrai si la scène était immobile au dernier rendu.
		};

		/// @brief Le système des ombres : un atlas de places pour les lampes.
		class NkVirtualShadowMaps {
			public:
				/// @brief Initialise le système.
				/// @param d Périphérique.
				/// @param m Maillages.
				/// @param mat Matériaux.
				/// @param cfg Configuration.
				/// @param framesInFlight Nombre d'images en vol.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *d, NkMeshSystem *m, NkMaterialSystem *mat,
						  const NkVirtualShadowMapsConfig &cfg = {}, uint32 framesInFlight = 3);
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Setter config (live tweakable sauf atlasSize qui necessite re-init).
				void SetConfig(const NkVirtualShadowMapsConfig &c) {
					mCfg = c;
				}

				/// @brief La configuration, modifiable.
				/// @return La configuration.
				NkVirtualShadowMapsConfig &GetConfig() noexcept {
					return mCfg;
				}

				/// @brief La configuration.
				/// @return La configuration.
				const NkVirtualShadowMapsConfig &GetConfig() const noexcept {
					return mCfg;
				}

				/// @brief RenderAllShadows : entry-point unique par frame. Lit le scene
				/// context via mRender3D, alloue les slots, upload UBO, rend tous
				/// les tiles. Appele par la passe 'Shadows' du RenderGraph.
				void RenderAllShadows(NkICommandBuffer *cmd);

				/// @brief RECALCUL FORCE (bouton « Recalculer » du panneau Rendu) : oublie
				/// l'etat « deja rendu » de chaque lumiere, donc la prochaine frame
				/// re-rend TOUTES les ombres, meme en mode statique. C'est le
				/// complement voulu du mode statique : on fige, on compose sa
				/// scene, on recalcule QUAND ON LE DECIDE.
				void InvalidateShadowCache() noexcept {
					for (uint32 i = 0; i < kMaxLightsShadow; i++)
						mLightCache[i].renderedOnce = false;
				}

				/// @brief UN RECALCUL SERAIT-IL UTILE ? Vrai quand au moins une ombre
				/// FIGEE (mode statique) ne correspond plus a la scene : lumiere
				/// deplacee ou geometrie modifiee depuis le gel. Le panneau Rendu
				/// s'en sert pour colorer le bouton « Recalculer l'ombre ».
				bool HasPendingRecalc() const noexcept {
					return mPendingRecalc;
				}

				/// @brief Wirage avec NkRender3D pour iterer les drawcalls opaques.
				void SetRenderer3D(NkRender3D *r) noexcept {
					mRender3D = r;
				}

				/// @brief Accesseurs RHI pour le binding par NkRender3D :
				NkTextureHandle GetAtlasTexture() const {
					return mAtlasRhi;
				}

				/// @brief L'échantillonneur de comparaison de l'atlas.
				/// @return La poignée.
				NkSamplerHandle GetAtlasSampler() const {
					return mShadowSampler;
				} // compare-mode

				/// @brief L'échantillonneur brut de l'atlas.
				/// @return La poignée.
				NkSamplerHandle GetAtlasRawSampler() const {
					return mShadowRawSampler;
				} // PCSS blocker

				/// @brief Buffer du slot courant pour le bind. NkRender3D::preBindGlobalSet
				/// bind chaque slot du ring sur son descriptor set respectif (cf.
				/// SetMultiFrameBuffers ci-dessous).
				NkBufferHandle GetShadowSlotsUBO() const {
					return (mCurFrameSlot < mUBOSlotsRing.Size()) ? mUBOSlotsRing[mCurFrameSlot] : NkBufferHandle{};
				}

				/// @brief Accesseurs pour le pre-bind ring (NkRender3D bind chaque buffer
				/// du ring sur le descriptor set correspondant).
				uint32 GetRingSize() const {
					return (uint32)mUBOSlotsRing.Size();
				}

				/// @brief Le tampon d'une image en vol.
				/// @param i Rang de l'image.
				/// @return La poignée.
				NkBufferHandle GetRingBuffer(uint32 i) const {
					return (i < mUBOSlotsRing.Size()) ? mUBOSlotsRing[i] : NkBufferHandle{};
				}

				/// @brief La passe de rendu des ombres.
				/// @return La poignée.
				NkRenderPassHandle GetShadowRenderPass() const {
					return mShadowRP;
				}

				/// @brief Diagnostics.
				uint32 GetActiveSlotCount() const {
					return mActiveSlotCount;
				}

				/// @brief Le côté de l'atlas.
				/// @return La taille en pixels.
				uint32 GetAtlasSize() const {
					return mCfg.atlasSize;
				}

			private:
				// Allocation slots pour chaque light castShadow=true.
				void AllocSlotsForLights(const NkCamera3D &mainCam, const NkVector<NkLightDesc> &lights);
				void AllocSlotsDirectional(const NkCamera3D &mainCam, const NkLightDesc &light, uint32 lightIdx);
				void AllocSlotsSpot(const NkLightDesc &light, uint32 lightIdx);
				void AllocSlotsPoint(const NkLightDesc &light, uint32 lightIdx);
				// (22/12/2026) une lumiere (le corps de l'ancienne boucle), et le partage de l'atlas plein par priorite
				void AllocSlotsOne(const NkCamera3D &mainCam, const NkVector<NkLightDesc> &lights, uint32 i);
				void AllocSlotsParPriorite(const NkCamera3D &mainCam, const NkVector<NkLightDesc> &lights,
										   uint32 numLights);

				// Helper : calcule splits CSM log+uniform blend.
				void ComputeCascadeSplits(float32 nearP, float32 farP, float32 lambda, uint32 numCascades,
										  float32 outSplits[kMaxCascades]) const;

				// Helper : compute light view+proj pour CSM cascade [c].
				// Reprend le pattern de NkShadowSystem (sphere-fit + texel snap).
				void ComputeDirectionalCascade(const NkCamera3D &mainCam, const NkLightDesc &light, uint32 cascadeIdx,
											   float32 splitNear, float32 splitFar, uint32 tilePx, NkMat4f &outView,
											   NkMat4f &outProj) const;

				// Upload du UBO ShadowSlots (apres BeginFrame).
				void UploadSlotsUBO();

				// Bug ombres DX12 : NkMat4f::Orthogonal/Perspective produisent un Z NDC en
				// [-1,1] (convention OpenGL). Sur VK/DX11/DX12 le rasterizer attend [0,1] :
				// sans correction, la moitie proche des casters est clippee (Z<0) -> atlas
				// d'ombre vide -> SampleCmp retourne « tout en ombre » -> scene noire. On
				// compose donc clipZ01 (z->0.5z+0.5) dans renderMatrix pour VK/DX11/DX12,
				// EXACTEMENT comme la projection camera principale (cf. NkRender3D.cpp:811).
				// Quand cette correction est appliquee, le shader ne doit PAS refaire le
				// remap *0.5+0.5 sur p.z -> on signale via globalCfg.z (0=deja [0,1], 1=GL).
				void ApplyDepthClipCorrection(NkMat4f &m) const;
				bool DepthIsZeroToOne() const; // true sur VK/DX11/DX12

				// ----- members -----
				NkIDevice *mDevice = nullptr;
				NkMeshSystem *mMesh = nullptr;
				NkMaterialSystem *mMat = nullptr;
				NkRender3D *mRender3D = nullptr;
				NkVirtualShadowMapsConfig mCfg;

				NkTextureHandle mAtlasRhi;
				NkSamplerHandle mShadowSampler;	   // compare-mode pour PCF
				NkSamplerHandle mShadowRawSampler; // sans compare, pour PCSS blocker
				// ShadowSlotsUBO en RING multi-frame (sinon data hazard sur 3 frames
				// in flight : CPU ecrase l'UBO pendant que GPU lit encore -> flickering).
				NkVector<NkBufferHandle> mUBOSlotsRing;
				uint32 mFramesInFlight = 3;
				uint32 mCurFrameSlot = 0;
				NkFramebufferHandle mShadowFB; // FBO depth-only avec mAtlasRhi
				NkRenderPassHandle mShadowRP;  // RP auto-cree par CreateFramebuffer (VK)
				NkPipelineHandle mPipeline;	   // shadow depth-only pipeline (shared)

				NkShadowAtlasPacker mPacker;
				NkShadowSlot mSlots[kMaxShadowSlots];
				// Instantane des emplacements au DERNIER RENDU : en mode statique,
				// on restaure ces matrices-la au lieu de les recalculer depuis la
				// lumiere courante. Sans ca, deplacer la lumiere en statique
				// combinait matrice NEUVE et profondeur ANCIENNE -- ombre fausse ;
				// ou bien l'ombre suivait, et le statique n'existait pas.
				NkShadowSlot mSlotsPrev[kMaxShadowSlots];
				// Au moins une ombre figee ne correspond plus a la scene
				// (recalcule par AllocSlotsForLights a chaque frame).
				bool mPendingRecalc = false;
				// (22/12/2026) une lumiere n'a pas eu toute sa place (AllocSlotsParPriorite) ; le partage en cours (les
				// echecs y sont attendus : pas d'avertissement) ; le dernier partage dit au journal
				bool mFull = false, mFullSilent = false;
				uint32 mPrioritePrivees = 0xFFFFFFFFu, mPrioriteReduites = 0xFFFFFFFFu;
				uint32 mActiveSlotCount = 0;
				int32 mFirstSlotPerLight[kMaxLightsShadow]; // -1 si pas de shadow
				int32 mSlotCountPerLight[kMaxLightsShadow];

				// NkVSM v1 : cache d'etat per-light pour shadowStatic=true.
				// Persiste a travers BeginFrame (pas reset).
				NkLightShadowCache mLightCache[kMaxLightsShadow];
				// Empreinte des casters de la frame precedente : sa variation dit
				// que la GEOMETRIE a bouge, et interdit alors de reutiliser les
				// depth maps en cache -- sinon l'ombre reste a l'ancienne place de
				// l'objet, meme si la lumiere, elle, n'a pas bouge.
				uint64 mLastCasterStamp = 0;
				bool mCastersMoved = true;
				// Diagnostics : nb de slots rendered vs cached cette frame.
				uint32 mRenderedSlotsCount = 0;
				uint32 mCachedSlotsCount = 0;

			public:
				/// @brief Diag : nb de slots qui ont reellement rendered cette frame
				/// (les autres ont ete cached). Indique l'efficacite du caching.
				uint32 GetRenderedSlotsCount() const {
					return mRenderedSlotsCount;
				}

				/// @brief Le nombre de places gardées.
				/// @return Le compte.
				uint32 GetCachedSlotsCount() const {
					return mCachedSlotsCount;
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVIRTUALSHADOWMAPS_H__
