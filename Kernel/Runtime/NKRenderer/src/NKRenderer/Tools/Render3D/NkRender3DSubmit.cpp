/**
 * @file NkRender3DSubmit.cpp
 * @brief NkRender3D : fermeture, réserve d'objets, début de scène, soumission et tri des appels de dessin.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRender3D.h"
#include "../Shadow/NkShadowSystem.h"
#include "../Shadow/NkVirtualShadowMaps.h"
#include "../Environment/NkEnvironmentSystem.h"
#include "../VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Core/NkRendererConfig.h" // NkUnits() pour triplanar
#include "NKRenderer/Core/NkLightLaw.h"		  // ce qu'une lampe envoie : la meme loi que le rebond
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMatcapLibrary.h"
#include "NKFileSystem/NkFile.h" // tables LTC (Resources/NKRenderer/LUT)
#include "NKRenderer/Core/NkRendererResourcePath.h"
#include "NkDepthSort.h"							   // (sim-cabine, 12/11) le tri stable des dessins
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h" // (18/11/2026) NkMotionLikeGeometryGL (NK_MOTION_GL_FLIP)
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h" // (19/11/2026) la gigue des sous-images du mode film
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (23/12/2026) NK_DEFLIGHT_NDCY, sans atof
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h" // les compteurs de la passe miroir, sur la sortie
#include "NKLogger/NkLog.h"
#include <cstring>
#include <algorithm>
#include "NkRender3DInternal.h"

namespace nkentseu {
	namespace renderer {

		// CUMUL SUR TOUTE LA VIE DU PROCESSUS. `mCullStats` est remis a zero a
		// chaque image : il ne peut pas repondre a « combien au total ». Ce
		// compteur-ci est lu une fois, a l'arret, et donne le chiffre qu'on
		// cherche sans avoir a scruter chaque image.
		static uint64 sUnsetAABBTotal = 0;
		static uint64 sSubmitTotal = 0;

		// (09/12/2026) LES DESSINS HORS DU MIROIR : la passe miroir (FlushIntoRT) redessinait TOUT ce
		// que la camera principale voit (culling a la soumission), et les lots instancies SANS aucun culling. Un dessin
		// dont l'etendue REFLECHIE (les 8 coins par la matrice miroir) sort du cone de la camera ne peut allumer aucun
		// pixel de la cible : il est ecarte. Seulement pour la cible PBR (planPbr) ; NK_MIROIR_SANS_CULL=1 : sans
		// (contre-epreuve). Les compteurs de la derniere passe sont dits une fois (sortie).
		// MESURE (hall v8, vue H1, sol au diviseur 2) : 0 dessin ecarte sur 43 -- la scene est faite de gros dessins
		// fusionnes, que leur etendue reflechie garde toujours dans le cone ; le temps de la passe ne bouge pas (17,03
		// contre 16,92 ms sans). Garde pour les lots instancies (aucun culling en miroir avant) et les scenes en petits
		// dessins.
		NkAABB AABBInMirror(const NkMat4f &miroir, const NkAABB &b) {
			NkAABB r;
			for (uint32 k = 0; k < 8u; ++k) {
				const NkVec3f c{(k & 1u) ? b.max.x : b.min.x, (k & 2u) ? b.max.y : b.min.y,
								(k & 4u) ? b.max.z : b.min.z};
				const NkVec3f m = miroir.TransformPoint(c);
				r.min = {m.x < r.min.x ? m.x : r.min.x, m.y < r.min.y ? m.y : r.min.y, m.z < r.min.z ? m.z : r.min.z};
				r.max = {m.x > r.max.x ? m.x : r.max.x, m.y > r.max.y ? m.y : r.max.y, m.z > r.max.z ? m.z : r.max.z};
			}
			return r;
		}

		uint32 sDrawMirror = 0;
		uint32 sMiroirEcartes = 0;

		bool MirrorWithoutCull() {
			// par le module d'environnement de Nkentseu, pas par getenv de la bibliotheque C
			// static const bool sSans = getenv("NK_MIROIR_SANS_CULL") != nullptr;
			static const bool sWithout = nkentseu::env::GetEnvVar("NK_MIROIR_SANS_CULL") != nullptr;
			return sWithout;
		}

		void NkRender3D::Shutdown() {
			mClouds.Shutdown();
			mRain.Shutdown();
			// -- LE CHIFFRE QUE L'ON CHERCHE, DIT UNE FOIS ----------------------
			// Combien de soumissions, sur toute la vie de ce processus, portaient
			// une etendue JAMAIS RENSEIGNEE -- donc ecartee en silence par le
			// culling. Zero = le piege est dormant dans cette application. Non nul
			// = de la geometrie disparait aujourd'hui sans que personne ne le voie.
			if (sSubmitTotal > 0) {
				logger.Info("[NkRender3D] bilan etendues : {0} non renseignee(s) sur {1} soumission(s)\n",
							(uint32)sUnsetAABBTotal, (uint32)sSubmitTotal);
			}
			if (mSkyboxPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSkyboxPipeline);
				mSkyboxPipeline = {};
			}
			if (mSkyboxMiroirPipeline.IsValid()) { // (14/12/2026, rendu-tr-socle, D4)
				mDevice->DestroyPipeline(mSkyboxMiroirPipeline);
				mSkyboxMiroirPipeline = {};
			}
			if (mGridPipeline.IsValid()) {
				mDevice->DestroyPipeline(mGridPipeline);
				mGridPipeline = {};
			}
			if (mSkinPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSkinPipeline);
				mSkinPipeline = {};
			}
			if (mShadowPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowPipeline);
				mShadowPipeline = {};
			}
			if (mShadowSkinPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowSkinPipeline);
				mShadowSkinPipeline = {};
			}
			if (mPBRBlendPipeline.IsValid()) {
				mDevice->DestroyPipeline(mPBRBlendPipeline);
				mPBRBlendPipeline = {};
			}
			if (mPBRBlendBackPipeline.IsValid()) {
				mDevice->DestroyPipeline(mPBRBlendBackPipeline);
				mPBRBlendBackPipeline = {};
			}
			if (mShadowLinearPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowLinearPipeline);
				mShadowLinearPipeline = {};
			}
			if (mShadowAlphaPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowAlphaPipeline);
				mShadowAlphaPipeline = {};
			}
			if (mShadowInstancePipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowInstancePipeline);
				mShadowInstancePipeline = {};
			}
			if (mPBRPipeline.IsValid()) {
				mDevice->DestroyPipeline(mPBRPipeline);
				mPBRPipeline = {};
			}
			if (mSsrGeoPipeline.IsValid()) { // la pre-passe des reflets
				mDevice->DestroyPipeline(mSsrGeoPipeline);
				mSsrGeoPipeline = {};
			}
			// Sélection outline silhouette : pipelines + layout/set du sampler masque.
			if (mSelMaskPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelMaskPipeline);
				mSelMaskPipeline = {};
			}
			if (mSelOutlinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelOutlinePipeline);
				mSelOutlinePipeline = {};
			}
			if (mSelTexSet.IsValid()) {
				mDevice->FreeDescriptorSet(mSelTexSet);
				mSelTexSet = {};
			}
			if (mSelTexLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mSelTexLayout);
				mSelTexLayout = {};
			}
			// (07/12/2026) rendu dessine : pipelines + layout/set du masque d'encre.
			if (mMaskDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mMaskDrawPipeline);
				mMaskDrawPipeline = {};
			}
			if (mInkDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mInkDrawPipeline);
				mInkDrawPipeline = {};
			}
			if (mDrawTexSet.IsValid()) {
				mDevice->FreeDescriptorSet(mDrawTexSet);
				mDrawTexSet = {};
			}
			if (mDrawTexLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mDrawTexLayout);
				mDrawTexLayout = {};
			}
			// Les shader handles sont detenus par NkShaderLibrary, pas a detruire ici.
			for (auto &s : mGlobalSetRing)
				if (s.IsValid())
					mDevice->FreeDescriptorSet(s);
			for (auto &s : mGlobalSetMirrorRing)
				if (s.IsValid())
					mDevice->FreeDescriptorSet(s);
			// Phase F.B.1 : free le pool object 2D (frame x drawIdx).
			for (auto &perFrame : mObjectSetPool) {
				for (auto &s : perFrame)
					if (s.IsValid())
						mDevice->FreeDescriptorSet(s);
				perFrame.Clear();
			}
			mGlobalSetRing.Clear();
			mGlobalSetMirrorRing.Clear();
			mObjectSetPool.Clear();
			if (mGlobalLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mGlobalLayout);
			}
			if (mObjectLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mObjectLayout);
			}
			for (auto &b : mUBOCameraRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			for (auto &b : mUBOCameraMirrorRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			for (auto &perFrame : mUBOObjectPool) {
				for (auto &b : perFrame)
					if (b.IsValid())
						mDevice->DestroyBuffer(b);
				perFrame.Clear();
			}
			for (auto &b : mUBOLightsRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			mUBOCameraRing.Clear();
			mUBOCameraMirrorRing.Clear();
			mUBOObjectPool.Clear();
			mUBOLightsRing.Clear();
			for (auto &b : mUBOBonesRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			mUBOBonesRing.Clear();
			for (auto &perFrame : mUBOBonesPool)
				for (auto &b : perFrame)
					if (b.IsValid())
						mDevice->DestroyBuffer(b);
			mUBOBonesPool.Clear();
			for (auto &perFrame : mUBOShadowInstPool) {
				for (auto &b : perFrame)
					if (b.IsValid())
						mDevice->DestroyBuffer(b);
				perFrame.Clear();
			}
			mUBOShadowInstPool.Clear();
			if (mDefaultCubeWhite.IsValid()) {
				mDevice->DestroyTexture(mDefaultCubeWhite);
				mDefaultCubeWhite = {};
			}

			// DEBUG triangle resources
			if (mDebugPipeline.IsValid()) {
				mDevice->DestroyPipeline(mDebugPipeline);
				mDebugPipeline = {};
			}
			if (mDebugVBO.IsValid()) {
				mDevice->DestroyBuffer(mDebugVBO);
				mDebugVBO = {};
			}
			if (mDebugIBO.IsValid()) {
				mDevice->DestroyBuffer(mDebugIBO);
				mDebugIBO = {};
			}
			// Lignes + triangles debug (gizmos/cage/faces éditeur).
			if (mLinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mLinePipeline);
				mLinePipeline = {};
			}
			if (mLinePipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mLinePipelineNoDepth);
				mLinePipelineNoDepth = {};
			}
			for (uint32 s = 0; s < (uint32)mLineVBORing.Size(); s++)
				if (mLineVBORing[s].IsValid())
					mDevice->DestroyBuffer(mLineVBORing[s]);
			mLineVBORing.Clear();
			mLineVBORingCap.Clear();
			if (mTriPipeline.IsValid()) {
				mDevice->DestroyPipeline(mTriPipeline);
				mTriPipeline = {};
			}
			if (mTriPipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mTriPipelineNoDepth);
				mTriPipelineNoDepth = {};
			}
			for (uint32 s = 0; s < (uint32)mTriVBORing.Size(); s++)
				if (mTriVBORing[s].IsValid())
					mDevice->DestroyBuffer(mTriVBORing[s]);
			mTriVBORing.Clear();
			mTriVBORingCap.Clear();
			for (uint32 s = 0; s < (uint32)mNgonWireRing.Size(); s++)
				if (mNgonWireRing[s].IsValid())
					mDevice->DestroyBuffer(mNgonWireRing[s]);
			mNgonWireRing.Clear();
			mNgonWireRingCap.Clear();
			mNgonWireDirtyLo.Clear();
			mNgonWireDirtyHi.Clear();
			mNgonWireCPU.Clear();
			mNgonWireN = 0;
			{
				NkVector<NkBufferHandle> *rings[3] = {&mEditLineRing, &mEditTriRing, &mEditPointRing};
				NkVector<uint32> *caps[3] = {&mEditLineRingCap, &mEditTriRingCap, &mEditPointRingCap};
				NkVector<uint8> *dirt[3] = {&mEditLineDirty, &mEditTriDirty, &mEditPointDirty};
				NkVector<float32> *cpus[3] = {&mEditLineCPU, &mEditTriCPU, &mEditPointCPU};
				for (uint32 k = 0; k < 3u; k++) {
					for (uint32 s = 0; s < (uint32)rings[k]->Size(); s++)
						if ((*rings[k])[s].IsValid())
							mDevice->DestroyBuffer((*rings[k])[s]);
					rings[k]->Clear();
					caps[k]->Clear();
					dirt[k]->Clear();
					cpus[k]->Clear();
				}
				mEditLineN = 0;
				mEditTriN = 0;
				mEditPointN = 0;
			}
			if (mEditPointPipeline.IsValid()) {
				mDevice->DestroyPipeline(mEditPointPipeline);
				mEditPointPipeline = {};
			}
			if (mEditPointPipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mEditPointPipelineNoDepth);
				mEditPointPipelineNoDepth = {};
			}
			mDebugInited = false;
		}

		// ── Scene ─────────────────────────────────────────────────────────────────
		void NkRender3D::GrowObjectPool(uint32 newCap) {
			if (newCap > kObjectPoolHardMax)
				newCap = kObjectPoolHardMax;
			if (newCap <= mObjectPoolCap || !mDevice)
				return;

			// Alloc les nouveaux buffers + descriptor sets pour CHAQUE frame-in-flight
			// (HORS render pass : appelé depuis ResetFrame). Réplique le pré-bind d'Init :
			// binding1 = ObjectUBO du slot, binding4 = bones ring de la frame (défaut ;
			// réécrit dynamiquement par les draws instanciés/skinnés).
			// (20/11/2026) UN REFUS PLAFONNE LE POOL, IL NE LE CASSE PLUS. Le pool de descripteurs
			// du dorsal est fini (Vulkan : 12 288 jeux, 20 480 tampons d'uniformes) ; 4096 dessins x 3 images en vol x
			// 2 tampons par jeu le depassent. Avant : un jeu refuse restait dans le pool (Vulkan le rendait meme
			// VALIDE, nul dedans) et un dessin l'utilisait : plantage (NKCraft, 4 lampes et plus). Desormais : la
			// capacite retombe au premier indice qui n'a pas pu etre alloue POUR TOUTES les images, le reste est rendu,
			// et la croissance s'arrete (mObjectPoolBloque). Les gardes « pool overflow » des dessins font le reste,
			// comme avant.
			uint32 capOk = newCap;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				const uint32 old = (uint32)mUBOObjectPool[i].Size();
				mUBOObjectPool[i].Resize(newCap);
				mObjectSetPool[i].Resize(newCap);
				for (uint32 d = old; d < newCap; d++) {
					if (d >= capOk) {
						mUBOObjectPool[i][d] = {};
						mObjectSetPool[i][d] = {};
						continue;
					}
					mUBOObjectPool[i][d] = mDevice->CreateBuffer(NkBufferDesc::Uniform(kObjectUBOBytes));
					NkDescSetHandle os = mDevice->AllocateDescriptorSet(mObjectLayout);
					mObjectSetPool[i][d] = os;
					if (!os.IsValid() || !mUBOObjectPool[i][d].IsValid()) {
						capOk = d;
						continue;
					}
					mDevice->BindUniformBuffer(os, 1, mUBOObjectPool[i][d]);
					if (i < mUBOBonesRing.Size() && mUBOBonesRing[i].IsValid())
						mDevice->BindUniformBuffer(os, 4, mUBOBonesRing[i]);
				}
			}
			if (capOk < newCap) {
				// rendre ce qui depasse la capacite commune, dans toutes les images
				for (uint32 i = 0; i < mFramesInFlight; i++) {
					for (uint32 d = capOk; d < (uint32)mObjectSetPool[i].Size(); d++) {
						if (mObjectSetPool[i][d].IsValid())
							mDevice->FreeDescriptorSet(mObjectSetPool[i][d]);
						if (mUBOObjectPool[i][d].IsValid())
							mDevice->DestroyBuffer(mUBOObjectPool[i][d]);
					}
					mUBOObjectPool[i].Resize(capOk);
					mObjectSetPool[i].Resize(capOk);
				}
				mObjectPoolBloque = true;
				logger.Error(
					"[NkRender3D] pool d'objets : allocation refusee (descripteurs du dorsal epuises) : plafonne a {0} "
					"(demande {1}, x{2} images) ; les dessins au-dela sont ecartes (pool overflow)\n",
					capOk, newCap, mFramesInFlight);
				if (capOk > mObjectPoolCap)
					mObjectPoolCap = capOk;
				return;
			}
			logger.Info("[NkRender3D] Object pool grown: {0} -> {1} (x{2} frames)\n", mObjectPoolCap, newCap,
						mFramesInFlight);
			mObjectPoolCap = newCap;
		}

		// (21/12/2026) AGRANDIR AVANT DE MANQUER : la garde de chaque dessin passe par ici. Avant, le pool ne
		// grandissait qu'entre deux images (ResetFrame), d'un facteur deux : une ville de 8 100 cubes perdait des
		// dessins pendant 4 images de suite, des objets clignotaient. Creer un tampon et un jeu de descripteurs est une
		// operation de l'hote : elle est permise pendant une passe, sur tous les dorsaux ; les jeux deja lies ne
		// bougent pas (le pool ne contient que leurs poignees). NK_POOL_OBJETS_AVANT=1 : la croissance d'avant (la
		// contre-epreuve).
		bool NkRender3D::AvailableObjects(uint32 howMany) {
			const uint32 needed = mObjectDrawIdx + howMany;
			if (needed <= mObjectPoolCap)
				return true;
			static const bool sBefore = env::GetEnvVar("NK_POOL_OBJETS_AVANT") != nullptr;
			if (!sBefore && !mObjectPoolBloque && needed <= kObjectPoolHardMax) {
				uint32 cap = mObjectPoolCap;
				while (cap < needed)
					cap *= 2u;
				GrowObjectPool(cap);
				if (needed <= mObjectPoolCap)
					return true;
			}
			++mRefusedObjects;
			return false;
		}

		void NkRender3D::ResetFrame() {
			// Appelee une seule fois par frame depuis NkRendererImpl::BeginFrame.
			// Reset l'index du pool d'UBO objets pour la nouvelle frame.
			// Doit NE PAS etre fait dans BeginScene : si la frame a deux passes
			// (ex: passe miroir + passe principale), reset entre les deux ecrase
			// les UBOs de la 1ere passe au moment du Execute() differe (backend GL).
			// Croissance dynamique du pool object-UBO : si la frame précédente a
			// atteint (donc frôlé/dépassé) la capacité, on double AVANT la nouvelle
			// frame (ici = hors render pass). mObjectDrawIdx est plafonné à mObjectPoolCap
			// par les guards → « == cap » signale un besoin non satisfait. Converge en
			// quelques frames ; les guards évitent tout crash entre-temps.
			if (mObjectDrawIdx >= mObjectPoolCap && mObjectPoolCap < kObjectPoolHardMax && !mObjectPoolBloque) {
				GrowObjectPool(mObjectPoolCap * 2);
			}
			mObjectDrawIdx = 0;
			mShadowSlots[0] = mShadowSlots[1] = kShadowNoSlots; // les blocs des projeteurs : a reecrire
			mShadowInstIdx = 0; // pool d'instances shadow : reset pour la nouvelle frame

			// -- LE CHIFFRE NE DOIT PAS DEPENDRE D'UNE FERMETURE PROPRE ---------
			// La ligne de `Shutdown` ne s'ecrit que si l'application se ferme
			// normalement. Or on mesure justement des applications qu'on arrete a
			// la main, et une mesure qui disparait quand on tue le processus n'est
			// pas une mesure. On la repete donc periodiquement.
			static uint64 sImages = 0;
			if ((++sImages % 60ull) == 0ull && sSubmitTotal > 0) {
				logger.Info("[NkRender3D] bilan etendues : {0} non renseignee(s) sur {1} soumission(s) "
							"(image {2})\n",
							(uint32)sUnsetAABBTotal, (uint32)sSubmitTotal, (uint32)sImages);
			}
		}

		void NkRender3D::BeginScene(const NkSceneContext &ctx) {
			mCtx = ctx;
			// (22/12/2026) LE BUDGET D'OMBRES (NkLightLaw.h, NkLightsShadowBudget) : les N lumières qui
			// comptent le plus pour la vue gardent leur carte, ici, avant que l'atlas et le tampon des lumières ne la
			// lisent. NK_OMBRES_BUDGET=<n> (defaut 4 : le soleil et trois lampes) ; 32 : sans budget (l'avant).
			{
				static int32 sBudget = -1;
				static uint32 sPriveesDites = 0xFFFFFFFFu;
				if (sBudget < 0) {
					const char *v = env::GetEnvVar("NK_OMBRES_BUDGET");
					sBudget = 4;
					if (v && v[0] >= '0' && v[0] <= '9') {
						sBudget = 0;
						for (const char *c = v; *c >= '0' && *c <= '9' && sBudget < 1000; ++c)
							sBudget = sBudget * 10 + (*c - '0');
					}
				}
				const uint32 privees =
					NkLightsShadowBudget(mCtx.lights, mCtx.camera.GetData().position, (uint32)sBudget);
				if (privees != sPriveesDites) { // au journal quand le nombre change, pas a chaque image
					sPriveesDites = privees;
					logger.Info("[ombres] budget {0} : {1} lumiere(s) sans carte sur {2}\n", sBudget, privees,
								(uint32)mCtx.lights.Size());
				}
			}
			mInScene = true;
			FollowClouds();
			FollowRain();
			// TAA : une phase de jitter par FRAME (ici, pas dans UploadUBOs qui peut
			// etre appele plusieurs fois : passe miroir, et jitterait alors chaque
			// passe differemment, ce qui casserait la coherence de la profondeur).
			if (mTAAJitter)
				mTAAJitterIdx++;
			// ── LA VUE-PROJECTION DE L'IMAGE PRECEDENTE, POUR LES VECTEURS DE
			// MOUVEMENT (17/09/2026). Elle est archivee ICI, au meme endroit et
			// pour la meme raison que la phase de jitter : UNE FOIS PAR IMAGE.
			// La poser dans `UploadUBOs` serait faux -- celui-la peut s'executer
			// plusieurs fois dans la meme image (passe miroir), et la « precedente »
			// deviendrait alors la passe d'a cote, pas l'image d'avant.
			// ⚠️ C'est la version DE-JITTREE qui est archivee : un vecteur de
			// mouvement decrit le deplacement de la GEOMETRIE, pas celui de la
			// grille d'echantillonnage.
			mPrevRenderViewProjNoJitter = mRenderViewProjNoJitter;
			mHasPrevRenderViewProj = mFrameCountSeen > 0;
			mFrameCountSeen++;
			mOpaque.Clear();
			mTransparent.Clear();
			mShadowCasters.Clear();
			mInstanced.Clear();
			mSkinned.Clear();
			mSelection.Clear();					   // file de sélection (outline silhouette) : re-soumise par frame
			mSelectionActive.Clear();			   // marqueur d'objet actif, parallèle à mSelection
			mCullStats = NkCullStats{};			   // stats de culling : nouvelles soumissions
			mShadowStamp = 1469598103934665603ull; // FNV-1a : nouvelle empreinte
			mDrawingRadiusPx = 0.f;				   // largeurs d'encre : celles des soumissions de l'image
			mDrawingInnerPx = 0.f;
			// mObjectDrawIdx N'EST PAS reset ici : voir ResetFrame() ci-dessus.
		}

		// ── RENDU DESSINE (07/12/2026) ──────────────────────────
		void NkRender3D::RecordInk(const NkDrawCall3D &dc) {
			if (!mMat || !dc.material.IsValid())
				return;
			NkMaterialInstance *mi = mMat->GetInstance(dc.material);
			const float32 w = mi ? mMat->InstanceInkPx(mi) : 0.f;
			if (w <= 0.f)
				return;
			if (w > mDrawingRadiusPx)
				mDrawingRadiusPx = w;
			const float32 wi = mi->GetToon().drawing.w;
			if (wi > mDrawingInnerPx)
				mDrawingInnerPx = wi;
			if (!mDrawingActive) {
				mDrawingActive = true;
				mDrawGraphDirty = true;
				logger.Info("[NkRender3D] rendu dessine : encre demandee, passes DessinMasque + DessinEncre "
							"ajoutees a la prochaine image\n");
			}
		}

		// ── Submit ────────────────────────────────────────────────────────────────
		void NkRender3D::Submit(const NkDrawCall3D &dc) {
			if (!dc.visible)
				return;

			NkVec3f camPos = mCtx.camera.GetPosition();
			NkVec3f center = dc.aabb.Center();
			float32 dx = center.x - camPos.x, dy = center.y - camPos.y, dz = center.z - camPos.z;
			float32 depth = dx * dx + dy * dy + dz * dz;

			// Caster d'ombre : collecte AVANT le culling camera. Un objet hors
			// champ camera peut projeter une ombre dans la zone visible ; il
			// doit donc entrer dans la passe shadow meme s'il est cull du rendu
			// principal. (Cause racine "objets sans ombre" : avant, le culling
			// camera retirait le caster de mOpaque, et la passe shadow iterait
			// sur mOpaque.)
			if (dc.castShadow) {
				mShadowCasters.PushBack({dc, depth});
				// EMPREINTE DE LA GEOMETRIE OMBRANTE. Le cache NkVSM ne surveillait
				// que la LUMIERE : un objet deplace laissait donc son ombre figee a
				// son ancienne place (ombre "detachee" constatee par Rihen). On
				// resume ici, au seul endroit ou passent tous les casters, la pose
				// et l'identite de chacun ; le VSM invalide son cache des que ce
				// resume change.
				for (int32 k = 0; k < 16; ++k) {
					uint32 bits = 0;
					std::memcpy(&bits, &dc.transform.data[k], sizeof(bits));
					mShadowStamp = (mShadowStamp ^ (uint64)bits) * 1099511628211ull;
				}
				mShadowStamp = (mShadowStamp ^ dc.mesh.id) * 1099511628211ull;
			}

			// Culling camera : uniquement pour le rendu visible (mOpaque).
			mCullStats.opaqueSubmitted++;
			sSubmitTotal++;
			// -- MESURE (26/09/2026) : L'ETENDUE A-T-ELLE ETE RENSEIGNEE ? -------
			// `NkAABB` naît inversee et ce culling l'ecarte : un appelant qui
			// oublie `dc.aabb` perd sa geometrie SANS UN MOT. On compte ici, sans
			// rien changer au comportement, pour savoir combien d'objets
			// disparaissent aujourd'hui dans les vraies applications. Le chiffre
			// decide du correctif, pas l'inverse.
			if (AABBNonRenseignee(dc.aabb)) {
				mCullStats.aabbNonRenseignee++;
				sUnsetAABBTotal++;
				// -- ECHOUER OUVERT ET BAVARD, PLUTOT QUE FERME ET MUET ---------
				// Une etendue restee inversee veut dire « PERSONNE N'A RENSEIGNE
				// l'etendue », pas « il n'y a rien ». Le culling en tirait
				// « invisible » -- la plus destructrice des deux lectures, et sans
				// un mot. Un objet qui apparait par erreur se voit et se corrige ;
				// un objet qui disparait en silence coute une soiree : il en a
				// coute une, le 25/09, sur `nkdemodepliageuv`.
				//
				// MESURE AVANT CHANGEMENT (26/09/2026) : 0 soumission concernee sur
				// 7 797 dans NKCraft, 0 sur 2 999 dans NkAnimaEditor. Le piege
				// etait donc REEL MAIS DORMANT -- ce garde-fou ne change aucune
				// image d'aujourd'hui, il protege les 110 fichiers qui appellent
				// `Submit` et ceux qui viendront.
				//
				// `NK_AABB_VIDE_CULL=1` retablit l'ancien comportement : sans ce
				// retour en arriere, aucun banc ne pourrait faire rougir la regle.
				static bool sReported = false;
				static const bool sCullEmpty = (std::getenv("NK_AABB_VIDE_CULL") != nullptr);
				if (!sReported) {
					sReported = true;
					logger.Warn("[NkRender3D] AABB NON RENSEIGNEE sur une soumission (mesh id={0}) : "
								"l'etendue est restee inversee. Elle est traitee comme VISIBLE. "
								"Remplissez `NkDrawCall3D::aabb` en MONDE -- sinon le culling ne "
								"peut pas faire son travail.\n",
								dc.mesh.id);
				}
				if (!sCullEmpty) {
					if (dc.alpha < 0.999f)
						mTransparent.PushBack({dc, depth});
					else {
						mOpaque.PushBack({dc, depth});
						RecordInk(dc); //
					}
					return;
				}
			}
			if (!mCtx.camera.IsAABBVisible(dc.aabb)) {
				mCullStats.opaqueCulled++;
				return;
			}
			// TRANSPARENT (alpha < 1) : file dediee, triee arriere->avant et
			// fusionnee apres les opaques : l'opacite du panneau devient
			// reelle (11 aout, demande de Rihen).
			// L'OPACITE SEULE DECIDE. Router aussi les familles transparentes
			// (le Verre) quelle que soit leur opacite etait une erreur : depuis
			// que l'opacite est un PLANCHER (a = op + (1-op) x Fresnel), un
			// verre a 1 est REELLEMENT opaque. Or la file transparente n'ecrit
			// pas la profondeur : l'objet ne s'inscrivait donc pas dans le
			// tampon, et les axes du plan se voyaient AU TRAVERS d'un cube
			// pourtant plein (Rihen, 12 aout). Rendu en file opaque, il ecrit
			// sa profondeur, occulte ce qui passe derriere, et garde son propre
			// shader (FlushOpaque binde le pipeline du materiau).
			if (dc.alpha < 0.999f) {
				mTransparent.PushBack({dc, depth});
				return;
			}
			mOpaque.PushBack({dc, depth});
			RecordInk(dc); //
		}

		void NkRender3D::SubmitMany(const NkDrawCall3D *dcs, uint32 count) {
			for (uint32 i = 0; i < count; i++)
				Submit(dcs[i]);
		}

		void NkRender3D::SubmitInstanced(const NkDrawCallInstanced &dc) {
			mInstanced.PushBack(dc);
		}

		NkAABB NkRender3D::GetShadowCasterBounds() const {
			NkAABB b; // min = +inf, max = -inf (cf. NkRendererTypes.h)
			for (const auto &sdc : mShadowCasters)
				b.Merge(sdc.dc.aabb);
			for (const auto &idc : mInstanced)
				b.Merge(idc.aabb);
			// (08/10/2026) Les maillages a squelette qui projettent : sans eux, la
			// cascade ajustee aux casters ne couvrait pas un personnage seul. Une
			// boite non renseignee (inversee) n'est pas fusionnee.
			for (const auto &sdc : mSkinned) {
				if (SkinnedCastsShadow(sdc) && sdc.aabb.min.x <= sdc.aabb.max.x)
					b.Merge(sdc.aabb);
			}
			// Aucun caster -> AABB "inverse" (min>max) ; retourne un cube unite.
			if (b.min.x > b.max.x) {
				b.min = {-1.f, -1.f, -1.f};
				b.max = {1.f, 1.f, 1.f};
			}
			return b;
		}

		// (08/10/2026) L'EMPREINTE D'UN MAILLAGE A SQUELETTE QUI PROJETTE : sa pose,
		// son identite ET ses os -- un personnage bouge sans que sa matrice change.
		// Meme resume FNV-1a que Submit ; le cache des cartes d'ombre s'invalide
		// des que le personnage s'anime.
		void NkRender3D::StampSkinnedCaster(const NkDrawCallSkinned &dc) {
			if (!SkinnedCastsShadow(dc))
				return;
			for (int32 k = 0; k < 16; ++k) {
				uint32 bits = 0;
				std::memcpy(&bits, &dc.transform.data[k], sizeof(bits));
				mShadowStamp = (mShadowStamp ^ (uint64)bits) * 1099511628211ull;
			}
			mShadowStamp = (mShadowStamp ^ dc.mesh.id) * 1099511628211ull;
			for (usize b = 0; b < dc.boneMatrices.Size(); ++b) {
				for (int32 k = 0; k < 16; ++k) {
					uint32 bits = 0;
					std::memcpy(&bits, &dc.boneMatrices[b].data[k], sizeof(bits));
					mShadowStamp = (mShadowStamp ^ (uint64)bits) * 1099511628211ull;
				}
			}
		}

		void NkRender3D::SubmitSkinned(const NkDrawCallSkinned &dc) {
			mSkinned.PushBack(dc);
			StampSkinnedCaster(dc);
		}

		void NkRender3D::SubmitSkinnedTinted(const NkDrawCallSkinned &dc, NkVec3f tint, float32 alpha) {
			NkDrawCallSkinned copy = dc;
			copy.tint = tint;
			copy.alpha = alpha;
			mSkinned.PushBack(copy);
			StampSkinnedCaster(copy);
		}

		// ── Sort ──────────────────────────────────────────────────────────────────
		// (sim-cabine, 12/11/2026) Le tri par INSERTION qui vivait ici recopiait des
		// SortedDC entiers (~400 octets, un NkVector) a chaque decalage : O(n2)
		// recopies lourdes (~2,5 ms par image dans le demonstrateur CAMRAIL, des
		// pieces proches soumises apres ~430 dessins). Il est GARDE, a l'identique
		// mais sur des indices, dans NkDepthSort.h (NkReferenceInsertionSort) :
		// c'est la reference des bancs et le repli si une profondeur est NaN.
		// Desormais : tri STABLE de CLES (profondeur rendue entiere) et d'indices,
		// en base 256, puis une seule permutation des dessins, par deplacements.
		// L'ordre final est EXACTEMENT celui de l'insertion (egalites departagees
		// par l'ordre d'arrivee). Ancien corps, pour memoire :
		//   for (i = 1; i < n; i++) { key = mOpaque[i]; j = i - 1;
		//     while (j >= 0 && mOpaque[j].depth > key.depth) { mOpaque[j+1] = mOpaque[j]; j--; }
		//     mOpaque[j+1] = key; }   (transparents : meme chose avec < , arriere -> avant)
		namespace {
			/// NK_TRI_EMPREINTE=<prefixe> : ecrit UNE fois, pour chaque file d'au moins
			/// 100 dessins, les profondeurs d'arrivee et l'ordre rendu (<prefixe>_<file>.txt).
			/// Le banc d'empreinte (demonstrateur, BancTri) le relit et le compare a
			/// l'ancien tri.
			void WriteFootprint(const char *file, const float32 *prof, const uint32 *order, uint32 n, uint32 size) {
				static bool sAlreadyOpaque = false, sAlreadyTransparent = false;
				bool &already = (file[0] == 'o') ? sAlreadyOpaque : sAlreadyTransparent;
				const char *prefix = nkentseu::env::GetEnvVar("NK_TRI_EMPREINTE");
				if (already || prefix == nullptr || prefix[0] == '\0' || n < 100u) {
					return;
				}
				already = true;
				NkVector<char> text;
				text.Resize((usize)n * 40u + 64u);
				usize pos = 0;
				auto write = [&](const char *fmt, float64 a, uint32 b) {
					const int l = NkSnprintf(text.Data() + pos, text.Size() - pos, fmt, a, b);
					pos += l > 0 ? (usize)l : 0u;
				};
				write("%.0f %u\n", (float64)n, size); // n, et la taille d'un dessin trie (octets)
				for (uint32 i = 0; i < n; ++i) {
					write("%.9g %u\n", (float64)prof[i], order[i]);
				}
				char path[512];
				NkSnprintf(path, sizeof(path), "%s_%s.txt", prefix, file);
				(void)NkFile::WriteAllText(path, text.Data());
			}

			void FingerprintCallback(const float32 *prof, const uint32 *order, uint32 n, void *datum) {
				const uint32 *info = static_cast<const uint32 *>(datum); // {taille, opaque ? 1 : 0}
				WriteFootprint(info[1] ? "opaques" : "transparents", prof, order, n, info[0]);
			}

			/// Trie une file de dessins par profondeur, croissante (opaques) ou
			/// decroissante (transparents) : NkSortByDepth (NkDepthSort.h),
			/// la meme fonction que mesure le banc du tri.
			template <typename T> void SortQueue(NkVector<T> &l, bool descending) {
				NkVector<float32> prof;
				NkVector<uint32> buffer;
				uint32 info[2] = {(uint32)sizeof(T), descending ? 0u : 1u};
				(void)NkSortByDepth(l.Data(), (uint32)l.Size(), descending, prof, buffer, &FingerprintCallback, info);
			}
		} // namespace

		void NkRender3D::SortDrawCalls() {
			SortQueue(mOpaque, false);
			// Transparents : ARRIERE -> AVANT (l'inverse des opaques), la
			// fusion alpha n'est correcte que dans cet ordre.
			SortQueue(mTransparent, true);
		}
	} // namespace renderer
} // namespace nkentseu
