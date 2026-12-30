/**
 * @file NkRendererImpl.cpp
 * @brief NKRenderer v5.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRendererImpl.h"
#include "NKCore/Text/NkSnprintf.h"
#include <cstring>
#include "NKRenderer/Tools/Reflection/NkPlanarReflectionSystem.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKTime/NkChrono.h"							// cap FPS : pacing haute précision (Now/Sleep)
#include "NKPlatform/NkEnv.h"							// (12/11) NK_MSAA
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h"	// (17/11) historique du TAA : RGBA16F (v2) / RGBA8 (v1)
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"	// (02/12/2026) les reglages des reflets, sans atof
#include "NKRenderer/Tools/PostProcess/NkPostChoice.h"	// (22/12/2026) l'ombre de contact : NkContactShadow
#include "NKRenderer/Tools/PostProcess/NkSsrDecision.h" // (02/12/2026) la decision des reflets (Vulkan, DX11)
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h" // (19/11) le mode film : la moyenne des sous-images en HDR
#include <cstdlib>									   // getenv (NK_FPS_CAP)
#include <cstdio>									   // sonde NK_AGENT_TONELDR
#include "NKImage/Core/NkImage.h"					   // sonde NK_AGENT_TONELDR : PNG du transient
#include "NKWindow/Core/NkSystemPump.h" // (25/12/2026) les evenements du systeme pendant le chargement (Android)

// Windows : ::Sleep() a une granularité ~15,6 ms par défaut -> le sleep du pacing
// FPS déborde le spin -> jitter (saccade/clignotement des ombres). timeBeginPeriod(1)
// passe la résolution du timer système à 1 ms -> Sleep précis -> pacing lisse.
// Forward-decl (winmm) pour éviter d'inclure <windows.h> dans ce TU.
#if defined(NKENTSEU_PLATFORM_WINDOWS)
extern "C" unsigned int __stdcall timeBeginPeriod(unsigned int uPeriod);
extern "C" unsigned int __stdcall timeEndPeriod(unsigned int uPeriod);
#endif

namespace nkentseu {
	namespace renderer {

		// (25/12/2026) Entre deux etapes du chargement, les evenements du systeme (Android : sans eux, un toucher
		// pendant le chargement faisait declarer l'application « ne repond pas ») ; voir NKWindow/Core/NkSystemPump.h.
		// Android seulement : ailleurs, NKRenderer ne lie pas NKWindow pour si peu.
		static inline void PomperChargement(const char *lieu) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
			if (NkLoadingInProgress()) {
				NkPumpSystemEvents(lieu);
			}
#else
			(void)lieu;
#endif
		}

		// Helper : alloue via le NkAllocator par defaut (NkAllocator::New utilise
		// _aligned_malloc, donc NkUniquePtr::Reset peut faire _aligned_free
		// proprement). Eviter `new T()` qui passe par malloc et provoque une
		// corruption heap au moment du free.
		template <typename T, typename... Args> static inline T *AllocOwned(Args &&...args) {
			return memory::NkGetDefaultAllocator().New<T>(traits::NkForward<Args>(args)...);
		}

		// ── Fabrique statique ─────────────────────────────────────────────────────
		NkRenderer *NkRenderer::Create(NkIDevice *device, const NkRendererConfig &cfg) {
			auto *renderer = memory::NkGetDefaultAllocator().New<NkRendererImpl>(device, cfg);
			if (!renderer->Initialize()) {
				memory::NkGetDefaultAllocator().Delete(renderer);
				return nullptr;
			}
			return renderer;
		}

		void NkRenderer::Destroy(NkRenderer *&renderer) {
			if (renderer) {
				renderer->Shutdown();
				memory::NkGetDefaultAllocator().Delete(static_cast<NkRendererImpl *>(renderer));
				renderer = nullptr;
			}
		}

		// ── Constructor / Destructor ──────────────────────────────────────────────
		NkRendererImpl::NkRendererImpl(NkIDevice *device, const NkRendererConfig &cfg) : mDevice(device), mCfg(cfg) {
		}

		NkRendererImpl::~NkRendererImpl() {
			Shutdown();
		}

		// ── Initialize ────────────────────────────────────────────────────────────
		// Init conditionnelle selon mCfg.subsystems (NkSubsystemFlags).
		// Chaque sous-systeme n'est cree QUE si son flag est present.
		// Les dependances internes sont validees : par exemple TEXT necessite
		// RENDER2D ; UI necessite RENDER2D + TEXT ; OVERLAY idem ; SHADOW
		// necessite RENDER3D ; etc.
		bool NkRendererImpl::Initialize() {
			if (mInitialized)
				return true;
			if (!mDevice) {
				NkRSetLastError(NkRResult::NK_RResult_Err_Invalid_Device, "NkRendererImpl::Initialize device==nullptr");
				return false;
			}
			logger.Info("[NkRendererImpl] Initialize start (api={0})\n", (int)mCfg.api);
			// ── C1 : `debugOverlay` IMPLIQUE le sous-systeme d overlay (2026-08-27) ──
			// ARBITRAGE DE RODOLF, lecture (A) sur trois proposees.
			// Le champ etait declare, documente, et n avait AUCUNE lecture : le poser
			// a true ne faisait rien. L allocation de NkOverlayRenderer etait pilotee
			// par le seul drapeau de sous-systeme NK_SubsystemFlags_Overlay.
			//
			// POURQUOI (A) ET PAS (B) « le renderer DESSINE le panneau ». Mesure du
			// 27/08 : DrawStats est appele par 18 sites, TOUS dans les applications,
			// et le renderer ne dessine JAMAIS le panneau lui-meme. ForEditor() a un
			// seul appelant, NKCraft, qui dessine DEJA ses stats
			// (NkDemo3D.cpp:10755). (B) lui aurait donne DEUX panneaux superposes.
			// Le panneau appartient a l application, pas au moteur.
			//
			// ⚠️ ET IL FALLAIT UN EFFET, PAS UNE TRACE. Un logger.Warn « debugOverlay
			// demande sans NK_SubsystemFlags_Overlay » aurait suffi a faire sortir ce champ de la
			// liste des candidats du detecteur -- « lu » -- SANS RIEN HONORER. La
			// ligne ci-dessous CHANGE CE QUE LE RENDERER ALLOUE, et le banc
			// NkDebugOverlayCheck le mesure par un avant/apres sur GetOverlay() :
			// sans NK_SubsystemFlags_Overlay, le drapeau a false rend nullptr et le drapeau a
			// true rend un overlay. Un effet, pas une trace.
			if (mCfg.debugOverlay && !mCfg.Has(NK_SubsystemFlags_Overlay)) {
				mCfg.subsystems = mCfg.subsystems | NK_SubsystemFlags_Overlay;
				logger.Info("[NkRendererImpl] cfg.debugOverlay=true : NK_SS_OVERLAY ajoute "
							"aux sous-systemes (l overlay sera alloue).\n");
			}

			// ── CORRECTIF course CPU/GPU (2026-07-28) : la PROFONDEUR DES RINGS DOIT
			//    ÊTRE CELLE DU DEVICE, pas une valeur de config indépendante. ────────
			// Tous les rings du renderer (UBO camera/lights/objets/bones/instances,
			// descriptor sets, batch d'arêtes n-gon, UBO d'ombres) choisissent leur slot
			// par `mDevice->GetFrameIndex() % framesInFlight`. Or GetFrameIndex() est
			// CYCLIQUE MODULO LA PROFONDEUR DU DEVICE (MAX_FRAMES = 3 sur GL/VK/DX11/DX12)
			// et c'est la fence de CE slot-là que BeginFrame attend.
			// Avec framesInFlight = 2 et un device à 3, la suite de slots devient
			// 0,1,0 | 0,1,0 | ... : le slot 0 revient sur DEUX FRAMES CONSÉCUTIVES.
			// Une frame sur trois, le CPU réécrit donc (memcpy en mémoire mappée) le
			// buffer que le GPU est encore en train de lire pour la frame précédente
			// -> vertices/UBO déchirés -> CLIGNOTEMENT rapide (mesuré : 13 collisions
			// sur 40 frames, exactement 1/3). Prendre la profondeur du device rend
			// `GetFrameIndex() % framesInFlight` BIJECTIF : deux frames consécutives ne
			// partagent plus jamais un slot, et chaque slot est couvert par sa fence.
			{
				const uint32 devFIF = mDevice->GetMaxFramesInFlight();
				if (devFIF > 0 && mCfg.framesInFlight != devFIF) {
					logger.Info("[NkRendererImpl] framesInFlight config={0} -> {1} (profondeur REELLE du "
								"device : les rings doivent la suivre, sinon deux frames consecutives "
								"partagent un slot)\n",
								mCfg.framesInFlight, devFIF);
					mCfg.framesInFlight = devFIF;
				}
			}

			// Cap FPS par défaut = 0 (DESACTIVE). Le rythme + la protection thermique
			// sont assurés par le VSYNC (GL wglSwapIntervalEXT / VK FIFO) : la présentation
			// se cale sur le vblank de l'écran -> pas de tearing, pas de GPU 100%.
			//
			// IMPORTANT : le cap-sleep ci-dessous NE DOIT PAS tourner en même temps que le
			// vsync -> ils se battent (le sleep déborde APRES un SwapBuffers déjà bloqué au
			// vblank) et capper SOUS la fréquence écran (ex. 60 sur 144 Hz) produit un
			// JUDDER (clignotement du mouvement). Le cap reste OPT-IN via NK_FPS_CAP ou
			// SetFrameRateCap()/F1 (utile sans vsync ou pour brider volontairement).
			{
				const char *fc = getenv("NK_FPS_CAP");
				mFrameCapFps = fc ? (float32)atof(fc) : 0.f;
				if (mFrameCapFps < 0.f)
					mFrameCapFps = 0.f;
				logger.Info("[NkRendererImpl] FPS cap = {0} (0=vsync gere le rythme, env NK_FPS_CAP)\n", mFrameCapFps);
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				timeBeginPeriod(1); // Sleep précis (1 ms) pour un pacing FPS sans jitter.
#endif
			}

			// 0. RHI (toujours requis)
			logger.Info("[NkRendererImpl]  step 0: InitRHI\n");
			if (!InitRHI())
				return false;

			// 1. NkResources (toujours actif — default tex/samplers/layouts)
			logger.Info("[NkRendererImpl]  step 1: NkResources::Init\n");
			mResources.Reset(AllocOwned<NkResources>());
			if (!NkROk(mResources->Init(mDevice)))
				return false;

			// 2. NkShaderLibrary (toujours actif — compile et cache des shaders GLSL/HLSL/MSL)
			logger.Info("[NkRendererImpl]  step 2: NkShaderLibrary::Init\n");
			mShaders.Reset(AllocOwned<NkShaderLibrary>());
			if (!mShaders->Init(mDevice, mCfg.api, /*useNkSL=*/false)) {
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkShaderLibrary::Init failed");
				return false;
			}
			// (20/11/2026) LES REFLETS DANS L'ECRAN : postProcess.ssr (ForFilm, ForArchviz) ou
			// NK_SSR=1 les demandent, NK_SSR=0 les coupe ; Vulkan et rendu en avant seulement (les bindings 32 a 35 du
			// jeu global n'existent que sous Vulkan ; le rendu differe n'a pas la variante). La variante PBRSsr du
			// nuanceur PBR s'enregistre ICI, avant que NkRender3D et le systeme de materiaux ne demandent « PBR ».
			// Coupes : le graphe, le nuanceur et l'UBO lu sont ceux d'avant.
			{
				const char *v = env::GetEnvVar("NK_SSR");
				// (02/12/2026) LA DECISION est maintenant NkSsrDecide (NkSsrDecision.h, sans effet de bord,
				// eprouvee par banc_ssr_decision.cpp) ; les lignes d'avant, gardees en commentaire pour memoire :
				//   if (v && v[0] == '1') mCfg.postProcess.ssr = true;
				//   else if (v && v[0] == '0') mCfg.postProcess.ssr = false;
				//   const bool vulkan = mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan;
				// (01/12/2026) OpenGL, DX11 et DX12 aussi (NkSsrDorsalPossible : les jeux emules de NKRHI ont
				// maintenant les bindings 32 a 35 ; le signe du Y vient de NkRender3D::SigneYEcran). Hors Vulkan, A LA
				// DEMANDE seulement (NK_SSR=1) : la configuration seule (ForArchviz) ne les allume pas, pour que les
				// rendus existants de ces dorsaux ne changent pas sans variable (question a Rodolf : le defaut
				// partout). Avant :
				//   mSsrActive = mCfg.postProcess.ssr && vulkan && !mCfg.deferred;
				//   const bool demandeExplicite = v && v[0] == '1';
				// (02/12/2026) PAR DEFAUT SOUS DX11 AUSSI (arbitrage du coordinateur, par delegation de Rodolf,
				// 02/12 : l'accord avec Vulkan y est de 1 % du signal, critere_ssr19) : la configuration
				// (postProcess.ssr : ForFilm, palier ULTRA ou CINEMATIC) les allume comme sous Vulkan, NK_SSR=0 les
				// coupe. OpenGL (accord de 7 % : le defaut quand il passera sous 2 %, mesure) et DX12 (non mesure) : a
				// la demande seulement (NK_SSR=1). PV3DE GARDE SON RENDU AU BIT, sur tous les dorsaux : sa
				// configuration ne demande pas les reflets (postProcess.ssr faux, NkPatientRenderer.cpp), il ne passe
				// donc pas par ce chemin ; et hors Vulkan les liaisons 32 a 35 ne s'ajoutent au jeu global que si les
				// reflets sont actifs (RequestSsrBindings, dans InitRender3D) : son jeu global reste celui d'avant.
				// Avant :
				//   const bool dorsalOk = vulkan || (demandeExplicite && NkSsrDorsalPossible(mDevice->GetApi()));
				//   mSsrActive = mCfg.postProcess.ssr && dorsalOk && !mCfg.deferred;
				// La regle des dorsaux par defaut (Vulkan, DX11) est NkSsrDefaults, dans NkSsrDecision.h.
				// NOTE (mesure du 02/12) : aucune application de production ne demande les reflets par sa configuration
				// (NKCraft, NogeDemo, PV3DE : postProcess.ssr faux) ; seuls le palier ULTRA ou CINEMATIC, ForFilm et
				// ForArchviz (differe : coupe) les demandent. Dans NKCraft, sous Vulkan comme sous DX11, c'est
				// NK_SSR=1. (02/12/2026) la decision sortie dans DeciderReflets (le meme calcul sert a la
				// bascule en cours de route, BasculerReflets) ; les lignes d'ici y sont deplacees telles quelles. La
				// variable lue ici avant :
				(void)v;
				mSsrBasculable = mCfg.postProcess.ssrBasculable;
				DeciderReflets();
			}

			// 3. RenderGraph (toujours actif — orchestre les sous-systemes)
			logger.Info("[NkRendererImpl]  step 3: NkRenderGraph::ctor\n");
			mRenderGraph.Reset(AllocOwned<NkRenderGraph>(mDevice));

			// 4. Texture library (toujours actif — partage avec NkResources defaults)
			logger.Info("[NkRendererImpl]  step 4: NkTextureLibrary::Init\n");
			mTextures.Reset(AllocOwned<NkTextureLibrary>());
			if (!NkROk(mTextures->Init(mDevice, mResources.Get())))
				return false;

			// 4. Mesh system (toujours actif — primitives utilisees par toutes les passes)
			logger.Info("[NkRendererImpl]  step 5: NkMeshSystem::Init\n");
			mMeshSystem.Reset(AllocOwned<NkMeshSystem>());
			if (!mMeshSystem->Init(mDevice))
				return false;

			// 5. Material system (toujours actif — fournit les templates PBR/Unlit)
			logger.Info("[NkRendererImpl]  step 6: NkMaterialSystem::Init\n");
			mMaterials.Reset(AllocOwned<NkMaterialSystem>());
			if (!mMaterials->Init(mDevice, mTextures.Get(), mShaders.Get(), mCfg.api))
				return false;

			// 5a. Material parameter collection (Phase M.2 : UBO global partage).
			mMaterialCollection.Reset(AllocOwned<NkMaterialCollection>());
			if (!mMaterialCollection->Init(mDevice)) {
				logger.Warnf("[NkRendererImpl] NkMaterialCollection init failed (non bloquant)\n");
				mMaterialCollection.Reset();
			}

			// 5b. Material library (Phase G : .nkasset loader + hot-reload).
			// Sous-systeme bas niveau, toujours actif. ScanDirectory / Load /
			// EnableHotReload sont a la charge de l'application.
			mMaterialLibrary.Reset(AllocOwned<NkMaterialLibrary>());
			if (!mMaterialLibrary->Init(mDevice, mMaterials.Get(), mTextures.Get())) {
				logger.Warnf("[NkRendererImpl] NkMaterialLibrary init failed (non bloquant)\n");
				mMaterialLibrary.Reset();
			} else {
				mMaterials->SetLibrary(mMaterialLibrary.Get());
			}

			// ─────────────────────────────────────────────────────────────────
			// Sous-systemes opt-in (NkSubsystemFlags) — declenchent les helpers
			// partages avec EnableSubsystem.
			// ─────────────────────────────────────────────────────────────────
			// Render2D (requis indirect par TEXT/UI/OVERLAY)
			const bool needsR2D = mCfg.Has(NK_SubsystemFlags_Render_2D) || mCfg.Has(NK_SubsystemFlags_Text) ||
								  mCfg.Has(NK_SubsystemFlags_UI) || mCfg.Has(NK_SubsystemFlags_Overlay);
			if (needsR2D)
				if (!InitRender2D())
					return false;

			// Render3D (requis indirect par SHADOW/ANIMATION/SIMULATION)
			const bool needsR3D = mCfg.Has(NK_SubsystemFlags_Render_3D) || mCfg.Has(NK_SubsystemFlags_Shadow) ||
								  mCfg.Has(NK_SubsystemFlags_Animation) || mCfg.Has(NK_SubsystemFlags_Simulation);
			// Shadow + Environment doivent etre init AVANT Render3D pour que ce dernier
			// puisse binder le ShadowUBO/atlas et les cubemaps IBL dans son frame set.
			if (needsR3D) {
				PomperChargement("rendu : avant l'etape 7 (ombres)");
				logger.Info("[NkRendererImpl]  step 7: InitShadow\n");
				if (!InitShadow())
					return false;
			}
			if (needsR3D) {
				PomperChargement("rendu : avant l'etape 8 (environnement)");
				logger.Info("[NkRendererImpl]  step 8: InitEnvironment\n");
				if (!InitEnvironment())
					return false;
			}
			if (needsR3D) {
				PomperChargement("rendu : avant l'etape 9 (rendu 3D)");
				logger.Info("[NkRendererImpl]  step 9: InitRender3D\n");
				if (!InitRender3D())
					return false;
			}
			PomperChargement("rendu : apres l'etape 9");

			// Planar reflection system (auto). Init apres Render3D + Materials.
			// L'utilisateur enregistre des plans via GetPlanarReflection()->Register().
			if (needsR3D) {
				mPlanarReflection.Reset(AllocOwned<NkPlanarReflectionSystem>());
				if (!mPlanarReflection->Init(mDevice, mTextures.Get(), mMaterials.Get())) {
					logger.Warnf("[NkRendererImpl] NkPlanarReflectionSystem init failed (non bloquant)\n");
					mPlanarReflection.Reset();
				}
				// Phase M.2 : bind l'UBO collection aux global set rings de Render3D.
				if (mMaterialCollection)
					mRender3D->SetMaterialCollection(mMaterialCollection.Get());

				// Phase H.6 : Voxel AO system. L'app enregistre les occluders
				// via GetVoxelAO()->RegisterOccluder() puis Build(). Le PBR
				// shader sample auto la texture 3D au binding=27.
				mVoxelAO.Reset(AllocOwned<NkVoxelAOSystem>());
				if (!mVoxelAO->Init(mDevice)) {
					logger.Warnf("[NkRendererImpl] NkVoxelAOSystem init failed (non bloquant)\n");
					mVoxelAO.Reset();
				}
				if (mVoxelAO && mRender3D)
					mRender3D->SetVoxelAO(mVoxelAO.Get());
			}

			PomperChargement("rendu : avant l'etape 10");
			if (mCfg.Has(NK_SubsystemFlags_Text)) {
				logger.Info("[NkRendererImpl]  step10: InitTextRenderer\n");
				if (!InitTextRenderer())
					return false;
			}
			if (mCfg.Has(NK_SubsystemFlags_Post_Process)) {
				logger.Info("[NkRendererImpl]  step11: InitPostProcess\n");
				if (!InitPostProcess())
					return false;
			}
			if (mCfg.Has(NK_SubsystemFlags_Overlay)) {
				logger.Info("[NkRendererImpl]  step12: InitOverlay\n");
				if (!InitOverlay())
					return false;
			}
			if (mCfg.Has(NK_SubsystemFlags_VFX)) {
				logger.Info("[NkRendererImpl]  step13: InitVFX\n");
				if (!InitVFX())
					return false;
			}
			if (mCfg.Has(NK_SubsystemFlags_Animation)) {
				logger.Info("[NkRendererImpl]  step14: InitAnimation\n");
				if (!InitAnimation())
					return false;
			}
			if (mCfg.Has(NK_SubsystemFlags_Simulation)) {
				logger.Info("[NkRendererImpl]  step15: InitSimulation\n");
				if (!InitSimulation())
					return false;
			}

			// Build initial render graph
			logger.Info("[NkRendererImpl]  step16: BuildDefaultRenderGraph\n");
			BuildDefaultRenderGraph();

			mInitialized = true;
			logger.Info("[NkRendererImpl] Initialize done\n");
			return true;
		}

		// =====================================================================
		// Helpers d'init par sous-systeme (idempotents : si deja alloue, no-op).
		// =====================================================================
		bool NkRendererImpl::InitShadow() {
			if (mShadow)
				return true;
			NkVirtualShadowMapsConfig sc;
			// Atlas size : on prefere 4096 par defaut pour pouvoir packer
			// plusieurs lights. Si la config NkShadowConfig demande une taille
			// plus petite (resolution per-tile), on la respecte mais sur l'atlas.
			sc.atlasSize = (mCfg.shadow.resolution > 0) ? mCfg.shadow.resolution * 2 : 4096;
			sc.numCascades = mCfg.shadow.cascadeCount > 0 ? mCfg.shadow.cascadeCount : 3;
			sc.quality = mCfg.shadow.pcss ? NkVSMShadowQuality::NK_VSMShadowQuality_PCSS
										  : (mCfg.shadow.softShadows ? NkVSMShadowQuality::NK_VSMShadowQuality_PCF3_X3
																	 : NkVSMShadowQuality::NK_VSMShadowQuality_None);
			// BIAIS ET DOUCEUR : ils n'etaient PAS transmis. La configuration
			// promettait des reglages d'ombre que les shadow maps ne voyaient
			// jamais -- on pouvait les changer sans le moindre effet a l'ecran.
			sc.shadowBias = mCfg.shadow.slopeBias;
			sc.normalBias = mCfg.shadow.normalBiasTexels;
			sc.softness = mCfg.shadow.softness;
			if (mCfg.shadow.cascadeLambda > 0.f)
				sc.cascadeLambda = mCfg.shadow.cascadeLambda;
			if (mCfg.shadow.maxDistance > 0.f)
				sc.cascadeFar = mCfg.shadow.maxDistance;
			mShadow.Reset(AllocOwned<NkVirtualShadowMaps>());
			if (!mShadow->Init(mDevice, mMeshSystem.Get(), mMaterials.Get(), sc, mCfg.framesInFlight)) {
				mShadow.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkVirtualShadowMaps::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitRender2D() {
			if (mRender2D)
				return true;
			mRender2D.Reset(AllocOwned<NkRender2D>());
			if (!mRender2D->Init(mDevice, mTextures.Get(), mShaders.Get())) {
				mRender2D.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkRender2D::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitRender3D() {
			if (mRender3D)
				return true;
			mRender3D.Reset(AllocOwned<NkRender3D>());
			// (02/12/2026) hors Vulkan, les liaisons des reflets dans le jeu global SEULEMENT s'ils sont actifs
			// (decide dans Init, plus haut) ; avant Init, qui cree le jeu global ; a chaque creation (un rechargement
			// passe ici aussi) (02/12/2026) ET si les reflets sont basculables (postProcess.ssrBasculable) sur
			// un dorsal ou la configuration les allume (NkSsrDefaults) : la bascule en cours de route ne change pas le
			// jeu global. Avant :
			//   mRender3D->RequestSsrBindings(mSsrActive);
			mRender3D->RequestSsrBindings(mSsrActive || (mSsrBasculable && NkSsrDefaults(mDevice->GetApi())));
			if (!mRender3D->Init(mDevice, mMeshSystem.Get(), mMaterials.Get(), mRenderGraph.Get(), mShadow.Get(),
								 mEnvironment.Get(), mShaders.Get(), mResources.Get(), mCfg.framesInFlight)) {
				mRender3D.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkRender3D::Init failed");
				return false;
			}
			// (20/11/2026) la cible des reflets en seconde sortie de Geometry : avant toute creation de pipeline
			if (mSsrMrt)
				mRender3D->SetSsrMrt(true);
			if (mSsrBasculable && mSsrActive && !mRender3D->SsrBindingsPresent()) // ne peut arriver : garde
				logger.Error("[NkRendererImpl] reflets actifs sans les liaisons 32 a 35 du jeu global\n");
			// Initialise la taille courante du Render3D à la résolution configurée :
			// OnResize n'est appelé QUE sur un vrai changement de taille (cf. BeginFrame
			// auto-resize) ; si la fenêtre s'ouvre pile à la taille config, mW/mH
			// resteraient à 0. Or CompositeSelectionOutline dérive la taille du pixel
			// (1/w, 1/h) de mW/mH pour l'edge-detect du liseré de sélection — à 0, les
			// offsets d'échantillonnage explosent (1.0 en UV) et le liseré disparaît.
			mRender3D->OnResize(mCfg.width, mCfg.height);
			// NK_OVERLAY_IN_BLOOM=1 : ancien chemin (overlays emis dans la passe
			// Geometry, donc soumis au bloom). Sert a comparer, et de filet si un
			// backend se comportait mal avec la passe supplementaire. Lu ICI, avant la
			// construction du graphe, parce que la presence de la passe Overlay3D en
			// depend — le graphe n'est reconstruit que sur changement de config.
			{
				const char *ob = getenv("NK_OVERLAY_IN_BLOOM");
				if (ob && ob[0] && ob[0] != '0') {
					mRender3D->SetOverlayAfterPost(false);
					logger.Info("[NkRendererImpl] NK_OVERLAY_IN_BLOOM : overlays 3D emis dans Geometry "
								"(ancien chemin, halo de bloom sur les traits)\n");
				}
			}
			// Wire la connexion inverse : NkShadowSystem itere les opaques de
			// mRender3D dans sa passe shadow. Necessaire pour D.3b.
			if (mShadow)
				mShadow->SetRenderer3D(mRender3D.Get());
			mRender3D->SetIBLStrength(mCfg.ibl.iblStrength);
			// Phase N v0.5 : active la skybox HDR en background si l'app le
			// demande (recommande quand useHDR=true pour voir l'environnement
			// entier, pas juste ses reflets sur les objets).
			mRender3D->SetSkyboxEnabled(mCfg.ibl.drawSkybox);
			return true;
		}

		bool NkRendererImpl::InitEnvironment() {
			// ── B4 : le drapeau que personne ne lisait (2026-08-27) ───────────────
			// NkIBLConfig::enabled etait declare, documente, et n avait AUCUNE
			// lecture dans tout le depot : les ONZE autres champs de NkIBLConfig
			// sont lus juste en dessous, lui seul ne l etait pas. Regler
			// cfg.ibl.enabled = false ne faisait rien -- l IBL se construisait quand
			// meme, avec ses convolutions et ses cubemaps.
			// Verifie avant d ecrire cette ligne : les trois dereferencements de
			// mEnv dans NkRender3D.cpp sont TOUS gardes (:388, :450, :2496), et
			// GetEnvironment() rend deja un pointeur qui peut etre nul (:614).
			// Rendre `true` et non `false` est deliberé : « IBL desactive » n est pas
			// un echec d initialisation, c est le resultat demande.
			if (!mCfg.ibl.enabled) {
				logger.Info("[NkRendererImpl] IBL desactive par cfg.ibl.enabled=false : "
							"NkEnvironmentSystem NON alloue.\n");
				return true;
			}
			if (mEnvironment)
				return true;
			mEnvironment.Reset(AllocOwned<NkEnvironmentSystem>());

			// Phase N v0 : build NkEnvironmentConfig depuis mCfg.ibl (NkIBLConfig).
			// L'app peut customiser via cfg.ibl.useHDR + hdrPath OU les couleurs
			// procedurales skyTop/horizon/ground.
			NkEnvironmentConfig ecfg;
			ecfg.irradianceSize = mCfg.ibl.irradianceMapSize > 0 ? mCfg.ibl.irradianceMapSize : 32;
			ecfg.prefilterSize = mCfg.ibl.specularMapSize > 0 ? mCfg.ibl.specularMapSize : 128;
			ecfg.prefilterMips = mCfg.ibl.prefilterMipCount > 0 ? mCfg.ibl.prefilterMipCount : 5;
			ecfg.brdfLUTSize = mCfg.ibl.brdfLUTSize > 0 ? mCfg.ibl.brdfLUTSize : 256;
			ecfg.source = mCfg.ibl.useHDR ? NkEnvSource::NK_EnvSource_HDR_File : NkEnvSource::NK_EnvSource_Procedural;
			ecfg.hdrPath = mCfg.ibl.hdrPath;
			ecfg.skyTop = mCfg.ibl.skyTop;
			ecfg.horizon = mCfg.ibl.horizon;
			ecfg.ground = mCfg.ibl.ground;

			if (!mEnvironment->Init(mDevice, ecfg)) {
				mEnvironment.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkEnvironmentSystem::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitTextRenderer() {
			if (mTextRenderer)
				return true;
			if (!mRender2D && !InitRender2D())
				return false; // dep
			mTextRenderer.Reset(AllocOwned<NkTextRenderer>());
			if (!mTextRenderer->Init(mDevice, mTextures.Get(), mRender2D.Get())) {
				mTextRenderer.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkTextRenderer::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitPostProcess() {
			if (mPostProcess)
				return true;
			mPostProcess.Reset(AllocOwned<NkPostProcessStack>());
			if (!mPostProcess->Init(mDevice, mTextures.Get(), mMeshSystem.Get(), mShaders.Get(), mResources.Get(),
									mCfg.width, mCfg.height)) {
				mPostProcess.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkPostProcessStack::Init failed");
				return false;
			}
			mPostProcess->SetConfig(mCfg.postProcess);
			// (20/11/2026) les passes de preparation des reflets dans l'ecran (sans nuanceur charge : a la
			// demande)
			if (mSsrActive)
				mReflets.Init(mDevice, mShaders.Get(), mResources.Get());
			return true;
		}

		bool NkRendererImpl::InitOverlay() {
			if (mOverlay)
				return true;
			if (!mRender2D && !InitRender2D())
				return false;
			if (!mTextRenderer && !InitTextRenderer())
				return false;
			mOverlay.Reset(AllocOwned<NkOverlayRenderer>());
			if (!mOverlay->Init(mDevice, mRender2D.Get(), mTextRenderer.Get())) {
				mOverlay.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkOverlayRenderer::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitVFX() {
			if (mVFX)
				return true;
			mVFX.Reset(AllocOwned<NkVFXSystem>());
			if (!mVFX->Init(mDevice, mTextures.Get(), mMeshSystem.Get(), mShaders.Get())) {
				mVFX.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkVFXSystem::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitAnimation() {
			if (mAnimation)
				return true;
			if (!mRender3D && !InitRender3D())
				return false;
			mAnimation.Reset(AllocOwned<NkAnimationSystem>());
			if (!mAnimation->Init(mDevice, mRender3D.Get())) {
				mAnimation.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkAnimationSystem::Init failed");
				return false;
			}
			return true;
		}

		bool NkRendererImpl::InitSimulation() {
			if (mSimulation)
				return true;
			if (!mRender3D && !InitRender3D())
				return false;
			if (!mVFX && !InitVFX())
				return false;
			mSimulation.Reset(AllocOwned<NkSimulationRenderer>());
			if (!mSimulation->Init(mDevice, mRender3D.Get(), mVFX.Get())) {
				mSimulation.Reset();
				NkRSetLastError(NkRResult::NK_RResult_Err_Unknown, "NkSimulationRenderer::Init failed");
				return false;
			}
			return true;
		}

		// =====================================================================
		// SetUIOverlayCallback — overlay UI applicatif (cf. NkRenderer.h).
		// Reconstruit le graph : la passe Overlay2D dépend de la présence du
		// callback quand ni Render2D ni OverlayRenderer ne sont actifs.
		// [AJOUT 2026-07-25]
		// =====================================================================
		void NkRendererImpl::SetUIOverlayCallback(const NkUIOverlayCallback &cb) {
			mUIOverlayCb = cb;
			if (mInitialized)
				RebuildRenderGraph();
		}

		void NkRendererImpl::SetBackgroundColor(NkVec4f rgba) {
			if (mClearColor.x == rgba.x && mClearColor.y == rgba.y && mClearColor.z == rgba.z &&
				mClearColor.w == rgba.w)
				return; // reconstruire le graphe pour rien coute cher
			mClearColor = rgba;
			RebuildRenderGraph();
		}

		// =====================================================================
		// Reconstruction du render graph (apres enable/disable runtime ou resize).
		// =====================================================================
		void NkRendererImpl::RebuildRenderGraph() {
			if (mRenderGraph)
				mRenderGraph->Reset();
			// L'historique du TAA est un transient DU GRAPH : le Reset ci-dessus le
			// detruit, et BuildDefaultRenderGraph en recree un VIERGE. Il faut donc
			// desarmer l'accumulation, sinon la premiere frame d'apres melange 90 %
			// d'une cible neuve (noire) a l'image -> l'ecran s'assombrit puis remonte
			// sur ~20 frames a chaque redimensionnement, changement d'option, ou
			// redirection de cible (capture / enregistrement). Mesure a l'origine de
			// ce constat : luminance 19,6 au lieu de 92,9 trois frames apres un
			// rebuild, exactement 92,9*(1-0,9^3).
			mTAAHasPrev = false;
			// (20/11/2026) meme regle pour les cibles des reflets dans l'ecran : neuves, donc vides
			mSsrHasPrev = false;
			mSsrHistValid = false; // l'historique et le reflet resolu aussi
			mSsrResolu = false;
			if (mRender3D)
				mRender3D->SsrCut(); // la passe Geometry du graphe neuf les rendra, avec ses cibles
			// Compteur de rebuilds : un rebuild par frame passerait inapercu tout en
			// desarmant en permanence les effets temporels (l'accumulation du TAA ne
			// demarrerait jamais). On trace donc les premiers, puis par paliers.
			static uint32 sRebuilds = 0;
			++sRebuilds;
			if (sRebuilds <= 8 || (sRebuilds % 100) == 0)
				logger.Info("[NkRendererImpl] RebuildRenderGraph #{0}\n", sRebuilds);
			BuildDefaultRenderGraph();
		}

		// =====================================================================
		// EnableSubsystem / DisableSubsystem / IsSubsystemActive
		// =====================================================================
		bool NkRendererImpl::EnableSubsystem(NkSubsystemFlags flags) {
			if (!mInitialized)
				return false;
			bool any = false;
			// L'ordre respecte les dependances : Shadow + Environment AVANT Render3D
			// (Render3D bind le ShadowUBO et les cubemaps env dans son frame set au Init).
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_2D)) {
				if (!mRender2D)
					any |= InitRender2D();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_3D)) {
				if (!mShadow)
					any |= InitShadow();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_3D)) {
				if (!mEnvironment)
					any |= InitEnvironment();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_3D)) {
				if (!mRender3D)
					any |= InitRender3D();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Shadow)) {
				if (!mShadow)
					any |= InitShadow();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Text)) {
				if (!mTextRenderer)
					any |= InitTextRenderer();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Post_Process)) {
				if (!mPostProcess)
					any |= InitPostProcess();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Overlay)) {
				if (!mOverlay)
					any |= InitOverlay();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_VFX)) {
				if (!mVFX)
					any |= InitVFX();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Animation)) {
				if (!mAnimation)
					any |= InitAnimation();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Simulation)) {
				if (!mSimulation)
					any |= InitSimulation();
			}

			// Update config flags pour refleter l'etat reel
			mCfg.Enable(flags);
			// Reconstruire le graph pour integrer les nouvelles passes
			if (any)
				RebuildRenderGraph();
			return any;
		}

		void NkRendererImpl::DisableSubsystem(NkSubsystemFlags flags) {
			if (!mInitialized)
				return;
			// L'ordre inverse pour respecter les dependances :
			//   SIMULATION/ANIMATION/OVERLAY consomment d'autres systemes en premier,
			//   puis on libere ces derniers.
			// Si on desactive RENDER2D, on libere d'abord OVERLAY/UI/TEXT qui en
			// dependent (cascade).
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_2D)) {
				flags = flags | NK_SubsystemFlags_Text | NK_SubsystemFlags_UI | NK_SubsystemFlags_Overlay;
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_3D)) {
				flags = flags | NK_SubsystemFlags_Shadow | NK_SubsystemFlags_Animation | NK_SubsystemFlags_Simulation;
			}

			if (NkHasFlag(flags, NK_SubsystemFlags_Simulation))
				mSimulation.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_Animation))
				mAnimation.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_VFX))
				mVFX.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_Overlay))
				mOverlay.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_Post_Process))
				mPostProcess.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_Text))
				mTextRenderer.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_Shadow))
				mShadow.Reset();
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_3D)) {
				mRender3D.Reset();
				mEnvironment.Reset();
			}
			if (NkHasFlag(flags, NK_SubsystemFlags_Render_2D))
				mRender2D.Reset();

			mCfg.Disable(flags);
			RebuildRenderGraph();
		}

		bool NkRendererImpl::IsSubsystemActive(NkSubsystemFlags flags) const {
			// Tous les flags demandes doivent correspondre a un sous-systeme alloue.
			const NkSubsystemFlags active = const_cast<NkRendererImpl *>(this)->GetActiveSubsystems();
			return (static_cast<uint32>(active) & static_cast<uint32>(flags)) == static_cast<uint32>(flags);
		}

		NkSubsystemFlags NkRendererImpl::GetActiveSubsystems() const {
			uint32 a = 0;
			if (mRender2D)
				a |= NK_SubsystemFlags_Render_2D;
			if (mRender3D)
				a |= NK_SubsystemFlags_Render_3D;
			if (mTextRenderer)
				a |= NK_SubsystemFlags_Text;
			if (mShadow)
				a |= NK_SubsystemFlags_Shadow;
			if (mPostProcess)
				a |= NK_SubsystemFlags_Post_Process;
			if (mOverlay)
				a |= NK_SubsystemFlags_Overlay;
			if (mVFX)
				a |= NK_SubsystemFlags_VFX;
			if (mAnimation)
				a |= NK_SubsystemFlags_Animation;
			if (mSimulation)
				a |= NK_SubsystemFlags_Simulation;
			return static_cast<NkSubsystemFlags>(a);
		}

		// ── Shutdown ──────────────────────────────────────────────────────────────
		void NkRendererImpl::Shutdown() {
			if (!mInitialized)
				return;

			for (auto *t : mOffscreenTargets) {
				t->Shutdown();
				memory::NkGetDefaultAllocator().Delete(t);
			}
			mOffscreenTargets.Clear();

			mVoxelAO.Reset();
			mPlanarReflection.Reset();
			mSimulation.Reset();
			mAnimation.Reset();
			mVFX.Reset();
			mOverlay.Reset();
			mReflets.Shutdown(); // ses cibles appartiennent au graphe
			mPostProcess.Reset();
			mTextRenderer.Reset();
			mRender3D.Reset();
			mRender2D.Reset();
			mShadow.Reset();
			if (mMaterialLibrary)
				mMaterials->SetLibrary(nullptr);
			mMaterialLibrary.Reset();
			mMaterialCollection.Reset();
			mMaterials.Reset();
			mMeshSystem.Reset();
			mTextures.Reset();
			mRenderGraph.Reset();
			mShaders.Reset();
			mResources.Reset();

			if (mCmd)
				mDevice->DestroyCommandBuffer(mCmd);

			mInitialized = false;
		}

		// ── RHI init ──────────────────────────────────────────────────────────────
		bool NkRendererImpl::InitRHI() {
			if (!mDevice->IsValid())
				return false;
			uint32 w = mDevice->GetSwapchainWidth();
			uint32 h = mDevice->GetSwapchainHeight();
			if (w > 0)
				mCfg.width = w;
			if (h > 0)
				mCfg.height = h;

			mCmd = mDevice->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
			if (!mCmd || !mCmd->IsValid()) {
				logger.Errorf("[NkRenderer] CommandBuffer fail\n");
				return false;
			}

			return true;
		}

		// ── Build default render graph ─────────────────────────────────────────────
		// ── SEUIL DU BRIGHT PASS : ANCRE SUR LE BLANC AFFICHE ────────────────────
		// Il etait applique sur le HDR BRUT, sans rapport avec le blanc a l'ecran :
		// 0,85 se lisait « juste sous le blanc » alors qu'il etait 3,1 diaphragmes
		// en dessous, et toute surface diffuse bien eclairee entrait dans le bright
		// pass. Un bloom ne doit capter que ce qui DEPASSE le blanc.
		//
		// LA CIRCULARITE, ET SA SORTIE : le blanc depend de l'exposition, or
		// l'exposition se mesure a partir d'une image qui contient le bloom. On prend
		// donc l'exposition RESOLUE la plus fraiche disponible — celle relevee par
		// l'anneau du post-traitement. Gratuit : 2 frames a 60 ips = 33 ms contre
		// ~500 ms de constante d'adaptation, soit 15x plus rapide que la grandeur
		// suivie. (Les passes de bloom sont enregistrees AVANT la passe
		// AutoExposure : a l'execution, la valeur lue est donc celle de la frame
		// precedente, ce que ce raisonnement assume explicitement.)
		//
		// POURQUOI CETTE FONCTION EXISTE, ET POURQUOI ON L'APPELLE A L'EXECUTION :
		// le calcul vivait dans BuildDefaultRenderGraph et les lambdas des 6 passes
		// le capturaient PAR VALEUR. Le graphe ne se reconstruisant presque jamais,
		// le seuil restait fige sur l'exposition d'AVANT la premiere mesure
		// d'auto-exposition — pas un retard qui se resorbe, un ancrage permanent sur
		// la seule valeur qui ne signifie rien. Mesure du 2026-08-15 (Demo4 +
		// NK_AUTOEXP=1, orbite) : seuil applique 7,24 contre 144,8 reclame,
		// rapport 0,05 STABLE sur 841 frames. Sous auto active, le bloom captait
		// donc 20x trop bas et le defaut d'origine revenait entier.
		//
		// JAMAIS 0 : un seuil nul ferait entrer toute l'image dans le bright pass ;
		// une exposition nulle enverrait le seuil a l'infini et le bloom
		// disparaitrait sans bruit.
		float NkRendererImpl::ComputeBloomThreshold() const {
			float aeExposure = mCfg.postProcess.exposure;
			float32 resolved = 1.f;
			bool stale = false;
			bool valid = false;
			if (mPostProcess) {
				// Hors auto, ResolvedExposure rend l'exposition de la config : il n'y
				// a donc pas de cas « pas encore de releve » a traiter a part.
				valid = mPostProcess->ResolvedExposure(&resolved, &stale);
				if (valid && resolved > 0.0001f)
					aeExposure = resolved;
			}
			if (aeExposure < 0.0001f)
				aeExposure = 0.0001f;
			// (09/12/2026) le halo du traceur (tracerBloomRadius > 0) : le seuil en lumiere exposee
			const float thr = mCfg.postProcess.bloomThreshold *
							  (mCfg.postProcess.tracerBloomRadius > 0.f ? 1.f : renderer::kNkAcesWhitePoint) /
							  aeExposure;

			// [MESURE cas4 — TEMPORAIRE, a retirer apres le run de Rodolf]
			// On ne trace QUE les transitions (>1 % d'ecart) : la fonction est
			// appelee a chaque frame, et ce sont les basculements de cases qui
			// interessent, pas le regime etabli.
			{
				static float sLast = -1.f;
				const bool first = (sLast < 0.f);
				if (first || thr > sLast * 1.01f || thr < sLast * 0.99f) {
					// NK_RG_SEUIL : la meme ligne, par printf. Le seuil HDR que la passe
					// brillante recoit se lit dans la MEME course que la capture, pas
					// dans une formule : `logger.Info` n'atteint pas un stdout redirige.
					if (getenv("NK_RG_SEUIL")) {
						std::printf("[seuil-bloom] cfgExpo=%.4f resolved=%.4f valid=%d stale=%d "
									"aeExposure=%.4f bloomThreshold=%.4f seuilHDR=%.4f\n",
									mCfg.postProcess.exposure, resolved, valid ? 1 : 0, stale ? 1 : 0, aeExposure,
									mCfg.postProcess.bloomThreshold, thr);
						std::fflush(stdout);
					}
					logger.Info("[MESURE cas4] autoOn={0} cfgExpo={1} resolved={2} valid={3} "
								"stale={4} aeExposure={5} seuilBrut={6} bloomThr={7}\n",
								(mPostProcess && mPostProcess->IsAutoExposureEnabled()) ? 1 : 0,
								mCfg.postProcess.exposure, resolved, valid ? 1 : 0, stale ? 1 : 0, aeExposure,
								mCfg.postProcess.bloomThreshold, thr);
					sLast = thr;
				}
			}
			return thr;
		}
	} // namespace renderer
} // namespace nkentseu