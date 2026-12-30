// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// NkRendererImpl.cpp  — NKRenderer v5.0
// =============================================================================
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

		// Construit un graphe de rendu opt-in en fonction des sous-systemes actifs.
		// Si l'utilisateur a desactive RENDER3D, on n'ajoute ni Shadow ni Geometry.
		// Si POST_PROCESS est off, on ecrit Geometry directement dans Swapchain.
		// (09/12/2026) LE HALO DU TRACEUR (NkPostConfig::tracerBloomRadius) : l'eparpillement de la
		// remontee `niveau` (0 : mip1 -> mip0 ; 4 : mip5 -> mip4) pour que les six niveaux pesent ce que pesent trois
		// gaussiennes r, 2r, 4r (0,5 0,3 0,2 ; r = rayon x hauteur, NkFinitionImage::Halo). Chaque gaussienne va aux
		// deux niveaux dont le sigma equivalent l'encadre, en log2 ; ces sigmas sont ceux de la chaine (13 prises,
		// tente 3x3) mesures sur une impulsion a 1080 de large (outils\halo_sim.py du chantier : la marge cumulee de la
		// regle suit celle du traceur a 1 % pres, de 1 a 128 px) et suivent la largeur rendue. Poids w_k ->
		// eparpillement : w_0 = 1 - s_0, w_k = s_0 ... s_(k-1) (1 - s_k), w_5 = s_0 ... s_4.
		static float NkTracerBloomScatter(int niveau, float32 radius, uint32 renderW, uint32 renderH) {
			static const float32 kSigma1080[6] = {1.12f, 3.86f, 8.39f, 15.92f, 31.26f, 71.05f};
			float32 w[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, l[6];
			const float32 scale = (float32)(renderW > 0u ? renderW : 1u) / 1080.f;
			for (int k = 0; k < 6; ++k)
				l[k] = math::NkLog2(kSigma1080[k] * scale);
			const float32 r0 = math::NkMax(0.5f, radius * (float32)renderH);
			const float32 sg[3] = {r0, 2.f * r0, 4.f * r0}, pds[3] = {0.5f, 0.3f, 0.2f};
			for (int j = 0; j < 3; ++j) {
				const float32 t = math::NkLog2(sg[j]);
				if (t <= l[0]) {
					w[0] += pds[j];
				} else if (t >= l[5]) {
					w[5] += pds[j];
				} else {
					int k = 0;
					while (k < 4 && l[k + 1] <= t)
						++k;
					const float32 f = (t - l[k]) / math::NkMax(l[k + 1] - l[k], 1e-6f);
					w[k] += pds[j] * (1.f - f);
					w[k + 1] += pds[j] * f;
				}
			}
			float32 remaining = 1.f, s = 1.f; // reste = s_0 ... s_(k-1)
			for (int k = 0; k <= niveau && k < 5; ++k) {
				s = remaining > 1e-6f ? 1.f - w[k] / remaining : 1.f;
				s = s < 0.f ? 0.f : (s > 1.f ? 1.f : s);
				remaining *= s;
			}
			return s;
		}

		// ── NK_MOTION : la passe des vecteurs de mouvement (17/09/2026) ───────
		// Elle ne s'allume pas toute seule, et c'est deliberе : tant qu'aucun
		// consommateur ne lit la cible, l'activer par defaut serait payer un dessin
		// de la geometrie opaque par image pour rien. Lecture UNE FOIS, comme les
		// autres leviers du fichier : une variable relue a chaque image ferait
		// varier la STRUCTURE du graphe en cours de vol.
		static bool NkMotionEnabledEnv() {
			static int sInit = 0;
			static bool sOn = false;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_MOTION");
				sOn = (v && v[0] && v[0] != '0');
			}
			return sOn;
		}

		// (24/12/2026, lot 6) NK_VFX_REACTIF=0 : pas de masque « réactif » des particules pour le TAA
		// (l'interrupteur et la contre-épreuve). Lu une fois, comme NK_MOTION : BuildDefaultRenderGraph et BeginFrame
		// doivent lire la même valeur, sinon BeginFrame rebâtirait le graphe à chaque image.
		static bool NkVfxReactifPermis() {
			static int sInit = 0;
			static bool sOn = true;
			if (!sInit) {
				sInit = 1;
				const char *v = env::GetEnvVar("NK_VFX_REACTIF");
				sOn = !(v && v[0] == '0');
			}
			return sOn;
		}

		// ── NK_MOTION_DEBUG : la sonde qui rend la cible RG16F LISIBLE ────────
		// La cible des vecteurs est RG16F ; le chemin de relecture eprouve du
		// moteur est RGBA8. Sans cette sonde, aucun banc ne peut LIRE ce que la
		// passe ecrit -- et un produit que personne ne peut lire ne se prouve pas.
		// Elle encode motion dans la sortie finale : r = 0,5 + x*A, g = 0,5 + y*A,
		// b = 0,5 (temoin fixe). Inerte sans la variable.
		static float32 NkMotionDebugAmp() {
			static int sInit = 0;
			static float32 sAmp = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_MOTION_DEBUG");
				if (v && v[0] && v[0] != '0')
					sAmp = (float32)atof(v);
				// « 1 » veut dire « allume », pas « amplifie une fois » : une
				// amplification de 1 rendrait un deplacement de 0,014 UV
				// indiscernable du fond (3 niveaux sur 255). 16 est le defaut, et
				// il se remplace en donnant directement le facteur.
				if (sAmp > 0.f && sAmp <= 1.f)
					sAmp = 16.f;
			}
			return sAmp;
		}

		// (28/11/2026) L'ORIGINE FLOTTANTE (NkRenderer::DecalerHistorique) : les matrices de l'image
		// d'avant passent dans le nouveau repere de rendu, VP' = VP x Translation(d). NK_NOGE_HISTORIQUE_RECALE=0 (lue
		// par Noge, qui n'appelle alors pas) : la contre-epreuve.
		void NkRendererImpl::DecalerHistorique(const math::NkVec3f &d) {
			const NkMat4f t = NkMat4f::Translation(d);
			mTAAPrevViewProj = mTAAPrevViewProj * t;
			mSsrPrevViewProj = mSsrPrevViewProj * t;
			mSsrPreviousVP = mSsrPreviousVP * t;
			if (mRender3D)
				mRender3D->DecalerHistorique(d);
		}

		uint32 NkRendererImpl::MsaaEffectif(bool hasPP) const {
			uint32 n = mCfg.msaaSamples;
			if (const char *v = env::GetEnvVar("NK_MSAA")) {
				uint32 k = 0;
				for (const char *c = v; *c >= '0' && *c <= '9'; ++c)
					k = k * 10u + (uint32)(*c - '0');
				n = k;
			}
			if (n < 2 || !mDevice)
				return 1;
			if (!hasPP) {
				// (12/11) le dire : sans post-traitement, la passe Geometry ecrit dans la chaine d'echange (pas
				// d'echantillons) ; le temoin des 4 applications avec NK_MSAA=4 sortait identique sans le dire
				logger.Info("[NkRenderer] MSAA x{0} demande : aucun post-traitement actif (pas de cible HDR), 1x\n", n);
				return 1;
			}
			// le DX11 (le nombre d'echantillons n'est pas dans ses pipelines) et le Vulkan (le dorsal cree la
			// variante d'un pipeline aux echantillons de la passe : NkVulkanDevice::VariantePipelineEchantillons) ;
			// (13/11) l'OPENGL de bureau (glTextureStorage2DMultisample ; pas d'echantillons dans ses pipelines non
			// plus ; la MEME resolution par nuanceur que DX11 et Vulkan -- glBlitFramebuffer ferait une moyenne
			// simple et sa resolution de profondeur est laissee au pilote : pas « la plus proche ») ;
			// les autres dorsaux (DX12, Metal, OpenGL ES) : pas eprouves, 1x
			const NkGraphicsApi api = mDevice->GetApi();
			if (api != NkGraphicsApi::NK_GraphicsApi_DX11 && api != NkGraphicsApi::NK_GraphicsApi_Vulkan &&
				api != NkGraphicsApi::NK_GraphicsApi_OpenGL) {
				logger.Info("[NkRenderer] MSAA x{0} demande : pas eprouve sur ce dorsal, 1x\n", n);
				return 1;
			}
			n = n >= 8 ? 8u : (n >= 4 ? 4u : 2u);
			while (n > 1 && !mDevice->GetCaps().SupportsSamples((NkSampleCount)n))
				n /= 2;
			logger.Info("[NkRenderer] MSAA x{0} actif (passe Geometry multi-echantillonnee, resolution MSAA_Resolve)\n",
						n);
			return n;
		}

		// (20/11/2026) les reglages des reflets dans l'ecran, lus une fois : 0 = l'epaisseur supposee des objets
		// (m, NK_SSR_EPAISSEUR, 0,2 comme EEVEE), 1 = la longueur maximale du rayon (m, NK_SSR_DISTANCE, 30), 2 = la
		// sonde (NK_SSR_SONDE : 1 le reflet seul, 2 la confiance ; 0 le rendu), 3 = le signe du Y de l'ecran
		// (NK_SSR_SIGNE, +1 ; -1 : la MUTATION du banc, la convention d'ecran retournee), 4 = NK_SSR_ALTERNE=<n> :
		// OUTIL DE MESURE du cout, le reflet s'allume et s'eteint toutes les n images dans la MEME course (memes
		// nuanceur, scene et charge de la machine) ; eteint, la marche n'est pas faite et les passes de preparation ne
		// dessinent rien (leur chrono le dit : ~0) ; 5 = NK_SSR_MIROIR_X=1 : l'abscisse de l'ecran retournee (la
		// MUTATION du temoin des couleurs, critere_ssr S0c) (20/11/2026) la passe a part : 6 = NK_SSR_POIDS, le
		// poids de l'image courante dans l'historique de SsrResolve (0,2 ; 1 : sans historique, la contre-epreuve de la
		// reconstruction temporelle) ; 7 = NK_SSR_PHASE_FIXE=1 : la marche part toujours du meme pixel de chaque carre
		// 2 x 2 (sa contre-epreuve : sans la rotation, l'historique ne rassemble plus les quatre)
		static float32 NkSsrReglage(uint32 i) {
			static float32 sVal[8] = {0.2f, 30.f, 0.f, 1.f, 0.f, 0.f, 0.2f, 0.f};
			static bool sLu = false;
			if (!sLu) {
				sLu = true;
				const char *const names[8] = {"NK_SSR_EPAISSEUR", "NK_SSR_DISTANCE",  "NK_SSR_SONDE",
											  "NK_SSR_SIGNE",	  "NK_SSR_ALTERNE",	  "NK_SSR_MIROIR_X",
											  "NK_SSR_POIDS",	  "NK_SSR_PHASE_FIXE"};
				// (02/12/2026) NkReadSignedReal (NkReadReal.h, au bit comme atof sur un texte bien forme ; banc
				// banc_lire_reel.cpp) au lieu de la bibliotheque C ; un texte qui n'est pas un reel laisse le defaut
				// (atof rendait 0). Avant :
				//   if (const char *v = env::GetEnvVar(noms[k])) if (v[0]) sVal[k] = (float32)atof(v);
				for (uint32 k = 0; k < 8u; ++k) {
					float32 lu = 0.f;
					if (NkReadSignedReal(env::GetEnvVar(names[k]), lu))
						sVal[k] = lu;
				}
			}
			return i < 8u ? sVal[i] : 0.f;
		}

		// (01/12/2026) le signe du Y de l'ecran que lisent les reflets (ssrParams.y). 1er jet : la convention du
		// ciel (NkRender3D::SigneYEcran, -1 sous OpenGL) fois NK_SSR_SIGNE. REFUTE PAR LA MESURE (02/12, critere_ssr19
		// R4) : sous OpenGL, le reflet seul avec -1 s'ecarte de celui de Vulkan de 6,13 (44 % du signal), avec +1 de
		// 1,03 (7 %). Les cibles de la scene sont dans le meme sens sur les quatre dorsaux (la geometrie OpenGL est
		// retournee a la compilation, flip_vert_y) ; seul le VS plein ecran du ciel ne l'est pas. Le signe est donc
		// NK_SSR_SIGNE seul, comme avant ; la ligne du 1er jet, gardee : return (r3d ? r3d->ScreenYSign() : 1.f) *
		// NkSsrReglage(3);
		static float32 NkSsrSigneY(const NkRender3D *r3d) {
			(void)r3d;
			return NkSsrReglage(3);
		}

		// le bloc des passes SsrTrace / SsrResolve / SsrStore (Include/NkSsrPasse.glsli), pour l'image COURANTE
		// (mSsrPrevViewProj vient d'etre pose par SsrPrep) ; passe2.x (historique) et .z (copie) : a l'appelant
		void NkRendererImpl::FillSsrBlock(NkScreenReflections::PassBlock &b) const {
			const NkMat4f &proj = mRender3D->GetRenderProj();
			b.ssrPrevViewProj = mSsrPrevViewProj;
			b.invViewProj = mSsrPrevViewProj.Inverse();
			b.vpBefore = mSsrPreviousVP;
			b.ssrParams =
				NkVec4f{1.f, NkSsrSigneY(mRender3D.Get()), NkSsrReglage(0), NkSsrReglage(1)}; // le signe
			// (25/11/2026) RenderW / RenderH : la taille calculee sous E1, mCfg.width / height sinon
			b.ssrParams2 = NkVec4f{0.05f, NkSsrReglage(5), proj[1][1] * 0.5f * (float32)RenderH(), 0.f};
			b.viewport[0] = (float32)RenderW();
			b.viewport[1] = (float32)RenderH();
			b.half[0] = (float32)NkScreenReflections::HalfSize(RenderW());
			b.half[1] = (float32)NkScreenReflections::HalfSize(RenderH());
			// le centre de la camera : le point que la viewProj envoie a l'infini (clip w = 0, x = y = 0), jitter
			// compris
			const NkVec4f c = b.invViewProj * NkVec4f{0.f, 0.f, 1.f, 0.f};
			const float32 cw = (c.w > 1e-20f || c.w < -1e-20f) ? c.w : 1.f;
			b.camPos = NkVec4f{c.x / cw, c.y / cw, c.z / cw, 1.f};
			static const float32 kPhase[4][2] = {{0.f, 0.f}, {1.f, 1.f}, {1.f, 0.f}, {0.f, 1.f}};
			// (15 h 20) en mode film, la phase suit la SOUS-IMAGE (NkFilm().k, que l'application remet a 0 a chaque
			// image de sortie) et non le compte d'images depuis le lancement : deux courses de la meme liste rendent la
			// meme image (p_on contre p_on5 : 4,7 % de pixels differents avec la phase libre)
			const NkRenderFilm &filmSsr = NkFilm();
			const uint32 ssrCount = filmSsr.active ? (uint32)(filmSsr.k > 0 ? filmSsr.k : 0) : mSsrPhase;
			const uint32 ph = NkSsrReglage(7) > 0.5f ? 0u : (ssrCount % 4u);
			b.passe = NkVec4f{kPhase[ph][0], kPhase[ph][1], proj[2][2], proj[3][2]};
			b.passe2 = NkVec4f{0.f, NkSsrReglage(6), 0.f, 0.f};
		}

		// NK_SSR_ALTERNE : la phase courante (true = reflet eteint), avancee une fois par passe Geometry
		static bool sSsrEteintParAlternance = false;

		static void NkSsrAvancerAlternance() {
			static uint32 sImage = 0;
			const float32 n = NkSsrReglage(4);
			if (n < 1.f) {
				sSsrEteintParAlternance = false;
				return;
			}
			const bool eteint = ((sImage++ / (uint32)n) % 2u) == 1u;
			if (eteint != sSsrEteintParAlternance)
				logger.Info("[SSR-ALTERNE] image {0} : reflet {1}\n", sImage, eteint ? "ETEINT" : "ALLUME");
			sSsrEteintParAlternance = eteint;
		}

		void NkRendererImpl::BuildDefaultRenderGraph() {
			auto &g = *mRenderGraph;
			const bool has3D = (mRender3D.Get() != nullptr);
			const bool has2D = (mRender2D.Get() != nullptr);
			const bool hasShadow = (mShadow.Get() != nullptr) && mCfg.shadow.enabled;
			// D.4b : on n'active le HDR transient que si NkPostProcessStack a au
			// moins un effet wire (tonemap pour l'instant). HasAnyEffect lit la
			// config courante et evite d'allouer un HDR target inutile.
			// const bool hasPP       = false;
			const bool hasPP = (mPostProcess.Get() != nullptr) && mPostProcess->HasAnyEffect();
			const bool hasVFX = (mVFX.Get() != nullptr);
			const bool hasOverlay = (mOverlay.Get() != nullptr);

			// ── (25/11/2026) E1, L'AGRANDISSEMENT TEMPOREL (plan du rendu § 14.5) ─────────────
			// NK_AGRANDIR=<e> (NkTAAVersion.h) : la scene (profondeur, G-buffer, HDR, reflets, vecteurs, SSAO, halo,
			// tonemap) est rendue a e fois la taille affichee ; la passe du TAA devient E1 (nuanceur PP_TAAU) et ecrit
			// la taille affichee. Il faut le TAA v2, la 3D, le post-traitement et pas le mode film (qui a sa propre
			// moyenne). Sans la variable : rw x rh == mCfg.width x height, chaque cible et chaque passe sont celles
			// d'avant.
			{
				const float32 e = NkUpscaleScale();
				bool active =
					e > 0.f && has3D && hasPP && !mFilmInGraph && mPostProcess && mPostProcess->IsTAAEnabled();
				if (active && !mPostProcess->EnsureTAAUShader()) {
					logger.Info("[E1] REPLI : le nuanceur PP_TAAU manque, le TAA natif reste ({0}x{1})\n", mCfg.width,
								mCfg.height);
					active = false;
				}
				mUpscaleActive = active;
				mRenderW = active ? NkUpscaleSize(mCfg.width, e) : mCfg.width;
				mRenderH = active ? NkUpscaleSize(mCfg.height, e) : mCfg.height;
				const uint32 phases = active ? NkAgrandirPhases(e) : 8u;
				if (mRender3D)
					mRender3D->SetRenderSize(active ? mRenderW : 0u, active ? mRenderH : 0u, phases);
				if (e > 0.f)
					logger.Info("[E1] {0} : rendu {1}x{2}, affiche {3}x{4}, gigue {5} phases\n",
								active ? "ACTIF" : "INACTIF (TAA, 3D, post-traitement ou film)", mRenderW, mRenderH,
								mCfg.width, mCfg.height, phases);
			}
			// dans la suite, RenderW() / RenderH() = la taille de la SCENE ; mCfg.width / height = l'affichee

			// Swapchain (toujours imported — c'est l'output final de la frame).
			// Si une cible finale externe est fournie (viewport editeur sur device
			// partage), on redirige la sortie du graph vers elle (RT echantillonnable)
			// au lieu de la swapchain — pipeline COMPLET (ombres/eclairage/IBL/tonemap).
			NkGraphResId colorId;
			if (mFinalColorOverride.IsValid()) {
				NkTextureDesc fd = NkTextureDesc::RenderTarget(mCfg.width, mCfg.height, mDevice->GetSwapchainFormat());
				colorId = g.ImportTexture("Swapchain", mFinalColorOverride,
										  NkResourceState::NK_ResourceState_Shader_Read, fd);
			} else {
				colorId = g.ImportTexture("Swapchain", NkTextureHandle{}, NkResourceState::NK_ResourceState_Present);
			}

			// Cible 3D : si POST_PROCESS active → HDR transient ; sinon ecrit directement dans Swapchain.
			NkGraphResId mainColor = colorId;
			NkGraphResId mainDepth = NK_INVALID_RES_ID;
			if (has3D) {
				mainDepth = g.CreateTransient("MainDepth", NkTextureDesc::DepthStencil(RenderW(), RenderH()));
				if (hasPP) {
					mainColor =
						g.CreateTransient("HDR", NkTextureDesc::RenderTarget(RenderW(), RenderH(),
																			 NkGPUFormat::NK_GPUFormat_RGBA16_Float));
				}
			}

			// ── Shadow pass ──────────────────────────────────────────────────
			// D.3b : NkShadowSystem possede son propre atlas + son propre FBO et
			// gere son BeginRenderPass / EndRenderPass en interne. Cette passe
			// est juste un point d'ordonnancement — le RenderGraph ne touche pas
			// au RenderPass automatique (pas de SetColor/SetDepth declares).
			// (19/12/2026) A2 (PLAN outils-rendu-tr § 2.a), L'ATLAS D'OMBRES DANS LE GRAPHE : importe
			// (« ShadowAtlas », SHADER_READ, l'etat ou RenderAllShadows le laisse toujours : sa propre barriere apres
			// sa passe, ou rien quand tout est en cache), declare ECRIT par le rappel de « Shadows » (WritesExterne,
			// aucune barriere ajoutee) et LU par les passes qui eclairent (Geometry, DeferredLight, ForwardRest). Le
			// graphe voit l'arete et garde la passe en vie par l'ecriture : « toujours executee » ne sert plus sur ce
			// chemin. NK_GRAPHE_OMBRES_HORS=1 : le chemin d'avant, a l'identique (atlas hors du graphe, toujours
			// executee). NK_GRAPHE_OMBRES_MUTATION=1 : la contre-epreuve (atlas importe et lu, ni ecriture declaree ni
			// « toujours ») : le graphe elimine « Shadows », l'atlas n'est plus ecrit, les ombres portees
			// disparaissent.
			NkGraphResId atlasOmbres = NK_INVALID_RES_ID;
			if (hasShadow) {
				static const bool kShadowsOutside = env::GetEnvVar("NK_GRAPHE_OMBRES_HORS") != nullptr;
				static const bool kOmbresMutation = env::GetEnvVar("NK_GRAPHE_OMBRES_MUTATION") != nullptr;
				const NkTextureHandle atlas = mShadow->GetAtlasTexture();
				if (kShadowsOutside || !atlas.IsValid()) {
					g.AddPass("Shadows", NkPassType::NK_PassType_Shadow)
						.SetAlwaysExecute(true) // outputs hors-graph (FBO interne au ShadowSystem)
						.Execute([this](NkICommandBuffer *cmd) {
							// Rend toutes les ombres.
							mShadow->RenderAllShadows(cmd);
						});
				} else {
					atlasOmbres = g.ImportTexture("ShadowAtlas", atlas, NkResourceState::NK_ResourceState_Shader_Read);
					auto &sp = g.AddPass("Shadows", NkPassType::NK_PassType_Shadow);
					if (!kOmbresMutation)
						sp.WritesExterne(atlasOmbres, NkResourceState::NK_ResourceState_Shader_Read);
					sp.Execute([this](NkICommandBuffer *cmd) {
						// Rend toutes les ombres.
						mShadow->RenderAllShadows(cmd);
					});
				}
			}

			// ── Geometry pass (3D opaque) ─────────────────────────────────────
			// DEFERRED v1 (cfg.deferred + post-process actif) : G-buffer MRT →
			// lighting fullscreen → reste en forward par-dessus. Sinon : passe
			// Geometry forward classique.
			const bool useDeferred = has3D && mCfg.deferred && hasPP;
			// (20/11/2026) LES REFLETS DANS L'ECRAN : les quatre cibles (SsrCouleur, SsrNiv1-3) que la passe
			// Geometry LIT (l'image precedente, Include/NkSsr.glsli) et que SsrPrep / SsrNiv1-3 reecrivent apres elle.
			// Gardees d'une image a l'autre comme l'historique du TAA (le graphe declare la lecture AVANT l'ecriture).
			// Rendu en avant sans MSAA, avec le HDR du post-traitement ; sinon : rien (le graphe d'avant).
			NkGraphResId ssrIds[4] = {NK_INVALID_RES_ID, NK_INVALID_RES_ID, NK_INVALID_RES_ID, NK_INVALID_RES_ID};
			// (20/11/2026) la passe a part : SsrGeo (pre-passe), SsrTrace (demi), SsrRes, SsrHist
			NkGraphResId ssrPasseIds[4] = {NK_INVALID_RES_ID, NK_INVALID_RES_ID, NK_INVALID_RES_ID, NK_INVALID_RES_ID};
			if (useDeferred) {
				NkGraphResId gbufA =
					g.CreateTransient("GBufAlbedo", NkTextureDesc::RenderTarget(RenderW(), RenderH(),
																				NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
				NkGraphResId gbufN = g.CreateTransient(
					"GBufNormal",
					NkTextureDesc::RenderTarget(RenderW(), RenderH(), NkGPUFormat::NK_GPUFormat_RGBA16_Float));
				NkGraphResId gbufE = g.CreateTransient(
					"GBufEmissive",
					NkTextureDesc::RenderTarget(RenderW(), RenderH(), NkGPUFormat::NK_GPUFormat_RGBA16_Float));

				auto &geom = g.AddPass("DeferredGeom", NkPassType::NK_PassType_Geometry);
				geom.SetColor(0, gbufA, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 0.f})
					.SetColor(1, gbufN, NkLoadOp::NK_LoadOp_Clear, {0.5f, 0.5f, 1.f, 1.f})
					.SetColor(2, gbufE, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 1.f})
					.SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Clear, 1.f);
				geom.Execute([this](NkICommandBuffer *cmd) {
					// Vide la géométrie différée.
					mRender3D->FlushDeferredGeometry(cmd);
				});

				auto &lit = g.AddPass("DeferredLight", NkPassType::NK_PassType_Post_Process);
				lit.Reads(gbufA);
				lit.Reads(gbufN);
				lit.Reads(gbufE);
				lit.Reads(mainDepth);
				if (atlasOmbres != NK_INVALID_RES_ID) // (19/12/2026) A2 : l'eclairage lit l'atlas
					lit.Reads(atlasOmbres);
				// LA COULEUR DE FOND DEMANDEE, pas une valeur ecrite en dur.
				// C'est cette passe qui efface la cible en rendu DIFFERE :
				// figee, elle rendait SetBackgroundColor sans effet des que le
				// differe etait actif, et interdisait tout fond transparent
				// puisque son alpha valait 1 (constate sur NKCraft, dont la
				// sortie « fond transparent » produisait un aplat opaque).
				// La valeur qui etait ecrite ici est justement le DEFAUT de
				// mClearColor : rien ne change tant qu'on ne demande pas autre
				// chose.
				lit.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Clear, mClearColor);
				lit.Execute([this, gbufA, gbufN, gbufE, mainDepth](NkICommandBuffer *cmd) {
					mRender3D->RenderDeferredLighting(
						cmd, mRenderGraph->GetResourceTexture(gbufA), mRenderGraph->GetResourceTexture(gbufN),
						mRenderGraph->GetResourceTexture(gbufE), mRenderGraph->GetResourceTexture(mainDepth));
				});

				// Reste en FORWARD par-dessus le HDR (skybox, instancies, skins,
				// grille, transparents, debug) avec la MEME depth (LOAD).
				auto &fwd = g.AddPass("ForwardRest", NkPassType::NK_PassType_Geometry);
				fwd.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Load).SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Load);
				if (atlasOmbres != NK_INVALID_RES_ID) // (19/12/2026) A2 : les transparents lisent l'atlas
					fwd.Reads(atlasOmbres);
				fwd.Execute([this](NkICommandBuffer *cmd) {
					// Dessine le reste de la passe directe.
					mRender3D->FlushForwardRest(cmd);
				});
			} else if (has3D) {
				// (12/11/2026) LE MSAA (msaaSamples, NK_MSAA=<n> pour un banc) : la passe Geometry dessine dans une
				// couleur HDR et une profondeur MULTI-ECHANTILLONNEES, puis « MSAA_Resolve » les ramene a 1x dans
				// HDR / MainDepth -- tout ce qui suit (VFX, SSAO, bloom, tonemap, FXAA, TAA) lit les cibles d'avant.
				// Seulement en forward avec post-traitement (sans HDR transient, la passe ecrit dans la chaine
				// d'echange, qui n'a pas d'echantillons) ; 1 (le defaut) : le graphe d'avant, a l'identique.
				const uint32 ms = MsaaEffectif(hasPP);
				mMsaaActive = ms;
				if (ms > 1) {
					NkTextureDesc cd =
						NkTextureDesc::RenderTarget(RenderW(), RenderH(), NkGPUFormat::NK_GPUFormat_RGBA16_Float);
					cd.samples = (NkSampleCount)ms;
					cd.debugName = "HDR_MS";
					NkTextureDesc dd = NkTextureDesc::DepthStencil(RenderW(), RenderH());
					dd.samples = (NkSampleCount)ms;
					dd.debugName = "MainDepth_MS";
					const NkGraphResId hdrMS = g.CreateTransient("HDR_MS", cd);
					const NkGraphResId depthMS = g.CreateTransient("MainDepth_MS", dd);
					auto &geom = g.AddPass("Geometry", NkPassType::NK_PassType_Geometry);
					geom.SetColor(0, hdrMS, NkLoadOp::NK_LoadOp_Clear, mClearColor)
						.SetDepth(depthMS, NkLoadOp::NK_LoadOp_Clear, 1.f);
					if (atlasOmbres != NK_INVALID_RES_ID) // (19/12/2026) A2 : la scene lit l'atlas
						geom.Reads(atlasOmbres);
					geom.Execute([this](NkICommandBuffer *cmd) {
						// Vide les dessins 3D en attente.
						mRender3D->Flush(cmd);
					});
					auto &rs = g.AddPass("MSAA_Resolve", NkPassType::NK_PassType_Post_Process);
					rs.Reads(hdrMS);
					rs.Reads(depthMS);
					rs.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Clear, mClearColor)
						.SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Clear, 1.f);
					rs.Execute([this, hdrMS, depthMS, ms](NkICommandBuffer *cmd) {
						if (mPostProcess)
							(void)mPostProcess->RunResolveMSInPass(cmd, mRenderGraph->GetResourceTexture(hdrMS),
																   mRenderGraph->GetResourceTexture(depthMS), ms,
																   mRenderGraph->GetPassRenderPass("MSAA_Resolve"));
					});
				} else {
					if (mSsrActive && hasPP && mainColor != colorId && mainDepth != NK_INVALID_RES_ID) {
						static const char *const kSsrNames[4] = {"SsrCouleur", "SsrNiv1", "SsrNiv2", "SsrNiv3"};
						for (uint32 n = 0; n < 4u; ++n) {
							auto sd = NkTextureDesc::RenderTarget(NkScreenReflections::LevelSize(RenderW(), n),
																  NkScreenReflections::LevelSize(RenderH(), n),
																  NkGPUFormat::NK_GPUFormat_RGBA16_Float);
							sd.debugName = kSsrNames[n];
							ssrIds[n] = g.CreateTransient(kSsrNames[n], sd);
						}
						if (ssrIds[0] == NK_INVALID_RES_ID || ssrIds[1] == NK_INVALID_RES_ID ||
							ssrIds[2] == NK_INVALID_RES_ID || ssrIds[3] == NK_INVALID_RES_ID)
							ssrIds[0] = NK_INVALID_RES_ID;
						// la passe a part : la pre-passe (pleine), la marche (DEMI-resolution), le resultat et
						// l'historique (pleins) ; tous RGBA16F. Une cible manque : pas de reflet du tout (le chemin
						// d'avant).
						if (mSsrPasse && ssrIds[0] != NK_INVALID_RES_ID) {
							static const char *const kPassNames[4] = {"SsrGeo", "SsrTrace", "SsrRes", "SsrHist"};
							for (uint32 n = 0; n < 4u; ++n) {
								const uint32 tw = n == 1u ? NkScreenReflections::HalfSize(RenderW()) : RenderW();
								const uint32 th = n == 1u ? NkScreenReflections::HalfSize(RenderH()) : RenderH();
								auto pdsc = NkTextureDesc::RenderTarget(tw, th, NkGPUFormat::NK_GPUFormat_RGBA16_Float);
								pdsc.debugName = kPassNames[n];
								ssrPasseIds[n] = g.CreateTransient(kPassNames[n], pdsc);
								if (ssrPasseIds[n] == NK_INVALID_RES_ID)
									ssrIds[0] = NK_INVALID_RES_ID;
							}
						}
					}
					auto &geom = g.AddPass("Geometry", NkPassType::NK_PassType_Geometry);
					geom.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Clear, mClearColor)
						.SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Clear, 1.f);
					if (atlasOmbres != NK_INVALID_RES_ID) // (19/12/2026) A2 : la scene lit l'atlas
						geom.Reads(atlasOmbres);
					// (19/12/2026) PERIME depuis A2 : l'atlas est de nouveau dans le graphe (« ShadowAtlas »,
					// lu ci-dessus) ; le texte d'avant reste vrai pour NK_GRAPHE_OMBRES_HORS=1 :
					// shadowId n'est plus dans le graph (NkShadowSystem gere son atlas
					// hors-graph). Le sequencing Shadows->Geometry est garanti par
					// l'ordre d'AddPass et le bind du shadow atlas se fait via le
					// descriptor set frame de Render3D (set au Init).
					if (ssrIds[0] == NK_INVALID_RES_ID) {
						geom.Execute([this](NkICommandBuffer *cmd) {
							// Vide les dessins 3D en attente.
							mRender3D->Flush(cmd);
						});
					} else if (mSsrPasse) {
						// LA PASSE A PART : le rendu LIT le reflet que les passes de l'image precedente ont
						// reconstruit (SsrHist) et la profondeur de cette image (SsrCouleur.a) : bindings 32 et 33 (34
						// et 35 : non lus, une cible valide). La pre-passe retient les jeux d'objets de ce Flush.
						geom.Reads(ssrIds[0]);
						geom.Reads(ssrPasseIds[3]);
						if (mSsrMrt) // (15 h 15) la cible des reflets, seconde sortie (normale, rugosite, poids :
									 // pbr.frag.nksl)
							geom.SetColor(1, ssrPasseIds[0], NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 1.f, 0.f});
						const NkGraphResId s0 = ssrIds[0], sHist = ssrPasseIds[3];
						geom.Execute([this, s0, sHist](NkICommandBuffer *cmd) {
							if (mRender3D) {
								const NkTextureHandle tCoul = mRenderGraph->GetResourceTexture(s0);
								const NkTextureHandle tHist = mRenderGraph->GetResourceTexture(sHist);
								const NkTextureHandle ssrTargets[4] = {tCoul, tHist, tCoul, tCoul};
								NkSsrAvancerAlternance();
								const NkVec4f parSsr1{(mSsrResolu && !sSsrEteintParAlternance) ? 1.f : 0.f,
													  NkSsrSigneY(mRender3D.Get()), // le signe du dorsal
													  NkSsrReglage(0), NkSsrReglage(1)};
								const NkVec4f parSsr2{0.05f, 0.f, 0.f, NkSsrReglage(2)};
								mRender3D->SetSsr(ssrTargets, mSsrPrevViewProj, parSsr1, parSsr2);
								mRender3D->SetSsrGeo(!mSsrMrt && !sSsrEteintParAlternance);
							}
							mRender3D->Flush(cmd);
						});
					} else {
						// l'image precedente : LUE ici (la lecture pose la barriere vers la lecture par
						// nuanceur)
						for (uint32 n = 0; n < 4u; ++n)
							geom.Reads(ssrIds[n]);
						const NkGraphResId s0 = ssrIds[0], s1 = ssrIds[1], s2 = ssrIds[2], s3 = ssrIds[3];
						geom.Execute([this, s0, s1, s2, s3](NkICommandBuffer *cmd) {
							if (mRender3D) {
								const NkTextureHandle ssrTargets[4] = {
									mRenderGraph->GetResourceTexture(s0), mRenderGraph->GetResourceTexture(s1),
									mRenderGraph->GetResourceTexture(s2), mRenderGraph->GetResourceTexture(s3)};
								// .y = +1 : la fenetre d'affichage Vulkan est retournee (NkViewport::flipY), le haut de
								// l'image est en y ndc = +1 et en ligne 0 de gl_FragCoord. Focale en pixels :
								// proj[1][1] x H / 2.
								const NkMat4f &projSsr = mRender3D->GetRenderProj();
								NkSsrAvancerAlternance();
								const NkVec4f parSsr1{(mSsrHasPrev && !sSsrEteintParAlternance) ? 1.f : 0.f,
													  NkSsrSigneY(mRender3D.Get()), // le signe du dorsal
													  NkSsrReglage(0), NkSsrReglage(1)};
								const NkVec4f parSsr2{0.05f, NkSsrReglage(5), projSsr[1][1] * 0.5f * (float32)RenderH(),
													  NkSsrReglage(2)};
								mRender3D->SetSsr(ssrTargets, mSsrPrevViewProj, parSsr1, parSsr2);
							}
							mRender3D->Flush(cmd);
						});
					}
				}
				if (mRender3D)
					mRender3D->SetSceneSamples(mMsaaActive);
			}

			// ── VECTEURS DE MOUVEMENT PAR PIXEL (17/09/2026) ──────────────────
			// Une passe DEDIEE, apres la geometrie et avant tout post-process,
			// qui redessine les opaques dans une cible RG16F en n'ecrivant que le
			// deplacement a l'ecran de chaque pixel. Voir NkRender3D::FlushMotion
			// Vectors pour le detail, et le canal `rendu-temporel` pour les mesures.
			//
			// POURQUOI UNE PASSE PLUTOT QU'UNE CIBLE DE PLUS SUR `Geometry` : un
			// MRT ajoute au forward toucherait TOUS les nuanceurs d'objets opaques,
			// donc mettrait en jeu les quatre applications ET le palier de version
			// du cache NkSL. La passe dediee n'a qu'un nuanceur, se mesure seule et
			// s'eteint seule. Elle coute un dessin de la geometrie en plus -- cout
			// MESURE, pas suppose.
			//
			// ⚠️ ELLE NE S'ALLUME PAS TOUTE SEULE. Tant que rien ne la consomme,
			// l'ajouter au graphe par defaut serait payer un dessin par image pour
			// une cible que personne ne lit. NK_MOTION=1 l'active.
			// Le jour ou le TAA la consommera, cette condition devient « le TAA est
			// actif », et ce commentaire devra etre corrige en meme temps.
			// (17/11/2026, temps-reel-realiste) CE JOUR EST VENU : le TAA lit la cible depuis le 17/09. Avec le TAA v2
			// (NkTAAVersion.h), la passe suit le TAA : sans elle, un objet qui bouge se reprojette par la profondeur
			// comme s'il etait immobile, et seule la borne de l'historique limite sa traine. NK_TAA_V1=1 garde la
			// condition d'avant (NK_MOTION seul), pour que la contre-epreuve soit le chemin d'avant entier.
			const bool motionForTAA = NkTAAVersion2() && mPostProcess && mPostProcess->IsTAAEnabled();
			NkGraphResId motionId = NK_INVALID_RES_ID;
			// (02/12/2026) LE MASQUE DU FEUILLAGE pour le TAA du feuillage (bit 8192 des variantes,
			// NkPostProcessStack::TAAFoliageMask ; une demande de Noge) : la cible passe en RGBA16F et la passe y
			// range le masque en .b (NkRender3D::FlushMotionVectors). Sans lui (le defaut) : RG16F et la passe d'avant,
			// au bit.
			const bool foliageMask = motionForTAA && mPostProcess->TAAFoliageMask();
			// (24/12/2026, lot 6) LE MASQUE « RÉACTIF » DES PARTICULES : sous le TAA v2, quand des particules
			// vivent, la cible passe aussi en RGBA16F (la passe du mouvement prend le chemin du masque : .rg le
			// vecteur, .b le feuillage, .a = 0) et la passe « VfxReactif » (après « VFX », plus bas) écrit en .a moins
			// la réactivité des particules plus minces que deux pixels ; pp_taa.frag.nksl y relève le poids de l'image
			// courante. Sans particule vivante, ou sous NK_VFX_REACTIF=0 (l'interrupteur et la contre-épreuve) : RG16F
			// et la passe d'avant, au bit. Le graphe n'est bâti qu'au démarrage et aux changements (taille, options) :
			// au démarrage aucune particule ne vit. La première image où des particules vivent le rebâtit donc une fois
			// (BeginFrame, « même aplomb » que l'encre du rendu dessiné) ; mReactiveMaskSet rend la décision collante
			// pour la suite. (première version, mesurée inerte le 24/12 vers 08 h 25 : le graphe bâti sans particule ne
			// la posait jamais ; deuxième, inerte vers 09 h 05 : GetActiveParticleCount reste à 0 quand l'appelant
			// avance son stockage, d'où ADesInstancesADessiner, le critère même de la passe VFX) const char *envReactif
			// = env::GetEnvVar("NK_VFX_REACTIF"); const bool reactifPermis = !(envReactif && envReactif[0] == '0');
			// const bool reactiveMask =
			// 	reactifPermis && motionForTAA && hasVFX && mVFX->GetActiveParticleCount() > 0u;
			const bool reactiveMask =
				NkVfxReactifPermis() && motionForTAA && hasVFX && (mReactiveMaskSet || mVFX->ADesInstancesADessiner());
			mReactiveMaskSet = reactiveMask;
			if (has3D && mainDepth != NK_INVALID_RES_ID && (NkMotionEnabledEnv() || motionForTAA)) {
				// auto mdesc = NkTextureDesc::RenderTarget(RenderW(), RenderH(), NkGPUFormat::NK_GPUFormat_RG16_Float);
				// // (lot 6) RGBA16F aussi sous le masque réactif ; avant : foliageMask seul
				auto mdesc =
					NkTextureDesc::RenderTarget(RenderW(), RenderH(),
												(foliageMask || reactiveMask) ? NkGPUFormat::NK_GPUFormat_RGBA16_Float
																			  : NkGPUFormat::NK_GPUFormat_RG16_Float);
				mdesc.debugName = "MotionVec";
				motionId = g.CreateTransient("MotionVec", mdesc);
				if (motionId != NK_INVALID_RES_ID) {
					auto &mv = g.AddPass("MotionVectors", NkPassType::NK_PassType_Geometry);
					// CLEAR A ZERO, et c'est le seul effacement honnete : « rien n'a
					// bouge ». Un consommateur qui lit un pixel jamais ecrit retombe
					// alors sur lui-meme, ce qui est conservateur. Effacer a autre
					// chose fabriquerait du mouvement la ou il n'y a pas de geometrie.
					mv.SetColor(0, motionId, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 0.f})
						.SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Load);
					// mv.Execute([this](NkICommandBuffer *cmd) { //
					// (lot 6) le chemin du masque (RGBA16F) aussi sous le masque réactif ; avant : foliageMask seul
					const bool maskTarget = foliageMask || reactiveMask;
					mv.Execute([this, maskTarget](NkICommandBuffer *cmd) {
						if (mRender3D)
							mRender3D->FlushMotionVectors(cmd, mRenderGraph->GetPassRenderPass("MotionVectors"),
														  maskTarget);
					});
				}
			}

			// ── (20/11/2026) LES REFLETS DANS L'ECRAN : LA PREPARATION DE L'IMAGE SUIVANTE
			// ────────────────────── Apres la geometrie (et ses vecteurs de mouvement), avant tout ce qui transforme le
			// HDR (film, halo, rendu des tons) : SsrPrep (scene HDR + profondeur -> SsrCouleur), puis les trois niveaux
			// de la pyramide. La viewProj de cette image est gardee pour la marche de l'image suivante (NkSsr.glsli
			// marche dans CETTE image).
			if (ssrIds[0] != NK_INVALID_RES_ID) {
				const NkGraphResId hdrSsr = mainColor, profSsr = mainDepth;
				// (20/11/2026) LA PRE-PASSE (passe a part seulement) : les dessins candidats redessines dans
				// SsrGeo (normale, rugosite, poids), la profondeur de Geometry LUE ; effacee a « pas de reflet » (poids
				// 0)
				if (mSsrPasse &&
					!mSsrMrt) { // (15 h 15) NK_SSR_PREPASSE=1 seulement : par defaut, la seconde sortie de Geometry
					auto &gp = g.AddPass("SsrGeo", NkPassType::NK_PassType_Geometry);
					gp.SetColor(0, ssrPasseIds[0], NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 1.f, 0.f})
						.SetDepth(profSsr, NkLoadOp::NK_LoadOp_Load);
					gp.Execute([this](NkICommandBuffer *cmd) {
						if (mRender3D && !sSsrEteintParAlternance)
							mRender3D->FlushSsrGeo(cmd, mRenderGraph->GetPassRenderPass("SsrGeo"));
					});
				}
				auto &sp = g.AddPass("SsrPrep", NkPassType::NK_PassType_Post_Process);
				sp.Reads(hdrSsr);
				sp.Reads(profSsr);
				sp.SetColor(0, ssrIds[0], NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 60000.f});
				sp.Execute([this, hdrSsr, profSsr](NkICommandBuffer *cmd) {
					if (!mRender3D || sSsrEteintParAlternance)
						return;
					const NkMat4f &projSsr = mRender3D->GetRenderProj();
					mSsrHasPrev = mReflets.RunPrepInPass(cmd, mRenderGraph->GetResourceTexture(hdrSsr),
														 mRenderGraph->GetResourceTexture(profSsr), projSsr[2][2],
														 projSsr[3][2], mRenderGraph->GetPassRenderPass("SsrPrep"));
					mSsrPreviousVP = mSsrPrevViewProj; // celle de l'image d'avant : l'historique de SsrResolve
					mSsrPrevViewProj = mRender3D->GetRenderViewProj();
				});
				static const char *const kPassesNiv[3] = {"SsrNiv1", "SsrNiv2", "SsrNiv3"};
				for (uint32 n = 1; n <= 3u; ++n) {
					const NkGraphResId src = ssrIds[n - 1];
					const uint32 sw = NkScreenReflections::LevelSize(RenderW(), n - 1);
					const uint32 sh = NkScreenReflections::LevelSize(RenderH(), n - 1);
					const char *name = kPassesNiv[n - 1];
					auto &np = g.AddPass(name, NkPassType::NK_PassType_Post_Process);
					np.Reads(src);
					np.SetColor(0, ssrIds[n], NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 60000.f});
					np.Execute([this, src, sw, sh, name](NkICommandBuffer *cmd) {
						if (!sSsrEteintParAlternance)
							(void)mReflets.RunNivInPass(cmd, mRenderGraph->GetResourceTexture(src), sw, sh,
														mRenderGraph->GetPassRenderPass(name));
					});
				}
				// (20/11/2026) LA MARCHE, LA RECONSTRUCTION, LA COPIE (passe a part ; NkScreenReflections.h) :
				// apres la pyramide de CETTE image ; le resultat (SsrRes, puis SsrHist) est lu par le rendu de l'image
				// suivante.
				if (mSsrPasse) {
					const NkGraphResId idCoul = ssrIds[0], idN1 = ssrIds[1], idN2 = ssrIds[2], idN3 = ssrIds[3];
					const NkGraphResId idGeo = ssrPasseIds[0], idTrace = ssrPasseIds[1], idRes = ssrPasseIds[2],
									   idHist = ssrPasseIds[3];
					auto &tp = g.AddPass("SsrTrace", NkPassType::NK_PassType_Post_Process);
					tp.Reads(idCoul);
					tp.Reads(idN1);
					tp.Reads(idN2);
					tp.Reads(idN3);
					tp.Reads(idGeo);
					tp.SetColor(0, idTrace, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 0.f});
					tp.Execute([this, idCoul, idN1, idN2, idN3, idGeo](NkICommandBuffer *cmd) {
						if (!mRender3D || sSsrEteintParAlternance || !mSsrHasPrev)
							return;
						NkScreenReflections::PassBlock b;
						FillSsrBlock(b);
						const NkTextureHandle niv[3] = {mRenderGraph->GetResourceTexture(idN1),
														mRenderGraph->GetResourceTexture(idN2),
														mRenderGraph->GetResourceTexture(idN3)};
						(void)mReflets.RunTraceInPass(cmd, b, mRenderGraph->GetResourceTexture(idCoul), niv,
													  mRenderGraph->GetResourceTexture(idGeo),
													  mRenderGraph->GetPassRenderPass("SsrTrace"));
					});
					auto &rsp = g.AddPass("SsrResolve", NkPassType::NK_PassType_Post_Process);
					rsp.Reads(idCoul);
					rsp.Reads(idTrace);
					rsp.Reads(
						idHist); // le resultat de l'image d'avant (ecrit par SsrStore, declaree apres : pas de cycle)
					rsp.Reads(idGeo);
					rsp.SetColor(0, idRes, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 0.f});
					rsp.Execute([this, idCoul, idTrace, idHist, idGeo](NkICommandBuffer *cmd) {
						mSsrResolu = false;
						if (!mRender3D || sSsrEteintParAlternance || !mSsrHasPrev) {
							mSsrHistValid = false;
							return;
						}
						NkScreenReflections::PassBlock b;
						FillSsrBlock(b);
						b.passe2.x = mSsrHistValid ? 1.f : 0.f;
						mSsrResolu = mReflets.RunResolveInPass(
							cmd, b, mRenderGraph->GetResourceTexture(idCoul), mRenderGraph->GetResourceTexture(idTrace),
							mRenderGraph->GetResourceTexture(idHist), mRenderGraph->GetResourceTexture(idGeo),
							mRenderGraph->GetPassRenderPass("SsrResolve"));
					});
					auto &stp = g.AddPass("SsrStore", NkPassType::NK_PassType_Post_Process);
					stp.Reads(idRes);
					stp.Reads(idCoul);
					stp.Reads(idGeo);
					stp.SetColor(0, idHist, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 0.f});
					stp.Execute([this, idRes, idCoul, idGeo](NkICommandBuffer *cmd) {
						if (!mSsrResolu) {
							mSsrHistValid = false;
							return;
						}
						NkScreenReflections::PassBlock b;
						FillSsrBlock(b);
						b.passe2.z = 1.f; // la copie
						const NkTextureHandle tRes = mRenderGraph->GetResourceTexture(idRes);
						mSsrHistValid = mReflets.RunResolveInPass(cmd, b, mRenderGraph->GetResourceTexture(idCoul),
																  tRes, tRes, mRenderGraph->GetResourceTexture(idGeo),
																  mRenderGraph->GetPassRenderPass("SsrStore"));
						mSsrResolu = mSsrHistValid;
						mSsrPhase++;
					});
				}
			}

			// ── RENDU DESSINE : L'ENCRE D'ECRAN (07/12/2026) ──
			// Deux passes, SEULEMENT quand un objet soumis porte un materiau Toon a
			// encre (NkRender3D::IsDrawingActive, collant ; reconstruction a l'aplomb
			// de BeginFrame comme le lisere de selection). Sans encre : ni cible, ni
			// passe, le graphe et l'image d'avant au bit.
			//   1) DessinMasque : les objets a encre, profondeur PRINCIPALE en lecture
			//      (LOAD, comme MotionVectors) -> rgb = encre, a = distance (RGBA16F).
			//   2) DessinEncre : plein ecran sur la couleur de SCENE (HDR, avant le
			//      post-traitement : l'encre prend l'exposition, le TAA et le FXAA comme
			//      le reste de l'image). Avant les transparents (VFX) : une vitre devant
			//      un arbre dessine le laisse voir avec son trait.
			if (has3D && mRender3D && mRender3D->IsDrawingActive() && mainDepth != NK_INVALID_RES_ID) {
				auto ddesc = NkTextureDesc::RenderTarget(RenderW(), RenderH(), NkGPUFormat::NK_GPUFormat_RGBA16_Float);
				ddesc.debugName = "DessinMasque";
				const NkGraphResId maskId = g.CreateTransient("DessinMasque", ddesc);
				if (maskId != NK_INVALID_RES_ID) {
					auto &dm = g.AddPass("DessinMasque", NkPassType::NK_PassType_Geometry);
					dm.SetColor(0, maskId, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 0.f})
						.SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Load);
					dm.Execute([this](NkICommandBuffer *cmd) {
						if (mRender3D)
							mRender3D->RenderDrawingMask(cmd);
					});
					auto &de = g.AddPass("DessinEncre", NkPassType::NK_PassType_Post_Process);
					de.Reads(maskId);
					de.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Load);
					const uint32 dw = RenderW(), dh = RenderH();
					de.Execute([this, maskId, dw, dh](NkICommandBuffer *cmd) {
						if (mRender3D)
							mRender3D->CompositeInkDraw(cmd, mRenderGraph->GetResourceTexture(maskId), dw, dh);
					});
				}
			}

			// ── VFX pass (transparents) ───────────────────────────────────────
			if (has3D && hasVFX) {
				g.AddPass("VFX", NkPassType::NK_PassType_Transparent)
					.Reads(mainDepth)
					.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Load)
					.Execute([this](NkICommandBuffer *cmd) {
						// 2026-09-04 : ce corps etait `(void)cmd;` sous un commentaire
						// qui affirmait « VFX flush integre par le sous-systeme VFX ».
						// Il ne l'etait pas : NkVFXSystem::Render n'avait AUCUN
						// appelant dans le depot. La passe etait declaree, activee,
						// executee -- et ne dessinait rien. Declare, pas livre.
						// La camera n'est pas utilisee par le rendu des particules :
						// le vertex shader lit uCam (CameraUBO, set=0) et en tire
						// right/up. On passe donc une donnee neutre plutot que de
						// stocker une camera que personne ne lirait.
						if (mVFX) {
							cmd->WriteTimestamp(
								2); // chrono 1 (passe VFX) : marqueurs ENREGISTRES, rejoues avec les dessins
							mVFX->Render(cmd, NkCamera3DData{});
							cmd->WriteTimestamp(3);
						}
					});
				// (24/12/2026, lot 6) LE MASQUE « RÉACTIF » (voir reactiveMask plus haut) : les mêmes
				// particules, dans l'alpha de la cible du mouvement, chargée (le vecteur et le feuillage y restent).
				if (reactiveMask && motionId != NK_INVALID_RES_ID) {
					g.AddPass("VfxReactif", NkPassType::NK_PassType_Transparent)
						.Reads(mainDepth)
						.SetColor(0, motionId, NkLoadOp::NK_LoadOp_Load)
						.Execute([this](NkICommandBuffer *cmd) {
							if (mVFX)
								(void)mVFX->RenderReactif(cmd, mRenderGraph->GetPassRenderPass("VfxReactif"));
						});
				}
			}

			// ── (19/11/2026) LE MODE FILM (NkRenderFilm.h) ───────────────────────────────────────
			// La moyenne des sous-images en lumiere LINEAIRE, avant tout ce qui lit la scene HDR (halo, exposition,
			// rendu des tons). Cibles FIXES, comme le TAA : FilmAccum (scene + moyenne d'avant -> FilmOut), FilmStore
			// (FilmOut -> la moyenne gardee) ; ce qui suit lit FilmOut. FilmAccum avance NkFilm().k jusqu'a n (puis la
			// moyenne est figee).
			mFilmVu = NkFilm().active;
			mFilmInGraph = false;
			if (mFilmVu && has3D && hasPP && mPostProcess && mainColor != colorId) {
				auto fdesc =
					NkTextureDesc::RenderTarget(mCfg.width, mCfg.height, NkGPUFormat::NK_GPUFormat_RGBA32_Float);
				fdesc.debugName = "FilmOut";
				const NkGraphResId filmOut = g.CreateTransient("FilmOut", fdesc);
				fdesc.debugName = "FilmMoyenne";
				const NkGraphResId filmMoy = g.CreateTransient("FilmMoyenne", fdesc);
				if (filmOut != NK_INVALID_RES_ID && filmMoy != NK_INVALID_RES_ID) {
					auto &fa = g.AddPass("FilmAccum", NkPassType::NK_PassType_Post_Process);
					fa.Reads(mainColor);
					fa.Reads(filmMoy); // la moyenne de la sous-image d'avant (ecrite par FilmStore)
					fa.SetColor(0, filmOut, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
					const NkGraphResId hdrFilm = mainColor;
					fa.Execute([this, hdrFilm, filmMoy](NkICommandBuffer *cmd) {
						NkRenderFilm &f = NkFilm();
						const int32 n = f.n > 0 ? f.n : 1;
						const float32 weights = f.k <= 0 ? 1.f : (f.k < n ? 1.f / (float32)(f.k + 1) : 0.f);
						if (mPostProcess &&
							mPostProcess->RunFilmInPass(cmd, mRenderGraph->GetResourceTexture(hdrFilm),
														mRenderGraph->GetResourceTexture(filmMoy), weights,
														mRenderGraph->GetPassRenderPass("FilmAccum"), false) &&
							f.k < n) {
							f.k = f.k < 0 ? 1 : f.k + 1;
							f.faites = f.k;
						}
					});
					auto &fs = g.AddPass("FilmStore", NkPassType::NK_PassType_Post_Process);
					fs.Reads(filmOut);
					fs.SetColor(0, filmMoy, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
					fs.Execute([this, filmOut](NkICommandBuffer *cmd) {
						if (mPostProcess)
							(void)mPostProcess->RunFilmInPass(cmd, mRenderGraph->GetResourceTexture(filmOut),
															  NkTextureHandle{}, 1.f,
															  mRenderGraph->GetPassRenderPass("FilmStore"), true);
					});
					mainColor = filmOut;
					mFilmInGraph = true;
				}
			}

			// ── Phase H.3 : SSAO (Screen Space Ambient Occlusion) ──────────────
			// Atténue l'ambient/IBL des zones occluses par geometrie proche
			// (objets sous le sol, dans les coins, sous une table, etc.).
			// Pass : Reads(mainDepth) -> SetColor(ssaoTex, R8_UNORM, W/2 x H/2).
			// Le tonemap multiplie HDR par le SSAO factor avant ACES.
			NkGraphResId ssaoTex = NK_INVALID_RES_ID;
			NkGraphResId ssaoBlurredTex = NK_INVALID_RES_ID;
			// const bool hasSSAO =
			// 	has3D && hasPP && mPostProcess && mCfg.postProcess.ssao && mainDepth != NK_INVALID_RES_ID; // (avant la
			// SSAO du chemin temps reel, 12/2026) (22/12/2026) L'OMBRE DE CONTACT fait tourner la meme passe, a petit
			// rayon, quand la SSAO est eteinte (NkPostConfig::contact, NkPostChoice.h) ; NK_OMBRE_CONTACT=0 : pas de
			// passe, le graphe d'avant, au bit.
			const bool contactShadow =
				NkContactShadow(env::GetEnvVar("NK_OMBRE_CONTACT"), mCfg.postProcess.ssao, mCfg.postProcess.contact);
			const bool hasSSAO = has3D && hasPP && mPostProcess && (mCfg.postProcess.ssao || contactShadow) &&
								 mainDepth != NK_INVALID_RES_ID;
			if (hasSSAO) {
				uint32 sw = RenderW() / 2 ? RenderW() / 2 : 1;
				uint32 sh = RenderH() / 2 ? RenderH() / 2 : 1;
				ssaoTex =
					g.CreateTransient("SSAO", NkTextureDesc::RenderTarget(sw, sh, NkGPUFormat::NK_GPUFormat_R8_Unorm));

				auto &sp = g.AddPass("SSAO", NkPassType::NK_PassType_Post_Process);
				sp.Reads(mainDepth);
				sp.SetColor(0, ssaoTex, NkLoadOp::NK_LoadOp_Clear, {1.f, 1.f, 1.f, 1.f});
				NkGraphResId depthId = mainDepth;
				sp.Execute([this, depthId, sw, sh](NkICommandBuffer *cmd) {
					NkTextureHandle depthTex = mRenderGraph->GetResourceTexture(depthId);
					if (mPostProcess && depthTex.IsValid() && mRender3D) {
						// La SSAO v1 reconstruit des positions MONDE : elle recoit la
						// camera de la frame. invViewProj vient de GetRenderInvViewProj
						// — la matrice REELLEMENT utilisee par le rendu (clipZ01 +
						// jitter compris), posee par UploadUBOs pendant la passe
						// Geometry, qui s'execute AVANT celle-ci dans le graphe. La
						// recalculer depuis la camera divergerait (pas de clipZ01).
						const NkCamera3D &cam = mRender3D->GetSceneContext().camera;
						NkPostProcessStack::NkSSAOFrame fr;
						fr.invViewProj = mRender3D->GetRenderInvViewProj();
						fr.camPos = cam.GetPosition();
						fr.camFwd = cam.GetForward();
						// P11 du proj SANS clipZ01 (la ligne Y n'est pas touchee par
						// le remap Z) : 1/tan(fovY/2), ou 1/orthoSize en ortho.
						fr.focalY = cam.GetProj()[1][1];
						fr.aspect = cam.GetAspect();
						fr.ortho = cam.IsOrtho();
						mPostProcess->DrawSSAOPass(cmd, depthTex, sw, sh, fr);
					}
				});

				// Phase H.5b : pass blur denoise sur le ssaoTex noisy.
				// Le tonemap sample ssaoBlurredTex au lieu de ssaoTex.
				ssaoBlurredTex = g.CreateTransient(
					"SSAO_Blurred", NkTextureDesc::RenderTarget(sw, sh, NkGPUFormat::NK_GPUFormat_R8_Unorm));
				auto &bp = g.AddPass("SSAO_Blur", NkPassType::NK_PassType_Post_Process);
				bp.Reads(ssaoTex);
				// (22/12/2026) la profondeur aussi : sous l'ombre de contact, le flou ne mele plus
				// deux surfaces (pp_ssaoblur.frag.nksl)
				bp.Reads(mainDepth);
				bp.SetColor(0, ssaoBlurredTex, NkLoadOp::NK_LoadOp_Clear, {1.f, 1.f, 1.f, 1.f});
				NkGraphResId aoId = ssaoTex;
				NkGraphResId blurDepthId = mainDepth;
				bp.Execute([this, aoId, blurDepthId, sw, sh](NkICommandBuffer *cmd) {
					NkTextureHandle aoTex = mRenderGraph->GetResourceTexture(aoId);
					if (mPostProcess && aoTex.IsValid()) {
						// mPostProcess->DrawSSAOBlurPass(cmd, aoTex, sw, sh); //
						mPostProcess->DrawSSAOBlurPass(cmd, aoTex, mRenderGraph->GetResourceTexture(blurDepthId), sw,
													   sh);
					}
				});
			}

			// ── Phase H.2 : Bloom Dual-Kawase multi-pass (Jorge Jimenez 2014) ──
			// Pyramide downsample (5 mips RGBA16F) + upsample additif + sample
			// dans le tonemap. State-of-the-art moderne (COD Advanced Warfare).
			// bloomMip[0] = W/2, bloomMip[5] = W/64. Le 1er downsample applique
			// un soft threshold (bright pass). Les upsamples blendent additif.
			constexpr int kBloomMipsRG = 6;
			NkGraphResId bloomMip[kBloomMipsRG];
			for (int i = 0; i < kBloomMipsRG; i++)
				bloomMip[i] = NK_INVALID_RES_ID;

			const bool hasBloom = has3D && hasPP && mPostProcess && mCfg.postProcess.bloom;
			if (hasBloom) {
				// Cree les transients pyramide.
				for (int i = 0; i < kBloomMipsRG; i++) {
					uint32 div = 1u << (i + 1); // mip 0 = W/2, mip 5 = W/64
					uint32 bw = RenderW() / div ? RenderW() / div : 1;
					uint32 bh = RenderH() / div ? RenderH() / div : 1;
					char name[32];
					nkentseu::NkSnprintf(name, sizeof(name), "BloomMip%d", i);
					bloomMip[i] = g.CreateTransient(
						name, NkTextureDesc::RenderTarget(bw, bh, NkGPUFormat::NK_GPUFormat_RGBA16_Float));
				}

				// 6 passes downsample : extrait highlights + downsample x2 par mip.
				// Pass 0 : src = mainColor (HDR), threshold actif.
				// Pass 1..5 : src = bloomMip[i-1], threshold = 0 (passthrough).
				// LE SEUIL N'EST PLUS CALCULE ICI. Il l'etait, et comme les lambdas
				// le capturaient PAR VALEUR il restait fige sur l'exposition d'AVANT
				// la premiere mesure d'auto-exposition (7,24 applique contre 144,8
				// reclame, facteur 20 sur 841 frames). Il se calcule desormais a
				// l'execution de chaque passe : voir ComputeBloomThreshold(), qui
				// porte l'ancrage sur le blanc affiche et la sortie de circularite.
				for (int i = 0; i < kBloomMipsRG; i++) {
					char passName[32];
					nkentseu::NkSnprintf(passName, sizeof(passName), "Bloom_Down_%d", i);
					auto &dp = g.AddPass(passName, NkPassType::NK_PassType_Post_Process);
					NkGraphResId src = (i == 0) ? mainColor : bloomMip[i - 1];
					dp.Reads(src);
					dp.SetColor(0, bloomMip[i], NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
					uint32 div = 1u << i; // mip i source resolution = W/(2^i) avant downsample
					uint32 srcW = (i == 0) ? RenderW() : (RenderW() / div ? RenderW() / div : 1);
					uint32 srcH = (i == 0) ? RenderH() : (RenderH() / div ? RenderH() / div : 1);
					// SEUIL CALCULE A L'EXECUTION. On capture le RANG de la passe, pas
					// une valeur : `threshold` est un push constant (cf.
					// DrawBloomDownPass), donc le reevaluer chaque frame ne recree
					// aucun pipeline. Seule la passe 0 filtre ; les suivantes
					// re-echantillonnent une pyramide deja filtree.
					const bool isBright = (i == 0);
					dp.Execute([this, src, srcW, srcH, isBright](NkICommandBuffer *cmd) {
						NkTextureHandle srcTex = mRenderGraph->GetResourceTexture(src);
						if (mPostProcess && srcTex.IsValid()) {
							const float thr = isBright ? ComputeBloomThreshold() : 0.0f;
							mPostProcess->DrawBloomDownPass(cmd, srcTex, srcW, srcH, thr);
						}
					});
				}

				// 5 passes upsample : tent filter 3x3 + blend additif sur la mip
				// courante (cible = mip plus grande, source = mip plus petite).
				// Ordre : Bloom_Up_4 (mip5->mip4), ..., Bloom_Up_0 (mip1->mip0).
				for (int i = kBloomMipsRG - 2; i >= 0; i--) {
					char passName[32];
					nkentseu::NkSnprintf(passName, sizeof(passName), "Bloom_Up_%d", i);
					auto &up = g.AddPass(passName, NkPassType::NK_PassType_Post_Process);
					up.Reads(bloomMip[i + 1]);
					// NK_LoadOp_Load pour preserver le downsample de la mip courante : la
					// passe de remontee le MELANGE avec le niveau grossier remonte
					// (lerp, poids kNkBloomScatter), elle ne l'additionne plus.
					up.SetColor(0, bloomMip[i], NkLoadOp::NK_LoadOp_Load);
					uint32 div = 1u << (i + 2); // mip i+1 = W/(2^(i+2))
					uint32 srcW = RenderW() / div ? RenderW() / div : 1;
					uint32 srcH = RenderH() / div ? RenderH() / div : 1;
					NkGraphResId src = bloomMip[i + 1];
					const int niveau = i; // (09/12/2026) le halo du traceur : l'eparpillement par niveau
					up.Execute([this, src, srcW, srcH, niveau](NkICommandBuffer *cmd) {
						NkTextureHandle srcTex = mRenderGraph->GetResourceTexture(src);
						if (mPostProcess && srcTex.IsValid()) {
							// L'EPARPILLEMENT s : poids du niveau grossier dans le lerp de
							// la remontee (pp_bloomup sort (col, s) sous melange classique
							// SRC_ALPHA / ONE_MINUS_SRC_ALPHA). 0,7 est la valeur par defaut d'Unity ; 1,0
							// effacerait le niveau fin, 0 rendrait le halo a sa seule
							// premiere mip. Les poids des six niveaux somment a 1 quelle
							// que soit s : l'energie ne depend pas de ce reglage.
							// NK_BLOOM_SCATTER=<s> l'override (banc : c'est le levier qui
							// separe « le melange conserve l'energie » de « s vaut 0,7 »).
							static float sScatter = -1.f;
							if (sScatter < 0.f) {
								sScatter = 0.7f;
								if (const char *v = getenv("NK_BLOOM_SCATTER"))
									if (v[0])
										sScatter = (float)atof(v);
								if (sScatter < 0.f)
									sScatter = 0.f;
								if (sScatter > 1.f)
									sScatter = 1.f;
							}
							const float32 radiusTr = mCfg.postProcess.tracerBloomRadius;
							mPostProcess->DrawBloomUpPass(
								cmd, srcTex, srcW, srcH,
								radiusTr > 0.f ? NkTracerBloomScatter(niveau, radiusTr, RenderW(), RenderH())
											   : sScatter);
						}
					});
				}
			}

			// ── OVERLAYS 3D : APRES LE BLOOM, AVANT LE TONEMAP ────────────────
			// PROBLEME RESOLU : fil de fer, cage d'edition, marqueurs et gizmos etaient
			// emis DANS la passe Geometry, donc ecrits dans le HDR (`mainColor`) AVANT
			// que le bright-pass du bloom ne l'echantillonne. Chaque trait d'editeur
			// ressortait donc entoure d'un halo, ce que Blender ne fait pas.
			//
			// POURQUOI ICI ET PAS APRES LE POST-PROCESS (ou vivent SelectionOutline et
			// Overlay2D) : essaye, et MESURE a l'appui, cela casse deux choses sur
			// OpenGL. Le tonemap RETOURNE l'image en Y (yFlipUV) — la cible finale est
			// donc en repere haut-bas alors que la scene et `mainDepth` sont en repere
			// bas-haut. Resultat constate en capture : overlays dessines a l'envers
			// (gizmo tete-beche, lignes de sol convergeant vers le bas). Et meme en
			// corrigeant le signe en Y, la PROFONDEUR de la scene resterait dans
			// l'autre repere : la cage depth-testee serait occultee au mauvais endroit.
			// Ici, meme cible et meme profondeur que la geometrie : rien de tout cela.
			//
			// LIMITE ASSUMEE : les overlays traversent encore tonemap / TAA / FXAA,
			// donc leurs couleurs sont legerement comprimees par ACES. Le HALO — la
			// gene signalee — disparait ; la teinte exacte demanderait soit un drapeau
			// « deja LDR » dans le tonemap, soit de supprimer le retournement du
			// post-process pour ne retourner qu'a la presentation.
			if (has3D && mRender3D && mRender3D->IsOverlayAfterPost() && mainDepth != NK_INVALID_RES_ID) {
				auto &ov3 = g.AddPass("Overlay3D", NkPassType::NK_PassType_UI_Overlay);
				ov3.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Load).SetDepth(mainDepth, NkLoadOp::NK_LoadOp_Load);
				ov3.Execute([this](NkICommandBuffer *cmd) {
					if (mRender3D)
						mRender3D->FlushOverlay3D(cmd);
				});
			}

			// ── Post-process ──────────────────────────────────────────────────
			if (has3D && hasPP) {
				// Phase L FXAA wirage : si FXAA actif, on split en 2 passes.
				//   Pass 1 PostProcess  -> ecrit dans transient ToneLDR
				//   Pass 2 FXAA_Final   -> lit ToneLDR, ecrit dans colorId
				// Le RG track auto les state transitions des transients
				// (contraire aux ImportTexture). Transient sera GC apres le draw.
				// TAA (Phase L) : ALTERNATIVE au FXAA, pas un cumul — enchainer les
				// deux flouterait deux fois. Le TAA a priorite quand il est actif.
				// Le jitter de projection est active au meme endroit : sans lui,
				// toutes les frames echantillonnent au meme point dans le pixel et
				// l'accumulation temporelle n'apporte STRICTEMENT rien.
				// (19/11) le mode film fait son propre anticrenelage (la moyenne) : ni TAA ni FXAA par-dessus
				const bool taaOn = mPostProcess && mPostProcess->IsTAAEnabled() && has3D && !mFilmInGraph;
				if (mRender3D)
					mRender3D->SetTAAJitterEnabled(taaOn);
				const bool fxaaOn = !taaOn && !mFilmInGraph && mPostProcess && mPostProcess->IsFXAAEnabled();
				NkGraphResId postTargetId = colorId;
				NkGraphResId toneTexId = NK_INVALID_RES_ID;
				if (fxaaOn || taaOn) {
					// a la taille de la SCENE : sous E1, c'est l'image courante que la passe du TAA agrandit
					auto tdesc =
						NkTextureDesc::RenderTarget(RenderW(), RenderH(), NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
					tdesc.debugName = "ToneLDR_Transient";
					toneTexId = g.CreateTransient("ToneLDR", tdesc);
					if (toneTexId != NK_INVALID_RES_ID) {
						postTargetId = toneTexId;
					}
				}

				// ── Auto-exposure V1 (Phase L, 2026-07-30) ────────────────────
				// Mesure la luminance moyenne de la scene HDR dans une cible 1x1
				// AVANT le tonemap, qui la consomme au binding 4. La cible est
				// hors-graph (ping-pong persistant possede par le post-process) :
				// cette passe ne declare donc AUCUN attachement et ouvre son propre
				// render pass — meme modele que la passe d'ombres. Reads(mainColor)
				// reste necessaire pour que le RG insere la barriere
				// COLOR_ATTACHMENT -> SHADER_READ sur le HDR avant l'echantillonnage.
				// ── LE JETON D'ORDRE, ET POURQUOI IL EXISTE ──────────────────────
				// Le tonemap CONSOMME ce que l'auto-exposition PRODUIT (la cible 1x1,
				// binding 4). Cette dependance est REELLE et le graphe ne la voyait
				// pas : la cible est hors-graph, donc aucune passe ne declarait
				// dependre d'AutoExposure.
				//
				// L'ordre etait pourtant correct — par la rencontre de TROIS
				// proprietes independantes, verifiees le 15/08 : (1) le tri de Kahn
				// a une file STABLE (FIFO sur l'index de declaration) ; (2) les
				// lectures d'AutoExposure sont un SOUS-ENSEMBLE de celles du
				// tonemap, donc elle est prete au plus tot ; (3) elle est declaree
				// avant lui. Qu'UNE seule de ces trois change — un Reads ajoute au
				// tonemap, une passe deplacee — et l'ordre s'inverse EN SILENCE :
				// le tonemap exposerait alors avec la mesure de la frame
				// precedente, ce qui ne se voit pas en regime etabli et saute aux
				// yeux sur une transition.
				//
				// Un jeton 1x1 rend l'invariant EXPLICITE : ce qui etait une
				// coincidence structurelle devient une arete du graphe. Cout : un
				// pixel. Il ne transporte aucune donnee — seulement l'ordre.
				NkGraphResId aeOrderTok = NK_INVALID_RES_ID;
				if (mPostProcess && mPostProcess->IsAutoExposureEnabled()) {
					aeOrderTok = g.CreateTransient(
						"AutoExposureOrder", NkTextureDesc::RenderTarget(1, 1, NkGPUFormat::NK_GPUFormat_R8_Unorm));
					auto &ae = g.AddPass("AutoExposure", NkPassType::NK_PassType_Post_Process);
					ae.Reads(mainColor);
					// Ecriture DECLAREE mais jamais faite : le jeton n'est pas un
					// attachement de cette passe (elle rend hors-graph). C'est
					// exactement ce qu'on veut — une arete de dependance, pas un
					// transfert.
					ae.WritesStorage(aeOrderTok);
					// LA MESURE PORTE SUR CE QUI SERA AFFICHE : le tonemap compose
					// scene + halo, donc la mesure doit lire les deux. En ne voyant
					// que la scene, elle s'ouvrait face a une source eblouissante
					// posee dans un decor sombre — puis amplifiait le halo qu'elle
					// n'avait pas mesure.
					const bool aeBloom = hasBloom && bloomMip[0] != NK_INVALID_RES_ID;
					if (aeBloom)
						ae.Reads(bloomMip[0]);
					ae.SetAlwaysExecute(true); // sortie hors-graph (cible 1x1 interne)
					NkGraphResId aeHdrId = mainColor;
					NkGraphResId aeBloomId = aeBloom ? bloomMip[0] : NK_INVALID_RES_ID;
					const float32 aeBloomStr = mCfg.postProcess.bloomStrength;
					ae.Execute([this, aeHdrId, aeBloomId, aeBloomStr](NkICommandBuffer *cmd) {
						NkTextureHandle hdr = mRenderGraph->GetResourceTexture(aeHdrId);
						NkTextureHandle bloom = (aeBloomId != NK_INVALID_RES_ID)
													? mRenderGraph->GetResourceTexture(aeBloomId)
													: NkTextureHandle{};
						if (mPostProcess && hdr.IsValid())
							mPostProcess->RunAutoExposure(cmd, hdr, bloom, aeBloomStr);
					});
				}

				auto &pp = g.AddPass("PostProcess", NkPassType::NK_PassType_Post_Process);
				pp.Reads(mainColor);
				// L'AUTRE BOUT DU JETON : le tonemap lit l'exposition mesuree par
				// la passe precedente. Declare uniquement quand l'auto tourne —
				// sinon le graphe attendrait une ressource que personne n'ecrit.
				if (aeOrderTok != NK_INVALID_RES_ID)
					pp.Reads(aeOrderTok);
				if (mainDepth != NK_INVALID_RES_ID)
					pp.Reads(mainDepth);
				if (hasBloom && bloomMip[0] != NK_INVALID_RES_ID)
					pp.Reads(bloomMip[0]);
				if (hasSSAO && ssaoBlurredTex != NK_INVALID_RES_ID)
					pp.Reads(ssaoBlurredTex);
				pp.SetColor(0, postTargetId, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
				NkGraphResId hdrColorId = mainColor; // capture by value
				NkGraphResId bloomColorId = hasBloom ? bloomMip[0] : NK_INVALID_RES_ID;
				NkGraphResId ssaoColorId = hasSSAO ? ssaoBlurredTex : NK_INVALID_RES_ID;
				pp.Execute([this, hdrColorId, bloomColorId, ssaoColorId](NkICommandBuffer *cmd) {
					NkTextureHandle hdr = mRenderGraph->GetResourceTexture(hdrColorId);
					NkTextureHandle bloom = (bloomColorId != NK_INVALID_RES_ID)
												? mRenderGraph->GetResourceTexture(bloomColorId)
												: NkTextureHandle{};
					NkTextureHandle ssao = (ssaoColorId != NK_INVALID_RES_ID)
											   ? mRenderGraph->GetResourceTexture(ssaoColorId)
											   : NkTextureHandle{};
					if (mPostProcess && hdr.IsValid()) {
						mPostProcess->ExecuteRHI(cmd, hdr, bloom, ssao);
					}
				});

				// ── TAA : historique ping-pong DANS le graph, puis blit ecran ─────
				// ⚠️ POURQUOI LES CIBLES SONT DES RESSOURCES DU GRAPH (fix 2026-07-30).
				// Version precedente : la passe TAA n'avait AUCUN attachement (elle
				// ouvrait son propre render pass sur un historique hors-graph, sur le
				// modele de la passe d'ombres) et lisait le transient ToneLDR. Elle
				// sortait NOIR : le RenderGraph ne transitionne un transient en
				// SHADER_READ que pour une passe declarant un VRAI attachement, donc
				// ToneLDR n'etait jamais rendu lisible — `Reads(id)` seul ne suffit pas.
				// Preuve d'alors : en forcant le fragment shader a une couleur
				// constante, l'ecran devenait integralement rouge (le draw et le blit
				// marchaient, seul l'echantillonnage echouait). La passe AutoExposure
				// s'en sort de la meme position parce que PostProcess relit mainColor
				// juste apres AVEC un attachement, et declenche la transition pour elle.
				//
				// Correctif : les deux moities de l'historique deviennent des transients
				// du graph (ils PERSISTENT entre frames — le graph n'est reset qu'au
				// rebuild/resize) et la passe declare un vrai attachement. Le graph pose
				// alors toutes les barrieres : ToneLDR et la profondeur en SHADER_READ,
				// la cible en RENDER_TARGET, l'historique lu en SHADER_READ.
				//
				// TROIS passes a cibles FIXES, et non deux passes qui alterneraient
				// leur cible : le cache de framebuffers du graph est indexe PAR NOM DE
				// PASSE, donc une cible qui change d'une frame a l'autre est hors du
				// modele. La variante essayee (TAA_0/TAA_1 en ping-pong, une seule
				// dessinant par frame, l'autre ouvrant son render pass en LOAD) a ete
				// MESUREE DEFAILLANTE : l'historique relu etait noir (sonde
				// NK_TAA_DEBUG=2 : 97 % de pixels noirs), le clamp de voisinage
				// masquant le defaut en le ramenant au minimum local — l'image avait
				// l'air correcte a 1,2 % pres alors qu'aucune accumulation n'avait lieu.
				// Ici chaque passe a une cible fixe et s'execute a chaque frame :
				//   TAA         : ToneLDR + historique -> TAAOut
				//   TAA_Store   : TAAOut -> historique (pour la frame suivante)
				//   TAA_Present : TAAOut -> ecran
				// Cout : une copie plein ecran par frame (~0,1 ms en 1080p), en echange
				// d'un comportement qui ne depend plus de la facon dont chaque backend
				// honore un loadOp LOAD sur une passe qui ne dessine rien.
				// Contournement ECARTE : ajouter Reads(toneTexId) sur TAA_Present — la
				// barriere serait posee APRES le draw du TAA.
				if (taaOn && toneTexId != NK_INVALID_RES_ID) {
					// (17/11/2026, temps-reel-realiste) RGBA16F en TAA v2 : en 8 bits, melanger a 0,9 ne deplace plus
					// l'historique des qu'il est a moins de 5 niveaux de sa cible (0,5 / (1 - 0,9)) -- il y RESTE,
					// sombre ou clair, et c'est ce reste qui traine. NK_TAA_V1=1 : RGBA8, le chemin d'avant
					// (NkTAAVersion.h).
					const NkGPUFormat fmtTAA = NkTAAVersion2() ? NkGPUFormat::NK_GPUFormat_RGBA16_Float
															   : NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
					auto hdesc = NkTextureDesc::RenderTarget(mCfg.width, mCfg.height, fmtTAA);
					hdesc.debugName = "TAAOut";
					NkGraphResId taaOutId = g.CreateTransient("TAAOut", hdesc);
					hdesc.debugName = "TAAHistory";
					NkGraphResId histId = g.CreateTransient("TAAHist", hdesc);

					if (taaOutId != NK_INVALID_RES_ID && histId != NK_INVALID_RES_ID) {
						const NkGraphResId taaToneId = toneTexId;
						const NkGraphResId taaDepthId = mainDepth;

						auto &taa = g.AddPass("TAA", NkPassType::NK_PassType_Post_Process);
						taa.Reads(taaToneId);
						taa.Reads(histId); // resultat de la frame -1 (ecrit par TAA_Store)
						if (taaDepthId != NK_INVALID_RES_ID)
							taa.Reads(taaDepthId);
						// Les vecteurs de mouvement, quand la passe qui les produit
						// existe. Le DECLARER importe autant que le lire : c'est ce
						// `Reads` qui ordonne MotionVectors avant TAA et qui pose la
						// barriere de transition de la cible. Le lire sans le declarer
						// marcherait sur un dorsal et pas sur l'autre.
						if (motionId != NK_INVALID_RES_ID)
							taa.Reads(motionId);
						taa.SetColor(0, taaOutId, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
						taa.Execute([this, taaToneId, histId, taaDepthId](NkICommandBuffer *cmd) {
							if (!mPostProcess || !mRender3D)
								return;
							NkTextureHandle ldr = mRenderGraph->GetResourceTexture(taaToneId);
							NkTextureHandle hist = mRenderGraph->GetResourceTexture(histId);
							NkTextureHandle depth = (taaDepthId != NK_INVALID_RES_ID)
														? mRenderGraph->GetResourceTexture(taaDepthId)
														: NkTextureHandle{};
							if (!ldr.IsValid())
								return;
							// Reprojection = viewProj de la frame PRECEDENTE composee
							// avec l'inverse de la viewProj COURANTE. On utilise les
							// matrices reellement utilisees au rendu (jitter et clip-Z
							// compris), exposees par NkRender3D : les recalculer ici
							// dupliquerait ces corrections et deriverait de la
							// profondeur echantillonnee.
							// ── LA REPROJECTION SE COMPOSE SANS LE JITTER (17/09/2026) ──
							// Elle le portait, et c'est ce qui empechait le TAA de
							// converger. `pp_taa.frag.nksl` ecrivait pourtant la regle en
							// tete de fichier depuis le debut : « les deux matrices sont
							// DE-JITTREES : le jitter ne doit pas entrer dans la
							// correspondance geometrique, seulement dans
							// l'echantillonnage ». Le C++ lui envoyait les matrices
							// jittees ; les deux ne pouvaient pas avoir raison.
							//
							// POURQUOI C'EST FAUX. `TAA_Store` range l'historique a la
							// position PIXEL, pas sur la grille jittee : le relire demande
							// donc des UV NON jittes. Avec le jitter dedans, meme camera
							// parfaitement immobile, `reproj` ne vaut pas l'identite mais
							// l'ECART ENTRE LE JITTER DE L'IMAGE -1 ET CELUI DE LA
							// COURANTE. On lisait l'historique decale d'un sous-pixel,
							// dans une direction qui change a chaque image (Halton,
							// periode 8) : l'accumulation devenait un flou mobile qui ne
							// convergeait jamais.
							//
							// CE QUE LE CORRECTIF DEPLACE, mesure par NkTemporelProbe sur
							// DX11 hors ecran, meme binaire, scene et camera immobiles :
							// la somme des ecarts entre deux images consecutives passe de
							// 33273 a 4589, soit un rapport a l'image non accumulee de
							// 0,915 -> 0,1262. L'attendu, derive AVANT la course par la
							// recurrence D(n) = 0,1 E(n) + 0,9 D(n-1), valait 0,136 pour
							// la frequence dominante du cycle de Halton. Et la sonde
							// NK_TAA_DEBUG=3, qui mesure |prevUV - vUV|, tombe de 6,33 a
							// 0,00 : la reprojection redevient l'identite quand rien ne
							// bouge, ce qu'elle aurait toujours du etre.
							// Camera MOBILE (1,5 deg/image) : aucune trainee introduite,
							// 6307 pixels de silhouette contre 6307 avant et 6317 sans
							// TAA du tout.
							//
							// NK_TAA_DEJITTER=0 restitue l'ancien comportement, pour
							// pouvoir refuter ce correctif sans recompiler.
							static int sDejitter = -1;
							if (sDejitter < 0) {
								const char *v = getenv("NK_TAA_DEJITTER");
								sDejitter = (v && v[0] && v[0] == '0') ? 0 : 1;
							}
							const NkMat4f cur =
								sDejitter ? mRender3D->GetRenderViewProjNoJitter() : mRender3D->GetRenderViewProj();
							// (18/11/2026) LA REPROJECTION EN DOUBLE PRECISION. Composee en float,
							// elle ne valait PAS l'identite camera immobile dans NKCraft (camera a ~40 m de l'origine,
							// plan proche a 1 cm) : termes en z et w faux de 1e-4 (journal NK_TAA_JOURNAL), donc une
							// « vitesse » de plus de 0,1 pixel par image sur 99,5 % des pixels (sonde du TAA, bit 512).
							// L'historique etait reechantillonne a chaque image, n retombait a 1 et le flou
							// s'accumulait (nettete x0,745 apres 66 images contre x0,865 au FXAA). En double, la meme
							// matrice deux fois donne l'identite a 1e-15. NK_TAA_REPROJ_FLOAT=1 : la composition
							// d'avant (la contre-epreuve).
							static int sReprojFloat = -1;
							if (sReprojFloat < 0) {
								const char *v = getenv("NK_TAA_REPROJ_FLOAT");
								sReprojFloat = (v && v[0] == '1') ? 1 : 0;
							}
							NkMat4f reproj = NkMat4f::Identity();
							if (mTAAHasPrev && sDejitter && !sReprojFloat) {
								NkMat4d prec, cour;
								for (int c = 0; c < 4; ++c)
									for (int l = 0; l < 4; ++l) {
										prec[c][l] = (float64)mTAAPrevViewProj[c][l];
										cour[c][l] = (float64)cur[c][l];
									}
								const NkMat4d r = prec * cour.Inverse();
								for (int c = 0; c < 4; ++c)
									for (int l = 0; l < 4; ++l)
										reproj[c][l] = (float32)r[c][l];
							} else if (mTAAHasPrev)
								reproj = mTAAPrevViewProj * (sDejitter ? mRender3D->GetRenderInvViewProjNoJitter()
																	   : mRender3D->GetRenderInvViewProj());
							// La cible des vecteurs de mouvement, si la passe qui la
							// produit existe dans CE graphe. `FindByName` plutot qu'une
							// variable capturee : la passe TAA est declaree avant que
							// l'on sache si la passe Motion a pu creer sa cible.
							NkTextureHandle mvTex{};
							{
								const NkGraphResId mvId = mRenderGraph->FindByName("MotionVec");
								if (mvId != NK_INVALID_RES_ID)
									mvTex = mRenderGraph->GetResourceTexture(mvId);
							}
							// (18/11/2026) NK_TAA_JOURNAL=1 : la reprojection telle qu'envoyee, une
							// image sur 20 (camera immobile, elle doit valoir l'identite : diagonale 1, translation 0)
							{
								static int sLog = -1;
								static int sCount = 0;
								if (sLog < 0) {
									const char *v = getenv("NK_TAA_JOURNAL");
									sLog = (v && v[0] == '1') ? 1 : 0;
								}
								if (sLog && (sCount++ % 20) == 0)
									logger.Info("[TAA] reproj diag {0} {1} {2} {3} trans {4} {5} {6} | taille {7}x{8} "
												"prec {9}\n",
												reproj[0][0], reproj[1][1], reproj[2][2], reproj[3][3], reproj[3][0],
												reproj[3][1], reproj[3][2], mCfg.width, mCfg.height,
												mTAAHasPrev ? 1 : 0);
							}
							// (25/11/2026) E1 : la meme passe, le nuanceur PP_TAAU (la scene a la taille
							// calculee, la sortie et l'historique a la taille affichee) ; sans NK_AGRANDIR, l'appel
							// d'avant
							if (mUpscaleActive) {
								const NkMat4f &gig = mRender3D->GetRenderJitter();
								mPostProcess->RunTAAUInPass(cmd, ldr, hist, depth, reproj, mTAAHasPrev,
															mRenderGraph->GetPassRenderPass("TAA"), mvTex, RenderW(),
															RenderH(), gig[3][0], gig[3][1]);
							} else
								mPostProcess->RunTAAInPass(cmd, ldr, hist, depth, reproj, mTAAHasPrev,
														   mRenderGraph->GetPassRenderPass("TAA"), mvTex);
							// NK_TAA_PREVLAG=N : n'actualiser la matrice de la frame
							// precedente qu'une frame sur N. Outil de MESURE, pas une
							// option de rendu : quand la camera bouge lentement, reproj
							// est quasi l'identite et les conventions Y s'annulent
							// (ndcYSign^2 = 1), donc une erreur de signe est
							// indetectable. Espacer les deux matrices amplifie le
							// mouvement inter-frame et rend l'erreur mesurable.
							static int sPrevLag = -1;
							if (sPrevLag < 0) {
								const char *v = getenv("NK_TAA_PREVLAG");
								sPrevLag = (v && v[0]) ? atoi(v) : 1;
								if (sPrevLag < 1)
									sPrevLag = 1;
							}
							static int sLagCount = 0;
							if ((sLagCount++ % sPrevLag) == 0)
								mTAAPrevViewProj = cur;
							mTAAHasPrev = true;
						});

						// Recopie du resultat dans l'historique. Declaree AVANT
						// TAA_Present : elle lit TAAOut (donc s'ordonne apres TAA) et
						// ecrit l'historique, que seule la passe TAA lit — le tri
						// topologique reste acyclique car au moment ou TAA est traitee,
						// l'historique n'a pas encore de producteur declare.
						auto &taaStore = g.AddPass("TAA_Store", NkPassType::NK_PassType_Post_Process);
						taaStore.Reads(taaOutId);
						taaStore.SetColor(0, histId, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
						taaStore.Execute([this, taaOutId](NkICommandBuffer *cmd) {
							if (!mPostProcess)
								return;
							NkTextureHandle src = mRenderGraph->GetResourceTexture(taaOutId);
							if (src.IsValid())
								mPostProcess->ExecuteBlitToRT(cmd, src, mRenderGraph->GetPassRenderPass("TAA_Store"));
						});

						auto &taaPresent = g.AddPass("TAA_Present", NkPassType::NK_PassType_Post_Process);
						taaPresent.Reads(taaOutId);
						taaPresent.SetColor(0, colorId, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
						taaPresent.Reads(histId); // cf. sonde NK_TAA_PRESENT_HIST
						taaPresent.Execute([this, taaOutId, histId](NkICommandBuffer *cmd) {
							if (!mPostProcess)
								return;
							// Sonde : presenter l'HISTORIQUE au lieu du resultat permet de
							// trancher entre "la recopie n'ecrit pas" et "la relecture
							// echoue" — les deux se manifestent par un historique noir.
							static int sPresentHist = -1;
							if (sPresentHist < 0) {
								const char *v = getenv("NK_TAA_PRESENT_HIST");
								sPresentHist = (v && v[0] && v[0] != '0') ? 1 : 0;
							}
							NkTextureHandle res = mRenderGraph->GetResourceTexture(sPresentHist ? histId : taaOutId);
							if (!res.IsValid())
								return;
							// ── LA DESTINATION EST DECLAREE, LE SIGNE EN EST DEDUIT ─────
							// `colorId` est la vraie swapchain quand rien n'a redirige
							// la sortie, et une texture externe des que
							// `SetFinalColorTarget` l'a fait -- ce que fait TOUT viseur
							// d'editeur (NkViewport3D.cpp:762, AnimBridge).
							// Avant, ce site choisissait une FONCTION selon sa
							// destination, donc un SIGNE, sans savoir qu'il le faisait.
							// Il declare desormais sa DESTINATION ; la regle vit dans
							// `ExecuteBlit` et nulle part ailleurs.
							//
							// CE QUE CE CHOIX A DEPLACE (DX11, cible hors ecran, 17/09) :
							// image RETOURNEE -> DROITE, et le gain des vecteurs de
							// mouvement sur un mouvement VERTICAL, qui n'existait pas,
							// apparait : erreur sur l'objet 1 457 621 -> 541 534.
							// TEMOIN : FXAA, qui ecrit dans `colorId` SANS blit, rendait
							// deja l'image droite.
							using NkBlitTarget = NkPostProcessStack::NkBlitTarget;
							const NkBlitTarget blitTarget = mFinalColorOverride.IsValid()
																? NkBlitTarget::NK_BlitTarget_Target
																: NkBlitTarget::NK_BlitTarget_Screen;
							// (25/11/2026) E1 : la nettete de sortie (NK_AGRANDIR_NETTETE > 0) remplace le Blit,
							// a la presentation seulement ; sans E1, ou force 0, ou nuanceur absent : le Blit d'avant
							const float32 nettete = mUpscaleActive ? NkAgrandirNettete() : 0.f;
							if (nettete <= 0.f || sPresentHist ||
								!mPostProcess->RunNetteteInPass(
									cmd, res, blitTarget, mRenderGraph->GetPassRenderPass("TAA_Present"), nettete))
								mPostProcess->ExecuteBlit(cmd, res, blitTarget);
						});
					}
				}

				// Pass 2 : FXAA -> swapchain. Active uniquement si fxaaOn.
				// Le RG insere auto la barrier COLOR_ATTACHMENT -> SHADER_READ
				// pour le transient toneTexId entre la pass PostProcess (Writes)
				// et la pass FXAA_Final (Reads).
				if (fxaaOn && toneTexId != NK_INVALID_RES_ID) {
					auto &fxaa = g.AddPass("FXAA_Final", NkPassType::NK_PassType_Post_Process);
					fxaa.Reads(toneTexId);
					fxaa.SetColor(0, colorId, NkLoadOp::NK_LoadOp_Clear, {0, 0, 0, 1});
					NkGraphResId capturedToneId = toneTexId;
					fxaa.Execute([this, capturedToneId](NkICommandBuffer *cmd) {
						NkTextureHandle ldr = mRenderGraph->GetResourceTexture(capturedToneId);
						// SONDE NK_AGENT_TONELDR : on copie l'ENTREE de FXAA, brute, dans un
						// tampon de relecture AVANT que FXAA ne la lise. C'est la mesure que
						// le coordinateur exigeait : « lis l'entree reelle de FXAA, pas ce que
						// tu deduis de FXAA eteinte ». Trois mesures honnetes se contredisent
						// sur yFlipUV pour DX ; si l'orientation STOCKEE de ce transient varie
						// selon le contexte, ce n'est pas une constante par API.
						// ⚠️ LA RELECTURE VIT ICI, PAS DANS EndFrame : le modeleur rend dans le
						// tampon de commandes de l'editeur et n'atteint JAMAIS
						// NkRendererImpl::EndFrame -- mesure : la copie s'armait 110 fois et
						// aucun PNG ne sortait. A la trame N+1, la copie de la trame N est
						// soumise depuis longtemps : un WaitIdle ici est sur, et ce chemin-ci
						// est emprunte par TOUTES les applications qui font tourner FXAA.
						if (mDbgTonePending && mDbgToneBuf.IsValid() && !mDbgToneDone) {
							mDbgTonePending = false;
							mDbgToneDone = true;
							mDevice->WaitIdle();
							const bool isDX12 = mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_DX12;
							const uint32 srcPitch = isDX12 ? ((mDbgToneW * 4u + 255u) & ~255u) : mDbgToneW * 4u;
							NkMappedMemory mapped = mDevice->MapBuffer(mDbgToneBuf);
							const char *path = std::getenv("NK_AGENT_TONELDR");
							bool ok = false;
							if (mapped.IsValid() && path && path[0]) {
								NkImage img;
								if (img.Create(mDbgToneW, mDbgToneH, math::NkColor(0, 0, 0, 255), 4)) {
									// lignes TELLES QUE STOCKEES : aucun retournement, meme sur OpenGL
									for (uint32 row = 0; row < mDbgToneH; ++row)
										memcpy(img.Pixels() + (uint64)row * mDbgToneW * 4u,
											   (const uint8 *)mapped.ptr + (uint64)row * srcPitch, mDbgToneW * 4u);
									ok = img.Save(path);
								}
								mDevice->UnmapBuffer(mDbgToneBuf);
							}
							std::printf("[toneldr] transient ToneLDR %ux%u, lignes telles que stockees -> %s : %s\n",
										mDbgToneW, mDbgToneH, path ? path : "?", ok ? "ecrit" : "ECHEC");
							std::fflush(stdout);
						}
						// NK_AGENT_TONELDR_TRAME=<n> : n'armer qu'a partir de la trame n. Sans
						// cette porte, la sonde tirait a la PREMIERE trame de FXAA -- avant que
						// le modeleur ait pose son ciel (classe bleue mesuree : 0,2 %).
						static int sToneTrame = -1;
						if (sToneTrame < 0) {
							const char *tv = std::getenv("NK_AGENT_TONELDR_TRAME");
							sToneTrame = tv ? std::atoi(tv) : 0;
						}
						// ⚠️ On compte les EXECUTIONS DE CETTE PASSE, pas mFrameCounter : celui-ci
						// s'incremente dans EndFrame, que le modeleur n'atteint jamais -- avec lui
						// la porte ne s'ouvrait jamais (mesure : 0 PNG a la trame 60).
						static int sTonePasses = 0;
						++sTonePasses;
						if (ldr.IsValid() && !mDbgToneDone && !mDbgTonePending && sTonePasses >= sToneTrame &&
							std::getenv("NK_AGENT_TONELDR")) {
							mDbgToneW = mCfg.width;
							mDbgToneH = mCfg.height;
							if (!mDbgToneBuf.IsValid()) {
								const uint32 alignedPitch = (mDbgToneW * 4u + 255u) & ~255u; // DX12 : 256
								NkBufferDesc bd;
								bd.sizeBytes = (uint64)alignedPitch * mDbgToneH;
								bd.type = NkBufferType::NK_BufferType_Staging;
								bd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
								mDbgToneBuf = mDevice->CreateBuffer(bd);
							}
							if (mDbgToneBuf.IsValid()) {
								cmd->TextureBarrier(ldr, NkResourceState::NK_ResourceState_Shader_Read,
													NkResourceState::NK_ResourceState_Transfer_Src);
								NkBufferTextureCopyRegion region{};
								region.width = mDbgToneW;
								region.height = mDbgToneH;
								region.depth = 1;
								region.bufferRowPitch = 0;
								cmd->CopyTextureToBuffer(ldr, mDbgToneBuf, region);
								cmd->TextureBarrier(ldr, NkResourceState::NK_ResourceState_Transfer_Src,
													NkResourceState::NK_ResourceState_Shader_Read);
								mDbgTonePending = true;
								// CONTROLE POSITIF D'ARMEMENT : sans cette ligne, « pas de PNG » ne
								// distingue pas « la passe ne tourne pas » de « EndFrame n'est pas atteint ».
								std::printf("[toneldr] copie de ToneLDR %ux%u ARMEE dans FXAA_Final\n", mDbgToneW,
											mDbgToneH);
								std::fflush(stdout); // tue par timeout, un stdout redirige ne se vide jamais
							}
						}
						if (mPostProcess && ldr.IsValid()) {
							mPostProcess->ExecuteFXAA(cmd, ldr);
						}
					});
				}
			}

			// ── DEBUG : pass dediee dessin direct triangle (DESACTIVEE) ────────
			// Etait utilisee pour isoler le bug PBR Vulkan. RenderDoc a confirme
			// que le PBR fonctionne. On garde le code en place pour tests futurs.
			if (false /* has3D */) {
				auto &dbg = g.AddPass("DebugDirect", NkPassType::NK_PassType_UI_Overlay);
				dbg.SetColor(0, colorId, NkLoadOp::NK_LoadOp_Load, {0.05f, 0.05f, 0.07f, 1.f});
				dbg.Execute([this](NkICommandBuffer *cmd) {
					if (mRender3D)
						mRender3D->DebugDrawDirectSwapchain(cmd);
				});
			}

			// ── Sélection « outline silhouette » façon Blender ────────────────
			// Option DISTINCTE de l'AABB du gizmo. Deux passes, ajoutées seulement
			// quand l'option est active (NkRender3D::SetSelectionOutline -> rebuild) :
			//   1) SelectionMask : les objets sélectionnés rendus SEULS (blanc) dans une
			//      cible R8 -> silhouette pleine.
			//   2) SelectionOutline : plein écran, dilatation-différence du masque ->
			//      fin liseré orange composité (LOAD) sur l'image finale (colorId).
			// Placées APRÈS le post-process et AVANT l'overlay 2D : le liseré se dessine
			// par-dessus la scène finale (façon Blender, overlay), sous l'UI.
			if (has3D && mRender3D && mRender3D->IsSelectionOutlineEnabled()) {
				NkGraphResId selMask =
					g.CreateTransient("SelMask", NkTextureDesc::RenderTarget(mCfg.width, mCfg.height,
																			 NkGPUFormat::NK_GPUFormat_R8_Unorm));

				// Color-only (pas de depth) : silhouette pleine, ordre de rasterisation
				// indifférent -> type POST_PROCESS comme les autres passes color-only.
				auto &mp = g.AddPass("SelectionMask", NkPassType::NK_PassType_Post_Process);
				mp.SetColor(0, selMask, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 1.f});
				mp.Execute([this](NkICommandBuffer *cmd) {
					if (mRender3D)
						mRender3D->RenderSelectionMask(cmd);
				});

				auto &op = g.AddPass("SelectionOutline", NkPassType::NK_PassType_UI_Overlay);
				op.Reads(selMask);
				op.SetColor(0, colorId, NkLoadOp::NK_LoadOp_Load);
				NkGraphResId maskId = selMask;
				op.Execute([this, maskId](NkICommandBuffer *cmd) {
					if (mRender3D)
						mRender3D->CompositeSelectionOutline(cmd, mRenderGraph->GetResourceTexture(maskId));
				});
			}

			// ── 2D + UI overlay ───────────────────────────────────────────────
			// Si aucune passe 3D ne clear le swapchain (config 2D-only), on clear ici.
			// [AJOUT 2026-07-25] La passe existe aussi si un callback UI applicatif
			// est enregistré (SetUIOverlayCallback — ex. NKUI de l'éditeur Nogee) ;
			// il est invoqué en fin de passe, render pass active sur la sortie finale.
			// ── SONDE DES VECTEURS DE MOUVEMENT (NK_MOTION_DEBUG) ─────────────
			// Placee ICI, en toute fin de chaine, et c'est deliberе : elle ECRASE
			// l'image finale par l'encodage des vecteurs. Une sonde qui se
			// contenterait de se melanger a l'image ne serait pas lisible par un
			// banc, et une sonde placee plus tot serait repeinte par le
			// post-process. Inerte sans la variable.
			// ⚠️ CE QUI SORT DE LA N'EST PAS LE PRODUIT. Une image dont le fond est
			// gris moyen (128,128,128) est une CARTE DE VECTEURS, pas un rendu rate.
			if (motionId != NK_INVALID_RES_ID && NkMotionDebugAmp() > 0.f && mPostProcess.Get()) {
				auto &md = g.AddPass("MotionDebug", NkPassType::NK_PassType_Post_Process);
				md.Reads(motionId);
				md.SetColor(0, colorId, NkLoadOp::NK_LoadOp_Load);
				md.Execute([this, motionId](NkICommandBuffer *cmd) {
					if (!mPostProcess)
						return;
					NkTextureHandle mv = mRenderGraph->GetResourceTexture(motionId);
					mPostProcess->RunMotionDebugInPass(cmd, mv, NkMotionDebugAmp(),
													   mRenderGraph->GetPassRenderPass("MotionDebug"));
				});
			}

			if (has2D || hasOverlay || mUIOverlayCb.IsValid()) {
				auto &ov = g.AddPass("Overlay2D", NkPassType::NK_PassType_UI_Overlay);
				const auto loadOp = has3D ? NkLoadOp::NK_LoadOp_Load : NkLoadOp::NK_LoadOp_Clear;
				ov.SetColor(0, colorId, loadOp, {0.05f, 0.05f, 0.07f, 1.f});
				ov.Execute([this](NkICommandBuffer *cmd) {
					if (mRender2D)
						mRender2D->FlushPending(cmd);
					if (mOverlay)
						mOverlay->FlushPending(cmd);
					if (mUIOverlayCb.IsValid())
						mUIOverlayCb(cmd);
				});
			}

			// ── MirrorPresent : « voir + enregistrer » ─────────────────────────
			// Quand la cible finale est redirigee (capture/enregistrement) ET que
			// le miroir ecran est demande, une derniere passe recopie la cible
			// redirigee vers le VRAI swapchain (fullscreen blit, ~1 draw) : la
			// fenetre reste vivante pendant l'enregistrement, la capture recoit
			// exactement la meme image, et le rendu n'est jamais bloque.
			if (mFinalColorOverride.IsValid() && mMirrorToScreen && mPostProcess.Get()) {
				NkGraphResId screenId =
					g.ImportTexture("Screen", NkTextureHandle{}, NkResourceState::NK_ResourceState_Present);
				auto &mir = g.AddPass("MirrorPresent", NkPassType::NK_PassType_Post_Process);
				mir.Reads(colorId);
				mir.SetColor(0, screenId, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 1.f});
				mir.Execute([this](NkICommandBuffer *cmd) {
					// ⚠️ DESTINATION = LA VRAIE SWAPCHAIN, et c'est le seul site du
					// depot pour lequel c'est INCONDITIONNEL : cette passe n'existe
					// que pour renvoyer la cible redirigee vers l'ecran. Elle garde
					// donc le defaut, `NK_BlitCible_Ecran`, et le changement de regle du
					// 17/09 ne doit RIEN modifier pour elle. C'est le negatif de ce
					// correctif.
					if (mPostProcess)
						mPostProcess->ExecuteBlit(cmd, mFinalColorOverride);
				});
			}

			g.Compile();
		}

		// ── Frame ──────────────────────────────────────────────────────────────────
		bool NkRendererImpl::BeginFrame() {
			if (!mInitialized)
				return false;
			// mStats n'est PLUS remise a zero ici : l'overlay la lit PENDANT la
			// frame, et l'effacer a l'ouverture lui faisait afficher des zeros
			// perpetuels. Elle est recopiee en FIN de frame depuis les
			// compteurs du command buffer -- le HUD montre donc la frame
			// precedente, complete, comme le font les compteurs de rendu
			// etablis.
			mFrameCtx = {};
			mCpuFrameStartNs = ::nkentseu::NkChrono::Now().nanoseconds;
			if (mEnvironment) // (18/11/2026) un ciel calcule sur son fil : ses textures partent ici
				mEnvironment->Pump();

			// ── LE REDIMENSIONNEMENT SE FAIT AVANT D'OUVRIR LA FRAME ────────────
			// Il etait fait APRES mDevice->BeginFrame : on detruisait donc les
			// cibles de rendu et on reconstruisait tout le graphe AU MILIEU d'une
			// frame deja ouverte, alors que le contexte tient encore des liaisons
			// sur ces memes ressources. C'est ce qui tuait l'application a la
			// restauration d'une fenetre reduite -- le seul moment ou la sequence
			// complete se declenche d'un coup. Redimensionner d'abord, ouvrir la
			// frame ensuite : la frame demarre alors sur des ressources stables.
			// (PAS en mode SetRenderSizeOverride : le rendu y a une resolution
			// independante, la swapchain vit sa vie et MirrorPresent fait le pont.)
			if (mRenderOverrideW == 0) {
				const uint32 sw = mDevice->GetSwapchainWidth(), sh = mDevice->GetSwapchainHeight();
				if ((sw != mCfg.width || sh != mCfg.height) && sw > 0 && sh > 0)
					OnResize(sw, sh);
			}
			// SONDE NK_AGENT_ONRESIZE=<render2d|render3d|overlay|post|aucun|rebuild|attente>
			// [+ _TRAME=<n>, defaut 5] : decompose ApplyRenderSize a taille INCHANGEE.
			//   render2d|render3d|overlay|post : UN SEUL des quatre OnResize, puis
			//                                    WaitIdle + RebuildRenderGraph ;
			//   aucun   : AUCUN OnResize, WaitIdle + RebuildRenderGraph ;
			//   rebuild : RebuildRenderGraph SEUL ;
			//   attente : WaitIdle SEUL.
			// MESURE (banc, +fxaa, cube derive, 11/09) : les SEPT modes retournent dx11 a
			// l'identique (2970 px, y=549.1), Vulkan droit (169.9) -- ET LE MEME BINAIRE
			// SANS AUCUN LEVIER AUSSI. Ce levier n'a donc RIEN isole : la reference
			// « +fxaa sans surtaille, dx11 droit » d'ou il partait avait ete lue sur la
			// MARQUE 2D, dessinee dans Overlay2D APRES FXAA_Final -- un temoin qui ne
			// peut pas voir FXAA. Lue sur le cube (qui traverse FXAA), FXAA seule
			// retourne DX11 et DX12. Garde comme instrument : c'est la seule facon de
			// decomposer ApplyRenderSize a taille egale. Inerte sans la variable.
			{
				static int sQuel = -1;
				static uint32 sTrame = 5;
				static bool sDone = false;
				if (sQuel == -1) {
					sQuel = 0;
					if (const char *v = std::getenv("NK_AGENT_ONRESIZE")) {
						if (std::strcmp(v, "render2d") == 0)
							sQuel = 1;
						else if (std::strcmp(v, "render3d") == 0)
							sQuel = 2;
						else if (std::strcmp(v, "overlay") == 0)
							sQuel = 3;
						else if (std::strcmp(v, "post") == 0)
							sQuel = 4;
						else if (std::strcmp(v, "aucun") == 0)
							sQuel = 5;
						else if (std::strcmp(v, "rebuild") == 0)
							sQuel = 6;
						else if (std::strcmp(v, "attente") == 0)
							sQuel = 7;
					}
					if (const char *t = std::getenv("NK_AGENT_ONRESIZE_TRAME"))
						sTrame = (uint32)std::atoi(t);
				}
				if (sQuel > 0 && !sDone && mFrameCounter >= sTrame) {
					sDone = true;
					const uint32 w0 = mCfg.width, h0 = mCfg.height;
					const char *name = "aucun";
					if (sQuel == 1 && mRender2D) {
						mRender2D->OnResize(w0, h0);
						name = "Render2D";
					}
					if (sQuel == 2 && mRender3D) {
						mRender3D->OnResize(w0, h0);
						name = "Render3D";
					}
					if (sQuel == 3 && mOverlay) {
						mOverlay->OnResize(w0, h0);
						name = "Overlay";
					}
					if (sQuel == 4 && mPostProcess) {
						mPostProcess->OnResize(w0, h0);
						name = "PostProcess";
					}
					const bool attend = (sQuel != 6);
					const bool refait = (sQuel != 7);
					if (attend && mDevice)
						mDevice->WaitIdle();
					if (refait)
						RebuildRenderGraph();
					std::printf(
						"[onresize-seul] OnResize=%s (%u, %u) a la trame %u | WaitIdle=%d RebuildRenderGraph=%d\n",
						sQuel <= 4 ? name : "aucun", w0, h0, mFrameCounter, attend ? 1 : 0, refait ? 1 : 0);
					std::fflush(stdout);
				}
			}

			if (!mDevice->BeginFrame(mFrameCtx))
				return false;
			mDevice->BeginTimestampQuery(0); // chrono GPU : horodatage de debut de frame (2026-09-04)

			// Sélection « outline silhouette » : (dés)activer l'option ajoute/retire les
			// passes SelectionMask + SelectionOutline du graph -> rebuild à l'aplomb de
			// la frame (avant l'exécution du graph dans Present), comme pour un resize.
			if (mRender3D.Get() && mRender3D->ConsumeSelOutlineGraphDirty())
				RebuildRenderGraph();
			// (07/12/2026) Meme aplomb pour l'encre du rendu dessine :
			// la premiere soumission d'un materiau a encre ajoute ses deux passes.
			if (mRender3D.Get() && mRender3D->ConsumeDessinGraphDirty())
				RebuildRenderGraph();
			// (24/12/2026, lot 6) le masque « reactif » des particules se decide dans FlushGraphRebuilds,
			// appele juste plus bas : une vue hors ecran (NogeeVue3D) appelle FlushGraphRebuilds SANS BeginFrame, et
			// c'est elle qui porte les particules et le TAA dans Nogee (mesure a 10 h 21 : le renderer de BeginFrame,
			// celui de l'interface, disait « vfx 0 taa 0 » ; la condition posee ici ne voyait jamais la pluie). if
			// (!mReactiveMaskSet && mVFX.Get() && mVFX->ADesInstancesADessiner() && NkVfxReactifPermis() &&
			// 	NkTAAVersion2() && mPostProcess.Get() && mPostProcess->IsTAAEnabled())
			// 	RebuildRenderGraph(); // (avant 09 h 40 : la meme condition, mais muette ; mesuree inerte dans Nogee)

			// Meme aplomb pour un SetPostConfig qui change le jeu de passes
			// (SSAO/bloom/FXAA/TAA actives ou non) : cf. le commentaire de
			// SetPostConfig — reconstruire en pleine frame est le piege du resize.
			FlushGraphRebuilds();

			// FlushCompilations() retire de BeginFrame : il compilait tous les
			// pipelines avec mCurrentRP={} (avant le 1er Flush qui le set), donc
			// fallback swapchain RP — incompatible avec Geometry HDR. La compilation
			// est desormais 100% lazy au 1er BindInstance, ce qui garantit un
			// mCurrentRP valide. Hitch initial acceptable (5 templates compiles
			// au 1er drawcall) car amorti sur 1 frame.

			// Hot-reload des shaders user-overrides (throttle ~1x/sec a 60fps).
			// PollHotReload est no-op si aucun NkShaderProgram n'a vertPath/fragPath
			// renseignes (= aucun fichier override actif), donc cout negligeable.
			if (mShaders && (mFrameCounter % 60) == 0)
				mShaders->PollHotReload();
			mFrameCounter++;

			mCmd->Reset();
			mCmd->Begin();
			// Les compteurs du command buffer repartent de zero avec la frame :
			// c'est LUI qui compte (NkICommandBuffer, patron NVI), le renderer
			// ne fait que recopier le total en fin de frame.
			mCmd->ResetStats();

			// Reset l'index du pool d'UBO objets de NkRender3D pour la nouvelle frame.
			// Doit etre fait ici (et pas dans BeginScene) sinon des passes multiples
			// dans la meme frame (passe miroir + passe principale, ex. Demo4) se
			// pietinent les UBOs avec les backends a commandes differees (GL).
			if (mRender3D.Get())
				mRender3D->ResetFrame();
			// Phase M.2 : upload du UBO de la collection si dirty.
			if (mMaterialCollection)
				mMaterialCollection->Upload();
			// (11/12/2026) LA PROJECTION 2D PAR DEFAUT, A CHAQUE IMAGE. Render2D ne
			// recevait sa projection que de Begin(cmd, w, h), que personne ne disait obligatoire : le
			// cours « Ma salle » (etapes 3 et 5, kit R3D) dessinait sans l'appeler, gardait une matrice
			// NULLE, et la fenetre ne montrait que la couleur d'effacement de la passe Overlay2D. Un
			// apprenant l'a vu en Vulkan sur NVIDIA (« fenetre noire, capture hors ecran correcte » : la
			// capture lisait la 3D, jamais le 2D). Mesure (couche VK_LAYER_LUNARG_screenshot, image
			// presentee) : 0 pixel dessine sans projection, 98 % avec. La taille est celle de la cible
			// du rendu ; un appelant qui veut une camera 2D appelle toujours Begin() ensuite.
			// Contre-epreuve : NK_RENDERER_MUTATION=projection-2d-absente.
			if (mRender2D.Get()) {
				// Lecture maison (env::GetEnvVar, comparaison a la main) : aucun std:: ajoute.
				bool projectionRetiree = false;
				if (const char *mutation = env::GetEnvVar("NK_RENDERER_MUTATION")) {
					const char *expected = "projection-2d-absente";
					usize i = 0;
					while (expected[i] != '\0' && mutation[i] == expected[i])
						++i;
					projectionRetiree = (expected[i] == '\0' && mutation[i] == '\0');
				}
				if (!projectionRetiree) {
					const uint32 w2 = (mRenderOverrideW != 0) ? mRenderOverrideW : mCfg.width;
					const uint32 h2 = (mRenderOverrideW != 0) ? mRenderOverrideH : mCfg.height;
					mRender2D->SetViewSize(w2, h2);
				}
			}
			mFrameState = NkFrameState::NK_FrameState_Recording;
			return true;
		}

		void NkRendererImpl::EndFrame() {
			// ── GARDE G1 : EndFrame() attend une frame DEJA SOUMISE par Present().
			// C'est CE test qui attrape l'inversion EndFrame()/Present().
			if (mFrameState == NkFrameState::NK_FrameState_Recording) {
				logger.Errorf("[NkRendererImpl] ORDRE DE FRAME INVERSE : EndFrame() appele AVANT Present(). "
							  "La frame device va etre close alors qu'elle n'a jamais ete soumise -- sous "
							  "Vulkan plus rien ne sera soumis ni presente, SANS erreur pilote (ecran noir). "
							  "Corriger l'appelant : Present() PUIS EndFrame(). "
							  "Cf. wiki/Runtime/NKRenderer/Frame-Contract.md\n");
			}
			mDevice->EndFrame(mFrameCtx);  // relit le tampon de commandes : c'est LA que le GPU dessine
			mDevice->EndTimestampQuery(0); // horodatage de fin APRES la relecture -- avant, il tombait avant les
										   // dessins et mesurait l'attente de la frame precedente
			// Chrono GPU (2026-09-04) : le device rend les deux horodatages d'une frame
			// DEJA terminee (une frame de latence, pas d'attente). Tant qu'aucun backend ne
			// repond, gpuTimeValid reste faux et le HUD dit « -- ».
			{
				uint64 ns[4] = {0, 0, 0, 0};
				if (mDevice->GetTimestampResults(ns, 4) && ns[1] >= ns[0]) {
					mStats.gpuTimeMs =
						(float32)((float64)(ns[1] - ns[0]) * (float64)mDevice->GetTimestampPeriodNs() / 1.0e6);
					mStats.gpuTimeValid = true;
					if (ns[3] >= ns[2] && ns[2] != 0) {
						mStats.gpuVfxMs =
							(float32)((float64)(ns[3] - ns[2]) * (float64)mDevice->GetTimestampPeriodNs() / 1.0e6);
						mStats.gpuVfxValid = true;
					}
				}
			}
			// ── LA FRAME EST COMPLETE : on fige ses statistiques ────────────
			// Ces compteurs etaient AFFICHES depuis toujours (overlay
			// « Draw/Tris/Batches ») mais jamais alimentes -- le cadran
			// existait, l'aiguille n'avait jamais ete posee. Ils viennent du
			// command buffer, seul point par ou TOUT appel de dessin passe.
			if (mCmd) {
				const NkICommandBuffer::NkCbStats &cs = mCmd->Stats();
				mStats.drawCalls = cs.drawCalls;
				mStats.triangles = cs.triangles;
				mStats.vertices = cs.vertices;
				// Un « batch » au sens de l'overlay est un appel qui a REGROUPE
				// plusieurs primitives : approximation honnete, le compte exact
				// appartient aux dessinateurs (Render2D/3D), pas au tampon.
				mStats.batchCount = cs.drawCalls;
			}
			// Temps CPU de la frame, mesure ici meme ; le temps GPU demanderait
			// des requetes de timestamp -- il reste a zero tant qu'elles ne
			// sont pas cablees, plutot que d'afficher un chiffre invente.
			mStats.cpuTimeMs = (float32)((::nkentseu::NkChrono::Now().nanoseconds - mCpuFrameStartNs) / 1.0e6);
			mFrameState = NkFrameState::NK_FrameState_Idle;
		}

		void NkRendererImpl::Present() {
			if (!mCmd)
				return;

			// ── GARDE G1 : Present() attend une frame OUVERTE par BeginFrame().
			if (mFrameState != NkFrameState::NK_FrameState_Recording) {
				logger.Errorf("[NkRendererImpl] ORDRE DE FRAME INVALIDE : Present() appele hors d'une frame "
							  "ouverte (etat=%s). Sequence attendue : BeginFrame() -> (soumission) -> "
							  "Present() -> EndFrame(). Present() execute le render graph et SOUMET ; "
							  "EndFrame() ne fait que clore la frame device. "
							  "Cf. wiki/Runtime/NKRenderer/Frame-Contract.md\n",
							  mFrameState == NkFrameState::NK_FrameState_Idle ? "Idle" : "Submitted");
			}

			// Auto-rendering des planar reflections : execute AVANT les passes
			// du RenderGraph. Le RenderGraph ouvrira/fermera ses propres
			// render passes (Shadows, Geometry, ...) ; les BeginRenderPass
			// imbriques sont interdits cote Vulkan, donc les passes RT du
			// PlanarReflectionSystem doivent etre completees ici, AVANT toute
			// BeginRenderPass du graph. Le RT (color attachment du plane) est
			// gere par le system, hors graph.
			if (mPlanarReflection && mRender3D)
				mPlanarReflection->RenderReflections(mCmd, mRender3D.Get());

			mRenderGraph->Execute(mCmd);
			// NB : pas de Reset() ici — le graph persiste entre frames.
			// RebuildRenderGraph() le reset+rebuilds quand les sous-systemes
			// changent (Enable/Disable). Le destructor du graph fait le clean final.
			mCmd->End();
			mDevice->SubmitAndPresent(mCmd);

			// ── Cap FPS (pacing haute précision) ──────────────────────────────────
			// Plafonne la cadence sans jitter : sleep gros grain jusqu'à ~1.2 ms de la
			// cible (la granularité OS du sleep est ~1-15 ms), puis busy-wait (spin) le
			// reste. On ANCRE la prochaine échéance sur l'horaire idéal (mPaceNs +=
			// target), pas sur "now" -> période régulière -> dt lisse (pas de saccade
			// ni de crawl d'ombres). Resync si on prend > 1 frame de retard.
			if (mFrameCapFps > 0.f) {
				const float64 targetNs = 1.0e9 / (float64)mFrameCapFps;
				const float64 nowNs = ::nkentseu::NkChrono::Now().nanoseconds;
				if (mPaceNs > 0.0) {
					const float64 nextNs = mPaceNs + targetNs;
					const float64 remainNs = nextNs - nowNs;
					if (remainNs > 0.0) {
						const float64 spinNs = 1.2e6; // 1.2 ms de spin final
						if (remainNs > spinNs)
							::nkentseu::NkChrono::Sleep((int64)((remainNs - spinNs) / 1.0e6));
						while (::nkentseu::NkChrono::Now().nanoseconds < nextNs) { /* spin */
						}
					}
					mPaceNs = nextNs;
					const float64 after = ::nkentseu::NkChrono::Now().nanoseconds;
					if (after - mPaceNs > targetNs)
						mPaceNs = after; // trop en retard -> resync
				} else {
					mPaceNs = nowNs;
				}
			} else {
				mPaceNs = 0.0;
			}
			mFrameState = NkFrameState::NK_FrameState_Submitted;
		}

		void NkRendererImpl::OnResize(uint32 w, uint32 h) {
			ApplyRenderSize(w, h, /*touchDevice=*/true);
		}

		void NkRendererImpl::SetRenderSizeOverride(uint32 w, uint32 h) {
			// Rendu a une resolution INDEPENDANTE de la fenetre (ex : export 4K
			// pendant affichage 720p). Redimensionne cibles/transients/graph SANS
			// toucher la swapchain (la passe MirrorPresent re-echantillonne vers
			// l'ecran, le viewport etant pose PAR render pass a sa taille).
			// (0,0) = retour a la taille de la fenetre (swapchain).
			if (mRenderOverrideW == w && mRenderOverrideH == h)
				return;
			mRenderOverrideW = w;
			mRenderOverrideH = h;
			const uint32 tw = w ? w : (mDevice ? mDevice->GetSwapchainWidth() : mCfg.width);
			const uint32 th = h ? h : (mDevice ? mDevice->GetSwapchainHeight() : mCfg.height);
			ApplyRenderSize(tw, th, /*touchDevice=*/false);
		}

		void NkRendererImpl::ApplyRenderSize(uint32 w, uint32 h, bool touchDevice) {
			// GARDE AU PUITS, pas seulement chez l'appelant : une fenetre en cours
			// de minimisation glisse son rect de placeholder (~160x28 sous
			// Windows) entre le test « minimisee ? » de la boucle et la lecture
			// de taille -- la course est reelle (reproduite : mort au 3e cycle
			// minimiser/restaurer). Sous 32 px, une cible divisee par la chaine
			// de bloom (/32) tombe a zero et CreateTexture2D echoue en
			// E_INVALIDARG : on refuse net, la vraie taille arrivera a la
			// restauration.
			if (w < 32 || h < 32) {
				logger.Info("[NkRenderer] ApplyRenderSize {0}x{1} refuse (taille degeneree)\n", w, h);
				return;
			}
			mCfg.width = w;
			mCfg.height = h;
			// Propage au RHI pour mettre a jour la swapchain virtuelle (viewport / FBO 0).
			// PAS en mode override de taille de rendu : la swapchain reste a la
			// taille de la fenetre (le blit MirrorPresent fait le pont).
			if (mDevice && touchDevice)
				mDevice->OnResize(w, h);
			// Propage a tous les sous-systemes optionnels (selon la config courante).
			// For2D ne cree pas mPostProcess/mRender3D/mShadow, donc null check avant.
			if (mRender2D)
				mRender2D->OnResize(w, h);
			if (mRender3D)
				mRender3D->OnResize(w, h);
			if (mOverlay)
				mOverlay->OnResize(w, h);
			if (mPostProcess)
				mPostProcess->OnResize(w, h);
			// ON ATTEND QUE LE GPU AIT FINI AVANT DE DETRUIRE QUOI QUE CE SOIT.
			// Le rebuild qui suit libere les ressources transitoires (cible HDR,
			// depth, cibles intermediaires des passes) ; avec plusieurs frames en
			// vol, le GPU peut encore etre en train de les lire. C'est ce qui
			// tuait l'application a la RESTAURATION d'une fenetre reduite
			// (constate par Rihen) : la sequence resize -> rebuild s'executait
			// pendant que des frames precedentes n'etaient pas terminees.
			// ResizeSwapchain fait deja ce WaitIdle pour SES ressources -- mais il
			// n'est pas toujours atteint (taille inchangee, mode override), alors
			// que le rebuild, lui, a lieu dans tous les cas.
			if (mDevice)
				mDevice->WaitIdle();
			// Reset + rebuild du RenderGraph : les ressources transitoires (HDR target,
			// depth buffer) sont dimensionnees via mCfg.width/height au moment du build,
			// donc on doit les recreer apres un changement de taille. RebuildRenderGraph()
			// appelle Reset() puis BuildDefaultRenderGraph() — ne PAS appeler le second
			// tout seul (ca empile des passes au lieu de les remplacer).
			RebuildRenderGraph();
		}

		// ── Config dynamique ───────────────────────────────────────────────────────
		void NkRendererImpl::SetVSync(bool e) {
			mCfg.vsync = e;
		}

		void NkRendererImpl::SetPostConfig(const NkPostConfig &pp) {
			// Le JEU DE PASSES du graphe depend de ces booleens (hasSSAO, bloom,
			// FXAA... dans BuildDefaultRenderGraph) : les changer sans reconstruire
			// laissait l'ancienne passe en place — activer la SSAO depuis un panneau
			// ne faisait RIEN jusqu'au prochain redimensionnement. On ne reconstruit
			// pas ICI (l'appel arrive en pleine frame, pendant que des ressources
			// transitoires sont encore en vol — le piege documente du resize) : on
			// pose un drapeau consomme a l'aplomb de la frame suivante, exactement
			// comme l'outline de selection (ConsumeSelOutlineGraphDirty).
			const NkPostConfig &old = mCfg.postProcess;
			// L'AUTO-EXPOSITION AJOUTE UNE PASSE, elle appartient donc a cette
			// liste au meme titre que la SSAO : la passe « AutoExposure » n'est
			// ajoutee au graphe que si IsAutoExposureEnabled() (cf.
			// BuildDefaultRenderGraph). Sans cette comparaison, cocher la case
			// ne creait AUCUNE passe et l'auto ne demarrait qu'au prochain
			// redimensionnement -- exactement le defaut que le commentaire
			// ci-dessus decrit pour la SSAO, sur un champ qu'il avait oublie.
			// On compare l'ACTIVATION, pas la valeur : passer la force de 0,5 a
			// 0,6 ne change aucune passe.
			const bool autoChanged = old.AutoExposureRequested() != pp.AutoExposureRequested();
			// (22/12/2026) old.contact : l'ombre de contact ajoute la passe SSAO, comme la SSAO
			if (old.ssao != pp.ssao || old.contact != pp.contact || old.bloom != pp.bloom || old.fxaa != pp.fxaa ||
				old.toneMapping != pp.toneMapping || old.aces != pp.aces || old.taa != pp.taa || autoChanged) {
				mPostGraphDirty = true;
				logger.Info("[NkRendererImpl] SetPostConfig : jeu de passes change "
							"(ssao {0}->{1}, auto {2}->{3}) — graphe a reconstruire\n",
							old.ssao ? 1 : 0, pp.ssao ? 1 : 0, old.AutoExposureRequested() ? 1 : 0,
							pp.AutoExposureRequested() ? 1 : 0);
			}
			// (02/12/2026) LES REFLETS DANS L'ECRAN BASCULES EN COURS DE ROUTE (renderer cree avec
			// ssrBasculable) : la decision est prise TOUT DE SUITE (ScreenReflectionsActive repond juste des le
			// retour), le travail du GPU a l'aplomb de la frame suivante (FlushGraphRebuilds -> BasculerReflets). Sans
			// ssrBasculable : comme avant, un autre « ssr » est retenu dans la configuration et sans effet.
			const bool ssrChange = mSsrBasculable && old.ssr != pp.ssr;
			mCfg.postProcess = pp;
			if (ssrChange) {
				// (avalanche : cocher puis decocher dans la meme image annule la bascule ; seule la derniere demande
				// compte)
				mSsrPrevu = PrevoirReflets(mCfg.postProcess.ssr);
				mSsrABasculer = mSsrPrevu != mSsrActive;
				if (mSsrABasculer)
					mPostGraphDirty = true;
			}
			if (mPostProcess)
				mPostProcess->SetConfig(mCfg.postProcess);
		}

		// (02/12/2026) voir la declaration
		bool NkRendererImpl::PrevoirReflets(bool &configSsr) const {
			const char *v = env::GetEnvVar("NK_SSR");
			bool active =
				NkSsrDecide(mDevice->GetApi(), v, NkSsrDorsalPossible(mDevice->GetApi()), mCfg.deferred, configSsr);
			// une bascule ne peut allumer les reflets que si le jeu global a leurs liaisons (creees a l'Init de
			// Render3D ; a l'Init du renderer, Render3D n'existe pas encore : la garde ne joue pas, les liaisons
			// suivront la decision)
			if (active && mRender3D && !mRender3D->SsrBindingsPresent()) {
				logger.Error(
					"[NkRendererImpl] reflets demandes en cours de route, mais le jeu global n'a pas les liaisons "
					"32 a 35 : creer le renderer avec postProcess.ssrBasculable\n");
				active = false;
			}
			return active;
		}

		// (02/12/2026) LA DECISION DES REFLETS (deplacee d'Init, telle quelle) : NkSsrDecide, la passe a part,
		// la seconde sortie de Geometry, la variante du nuanceur PBR (posee si actifs, RETIREE sinon quand ils sont
		// basculables : une bascule vers l'eteint rend le nuanceur d'origine).
		void NkRendererImpl::DeciderReflets() {
			mSsrActive = PrevoirReflets(mCfg.postProcess.ssr);
			// (20/11/2026) la passe a part par defaut ; NK_SSR_ANCIEN=1 : la marche du -15 (variante PBRSsr)
			const char *old = env::GetEnvVar("NK_SSR_ANCIEN");
			mSsrPasse = mSsrActive && !(old && old[0] == '1');
			// (15 h 15) la normale et la rugosite en SECONDE SORTIE de Geometry (MRT) par defaut : la pre-passe
			// redessinee (NK_SSR_PREPASSE=1, gardee pour comparer) coutait 2,53 ms a elle seule (p_alt, 13 dessins, 2
			// candidats : la maison entiere se redessine, comme MotionVectors)
			const char *prepasse = env::GetEnvVar("NK_SSR_PREPASSE");
			mSsrMrt = mSsrPasse && !(prepasse && prepasse[0] == '1');
			if (mSsrActive)
				mShaders->SetVariant("PBR", mSsrPasse ? "PBRSsrP" : "PBRSsr");
			else if (mSsrBasculable)
				mShaders->SetVariant("PBR", "");
			if (mCfg.postProcess.ssr)
				logger.Info("[NkRendererImpl] reflets dans l'ecran : {0}\n",
							!mSsrActive
								? "demandes mais coupes (rendu en avant seul ; OpenGL et DX12 : NK_SSR=1)"
								: (mSsrPasse ? "ACTIFS (passe a part, variante PBRSsrP)"
											 : "ACTIFS (marche dans le rendu, variante PBRSsr : NK_SSR_ANCIEN)"));
		}

		// (02/12/2026) LA BASCULE, a l'aplomb de la frame (FlushGraphRebuilds, avant la scene) : le GPU fini, ne
		// se recree que ce qui depend des reflets (pipelines de la passe Geometry et des materiaux, nuanceur PBR,
		// passes de preparation) ; le graphe se reconstruit ensuite (l'appelant). La scene (maillages, materiaux,
		// textures), la camera et les reglages du rendu restent. Les passes des reflets : Init si actifs, Shutdown
		// sinon (aucune fuite d'une bascule a l'autre : leurs pipelines et jeux se recreent a la demande).
		void NkRendererImpl::BasculerReflets() {
			mSsrABasculer = false;
			if (!mDevice || !mRender3D)
				return;
			const bool before = mSsrActive;
			DeciderReflets();
			if (mSsrActive == before)
				return;
			mDevice->WaitIdle();
			mRender3D->RebuildForSsr(mSsrMrt);
			if (mSsrActive)
				mReflets.Init(mDevice, mShaders.Get(), mResources.Get());
			else
				mReflets.Shutdown();
			mSsrPhase = 0;
			// (02/12/2026) LE TEMOIN QUI FUIT (banc de fuite des bascules, rien sans la variable) : une texture
			// de 64 x 64 creee a chaque bascule et JAMAIS rendue. L'instrument (NkRhiLiveObjects, la ligne « BANC
			// reflets : etat final » de NKCraft) doit la voir monter d'une unite par bascule ; sinon la mesure ne
			// prouve rien.
			{
				static const bool sFuite = env::GetEnvVar("NK_SSR_FUITE_TEMOIN") != nullptr;
				if (sFuite)
					(void)mDevice->CreateTexture(NkTextureDesc::Tex2D(64, 64, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
			}
			static uint32 sBascules = 0;
			++sBascules;
			logger.Info("[NkRendererImpl] reflets dans l'ecran BASCULES (#{0}) : {1}\n", sBascules,
						mSsrActive ? "allumes" : "eteints");
		}

		void NkRendererImpl::SetWireframe(bool e) {
			mCfg.wireframe = e;
			if (mRender3D)
				mRender3D->SetWireframe(e);
		}

		void NkRendererImpl::FlushGraphRebuilds() {
			if (NkFilm().active !=
				mFilmVu) // (19/11) le mode film allume ou eteint : ses passes entrent ou sortent
				mPostGraphDirty = true;
			// (24/12/2026, lot 6) LE MASQUE « REACTIF » DES PARTICULES : la premiere image ou des
			// particules sont a dessiner sous le TAA v2 pose la cible RGBA16F et la passe VfxReactif (une seule fois :
			// mReactiveMaskSet est collant). Ici et non dans BeginFrame : une vue hors ecran (NogeeVue3D) n'appelle que
			// FlushGraphRebuilds. Les conditions sont celles de BuildDefaultRenderGraph, sans quoi on rebatirait a
			// chaque image. Le prix : l'historique du TAA repart une fois, a l'apparition du premier effet. L'etat des
			// six conditions est DIT a chaque changement (une ligne par transition) : un masque qui ne se pose pas dit
			// laquelle manque.
			{
				const bool aVfx = mVFX.Get() != nullptr;
				const bool aInstances = aVfx && mVFX->ADesInstancesADessiner();
				const bool taaActive = mPostProcess.Get() && mPostProcess->IsTAAEnabled();
				const uint32 state = (aVfx ? 1u : 0u) | (aInstances ? 2u : 0u) | (NkVfxReactifPermis() ? 4u : 0u) |
									 (NkTAAVersion2() ? 8u : 0u) | (taaActive ? 16u : 0u) |
									 (mReactiveMaskSet ? 32u : 0u);
				if (state != mReactiveStateReported) {
					mReactiveStateReported = state;
					logger.Info("[NkRendererImpl] masque reactif : vfx {0} instances {1} permis {2} taa2 {3} taa {4} "
								"pose {5}\n",
								aVfx ? 1 : 0, aInstances ? 1 : 0, NkVfxReactifPermis() ? 1 : 0, NkTAAVersion2() ? 1 : 0,
								taaActive ? 1 : 0, mReactiveMaskSet ? 1 : 0);
				}
				if (state == 31u) { // tout est la, sauf le masque
					logger.Info(
						"[NkRendererImpl] masque reactif : des particules sous le TAA v2, reconstruction du graphe\n");
					mPostGraphDirty = true;
				}
			}
			if (!mPostGraphDirty)
				return;
			mPostGraphDirty = false;
			if (mSsrABasculer) // (02/12/2026) les reflets bascules : avant le graphe neuf, qui en depend
				BasculerReflets();
			RebuildRenderGraph();
		}

		// ── Offscreen ─────────────────────────────────────────────────────────────
		NkOffscreenTarget *NkRendererImpl::CreateOffscreen(const NkOffscreenDesc &desc) {
			auto *t = memory::NkGetDefaultAllocator().New<NkOffscreenTarget>();
			if (!t->Init(mDevice, mTextures.Get(), desc)) {
				memory::NkGetDefaultAllocator().Delete(t);
				return nullptr;
			}
			mOffscreenTargets.PushBack(t);
			return t;
		}

		void NkRendererImpl::DestroyOffscreen(NkOffscreenTarget *&t) {
			if (!t)
				return;
			for (uint32 i = 0; i < mOffscreenTargets.Size(); i++) {
				if (mOffscreenTargets[i] == t) {
					t->Shutdown();
					memory::NkGetDefaultAllocator().Delete(t);
					mOffscreenTargets.RemoveAt(i);
					break;
				}
			}
			t = nullptr;
		}

		void NkRendererImpl::SetFinalColorTarget(NkTextureHandle target) {
			if (mFinalColorOverride.id == target.id)
				return;
			mFinalColorOverride = target;
			mMirrorToScreen = false; // reset : le miroir se demande via ...Mirror()
			if (mInitialized)
				RebuildRenderGraph(); // l'import swapchain change de cible
		}

		void NkRendererImpl::SetFinalColorTargetMirror(NkTextureHandle target, bool mirrorToScreen) {
			if (mFinalColorOverride.id == target.id && mMirrorToScreen == mirrorToScreen)
				return;
			mFinalColorOverride = target;
			mMirrorToScreen = mirrorToScreen && target.IsValid();
			if (mInitialized)
				RebuildRenderGraph();
		}

	} // namespace renderer
} // namespace nkentseu