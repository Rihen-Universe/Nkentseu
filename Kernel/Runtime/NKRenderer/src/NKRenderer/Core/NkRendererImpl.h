/**
 * @file NkRendererImpl.h
 * @brief L'implémentation concrète de NkRenderer, qui possède tous les sous-systèmes.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERERIMPL_H__
#define __NKENTSEU_NKRENDERER_NKRENDERERIMPL_H__
#include "NKRenderer/NkRenderer.h"
#include "NkRenderGraph.h"
#include "NkTextureLibrary.h"
#include "NkResources.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Materials/NkMaterialSystem.h"
#include "NKRenderer/Materials/NkMaterialLibrary.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"
#include "NKRenderer/Tools/Shadow/NkShadowSystem.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKRenderer/Tools/PostProcess/NkPostProcessStack.h"
#include "NKRenderer/Tools/PostProcess/NkScreenReflections.h" // (20/11/2026) les reflets dans l'ecran
#include "NKRenderer/Tools/Overlay/NkOverlayRenderer.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/VFX/NkVFXSystem.h"
#include "NKAnima/Clip/NkAnimation.h"
#include "NKRenderer/Tools/Animation/NkAnimationSystem.h"
#include "NKRenderer/Tools/Simulation/NkSimulationRenderer.h"
#include "NKCore/NkAtomic.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief L'implémentation concrète de NkRenderer : elle possède les sous-systèmes du rendu et conduit
		 *        chaque image, de BeginFrame à EndFrame.
		 */
		class NkRendererImpl final : public NkRenderer {
			public:
				/// @brief Construit le moteur.
				/// @param device Périphérique.
				/// @param cfg Configuration.
				NkRendererImpl(NkIDevice *device, const NkRendererConfig &cfg);
				/// @brief Détruit le moteur.
				~NkRendererImpl() override;

				/// @brief NkRenderer interface
				bool Initialize() override;
				/// @brief Libère les sous-systèmes.
				void Shutdown() override;

				/// @brief Dit si le moteur est utilisable.
				/// @return Vrai si oui.
				bool IsValid() const override {
					return mInitialized;
				}

				/// @brief Ouvre une image.
				/// @return Faux si aucune image ne peut être dessinée.
				bool BeginFrame() override;
				/// @brief Termine l'image.
				void EndFrame() override;
				/// @brief Affiche l'image.
				void Present() override;

				/// @brief Fixe la limite d'images par seconde.
				/// @param fps La limite, zéro et moins pour la couper.
				void SetFrameRateCap(float32 fps) override {
					mFrameCapFps = (fps > 0.f) ? fps : 0.f;
				}

				/// @brief La limite d'images par seconde.
				/// @return La limite.
				float32 GetFrameRateCap() const override {
					return mFrameCapFps;
				}

				/// @brief Adapte le moteur à une nouvelle taille.
				/// @param w Largeur.
				/// @param h Hauteur.
				void OnResize(uint32 w, uint32 h) override;

				/// @brief Le graphe de rendu.
				/// @return Le sous-système ou l'objet.
				NkRenderGraph *GetRenderGraph() override {
					return mRenderGraph.Get();
				}

				/// @brief La bibliothèque de textures.
				/// @return Le sous-système ou l'objet.
				NkTextureLibrary *GetTextures() override {
					return mTextures.Get();
				}

				/// @brief La bibliothèque de shaders.
				/// @return Le sous-système ou l'objet.
				NkShaderLibrary *GetShaders() override {
					return mShaders.Get();
				}

				/// @brief Le système de maillages.
				/// @return Le sous-système ou l'objet.
				NkMeshSystem *GetMeshSystem() override {
					return mMeshSystem.Get();
				}

				/// @brief Le système de matériaux.
				/// @return Le sous-système ou l'objet.
				NkMaterialSystem *GetMaterials() override {
					return mMaterials.Get();
				}

				/// @brief Le moteur 2D.
				/// @return Le sous-système ou l'objet.
				NkRender2D *GetRender2D() override {
					return mRender2D.Get();
				}

				/// @brief Le moteur 3D.
				/// @return Le sous-système ou l'objet.
				NkRender3D *GetRender3D() override {
					return mRender3D.Get();
				}

				/// @brief La collection de paramètres des matériaux.
				/// @return Le sous-système ou l'objet.
				class NkMaterialCollection *GetMaterialCollection() override {
					return mMaterialCollection.Get();
				}

				/// @brief Le moteur de texte.
				/// @return Le sous-système ou l'objet.
				NkTextRenderer *GetTextRenderer() override {
					return mTextRenderer.Get();
				}

				/// @brief Les post-traitements.
				/// @return Le sous-système ou l'objet.
				NkPostProcessStack *GetPostProcess() override {
					return mPostProcess.Get();
				}

				/// @brief Les surimpressions.
				/// @return Le sous-système ou l'objet.
				NkOverlayRenderer *GetOverlay() override {
					return mOverlay.Get();
				}

				/// @brief Les ombres.
				/// @return Le sous-système ou l'objet.
				NkVirtualShadowMaps *GetShadow() override {
					return mShadow.Get();
				}

				/// @brief Le système d'environnement.
				/// @return Le sous-système ou l'objet.
				NkEnvironmentSystem *GetEnvironment() override {
					return mEnvironment.Get();
				}

				/// @brief Les effets visuels.
				/// @return Le sous-système ou l'objet.
				NkVFXSystem *GetVFX() override {
					return mVFX.Get();
				}

				/// @brief L'animation.
				/// @return Le sous-système ou l'objet.
				NkAnimationSystem *GetAnimation() override {
					return mAnimation.Get();
				}

				/// @brief Les simulations.
				/// @return Le sous-système ou l'objet.
				NkSimulationRenderer *GetSimulation() override {
					return mSimulation.Get();
				}

				/// @brief Crée une cible hors écran.
				/// @param desc Description.
				/// @return La cible, ou nul.
				NkOffscreenTarget *CreateOffscreen(const NkOffscreenDesc &desc) override;
				/// @brief Détruit une cible et remet le pointeur à nul.
				/// @param t La cible.
				void DestroyOffscreen(NkOffscreenTarget *&t) override;
				/// @brief Choisit la cible de l'image finale.
				/// @param target Texture.
				void SetFinalColorTarget(NkTextureHandle target) override;
				/// @brief Choisit la cible finale avec copie vers l'écran.
				/// @param target Texture.
				/// @param mirrorToScreen Vrai pour copier à l'écran.
				void SetFinalColorTargetMirror(NkTextureHandle target, bool mirrorToScreen) override;
				/// @brief Impose la taille de rendu.
				/// @param w Largeur.
				/// @param h Hauteur.
				void SetRenderSizeOverride(uint32 w, uint32 h) override;
				/// @brief Fixe la couleur de fond.
				/// @param rgba Couleur.
				void SetBackgroundColor(NkVec4f rgba) override;

				/// @brief Callback UI applicatif (NKUI & co) exécuté en fin de passe
				/// Overlay2D : cf. NkRenderer.h. [AJOUT 2026-07-25]
				void SetUIOverlayCallback(const NkUIOverlayCallback &cb) override;

				/// @brief Les reflets plans.
				/// @return Le sous-système ou l'objet.
				class NkPlanarReflectionSystem *GetPlanarReflection() override {
					return mPlanarReflection.Get();
				}

				/// @brief L'occlusion par voxels.
				/// @return Le sous-système ou l'objet.
				class NkVoxelAOSystem *GetVoxelAO() override {
					return mVoxelAO.Get();
				}

				/// @brief Active ou coupe la synchronisation verticale.
				/// @param e Vrai pour l'activer.
				void SetVSync(bool e) override;
				/// @brief Change la configuration des post-traitements.
				/// @param pp Configuration.
				void SetPostConfig(const NkPostConfig &pp) override;

				/// @brief (08/12/2026) l'historique du TAA oublie : meme effet que la reconstruction du graphe
				/// sur l'accumulation (NkRendererImpl.cpp, mTAAHasPrev = false), sans reconstruire le graphe.
				void ResetTAAHistory() override {
					mTAAHasPrev = false;
				}

				/// @brief Active ou coupe le fil de fer.
				/// @param e Vrai pour l'activer.
				void SetWireframe(bool e) override;
				/// @brief Reconstruit le graphe si nécessaire.
				void FlushGraphRebuilds() override;

				/// @brief Dit si les reflets en espace écran sont actifs.
				/// @return Vrai si oui.
				bool ScreenReflectionsActive() const override {
					return mSsrToToggle ? mSsrPlanned : mSsrActive;
				}

				/// @brief Runtime subsystem toggle
				bool EnableSubsystem(NkSubsystemFlags flags) override;
				/// @brief Coupe des sous-systèmes.
				/// @param flags Lesquels.
				void DisableSubsystem(NkSubsystemFlags flags) override;
				/// @brief Dit si des sous-systèmes sont actifs.
				/// @param flags Lesquels.
				/// @return Vrai s'ils le sont.
				bool IsSubsystemActive(NkSubsystemFlags flags) const override;
				/// @brief Les sous-systèmes actifs.
				/// @return L'ensemble.
				NkSubsystemFlags GetActiveSubsystems() const override;

				/// @brief Les statistiques de rendu.
				/// @return Les compteurs.
				const NkRendererStats &GetStats() const override {
					return mStats;
				}

				/// @brief Remet les statistiques à zéro.
				void ResetStats() override {
					mStats.Reset();
				}

				/// @brief Le périphérique.
				/// @return Le sous-système ou l'objet.
				NkIDevice *GetDevice() const override {
					return mDevice;
				}

				/// @brief La liste de commandes.
				/// @return Le sous-système ou l'objet.
				NkICommandBuffer *GetCmd() const override {
					return mCmd;
				}

				/// @brief Le rang de l'image en vol.
				/// @return La valeur.
				uint32 GetFrameIndex() const override {
					return mFrameIndex;
				}

				/// @brief La largeur.
				/// @return La valeur.
				uint32 GetWidth() const override {
					return mCfg.width;
				}

				/// @brief La hauteur.
				/// @return La valeur.
				uint32 GetHeight() const override {
					return mCfg.height;
				}

				/// @brief La configuration du moteur.
				/// @return La configuration.
				const NkRendererConfig &GetConfig() const override {
					return mCfg;
				}

				/// @brief (28/11/2026) l'origine flottante : l'historique recale (NkRenderer.h)
				void ShiftHistory(const math::NkVec3f &d) override;

			private:
				NkIDevice *mDevice = nullptr;
				NkRendererConfig mCfg;
				NkICommandBuffer *mCmd = nullptr;
				NkISwapchain *mSwapchain = nullptr;
				uint32 mFrameIndex = 0;
				// Cap FPS (pacing haute précision dans Present). 0 = illimité.
				// Init depuis NK_FPS_CAP dans Initialize. mPaceNs = timestamp (ns) de
				// fin de la frame précédente pour mesurer la période.
				float32 mFrameCapFps = 0.f;
				float64 mPaceNs = 0.0;
				// Depart de la frame courante (ns) : sert au cpuTimeMs des stats.
				float64 mCpuFrameStartNs = 0.0;
				uint32 mFrameCounter = 0; // throttle counter for hot-reload polling
				// (24/12/2026, lot 6) vrai quand le graphe courant porte le masque « réactif » des
				// particules (cible du mouvement RGBA16F et passe VfxReactif). Collant : une fois des particules vues
				// sous le TAA v2, le masque reste jusqu'à la fin (pas de reconstruction à chaque apparition). Voir
				// BuildDefaultRenderGraph.
				bool mReactiveMaskSet = false;
				bool mRainInGraph = false; ///< le graphe courant porte les passes de la pluie
				uint32 mCloudDivisor = 0; ///< nuages en volume : diviseur de la cible du graphe courant ; 0 : pas de passe
				uint32 mReactiveStateReported =
					0xFFFFFFFFu; // les six conditions du masque, dites a chaque changement (BeginFrame)
				NkFrameContext mFrameCtx;
				bool mInitialized = false;
				NkRendererStats mStats;
				// SONDE NK_AGENT_TONELDR=<png> : relecture BRUTE du transient ToneLDR,
				// l'ENTREE de FXAA, lignes telles que STOCKEES (aucune convention de
				// relecteur appliquee). Une seule prise par processus.
				NkBufferHandle mDbgToneBuf;
				bool mDbgTonePending = false, mDbgToneDone = false;
				uint32 mDbgToneW = 0, mDbgToneH = 0;

				// ── ETAT DE FRAME : garde G1 (2026-08-27) ────────────────────────
				// Present() et EndFrame() portent des noms qui disent l'INVERSE de ce
				// qu'ils font : Present() execute le graphe, ferme le command buffer
				// et SOUMET ; EndFrame() ne fait que clore la frame device. Appeles
				// dans l'ordre inverse, la frame device est close alors qu'elle n'a
				// jamais ete soumise -- sous Vulkan plus rien n'est soumis ni
				// presente, et AUCUNE erreur pilote n'est levee
				// (NkVulkanDevice.cpp:2273/2397/2420). GL et DX11 n'ont pas cette
				// garde : l'inversion y est invisible, ce qui a laisse le defaut
				// vivre dans 3 fichiers, dont NkApplication.
				// Cette garde ne CHANGE RIEN au comportement : elle journalise, et
				// nomme le fautif. Le mode PARTAGE (l'hote possede la frame, cf.
				// wiki/Runtime/NKRenderer/Frame-Contract.md flux C) n'appelle aucune
				// de ces trois methodes : l'etat y reste Idle, sans faux positif.
				enum class NkFrameState : uint8 {
					NK_FrameState_Idle,
					NK_FrameState_Recording,
					NK_FrameState_Submitted
				};
				NkFrameState mFrameState = NkFrameState::NK_FrameState_Idle;

				// Sous-systèmes (ordre d'initialisation = ordre de déclaration)
				memory::NkUniquePtr<NkResources> mResources;   // toujours actif (default tex/samplers/layouts)
				memory::NkUniquePtr<NkShaderLibrary> mShaders; // toujours actif (compile/cache des shaders)
				memory::NkUniquePtr<NkRenderGraph> mRenderGraph;
				memory::NkUniquePtr<NkTextureLibrary> mTextures;
				memory::NkUniquePtr<NkMeshSystem> mMeshSystem;
				memory::NkUniquePtr<NkMaterialSystem> mMaterials;
				memory::NkUniquePtr<NkMaterialLibrary> mMaterialLibrary;			 // Phase G
				memory::NkUniquePtr<class NkMaterialCollection> mMaterialCollection; // Phase M.2
				NkVec4f mClearColor = {0.05f, 0.05f, 0.07f, 1.f};					 ///< fond de la passe Geometry
				memory::NkUniquePtr<NkVirtualShadowMaps> mShadow;
				memory::NkUniquePtr<NkEnvironmentSystem> mEnvironment;
				memory::NkUniquePtr<NkRender2D> mRender2D;
				memory::NkUniquePtr<NkRender3D> mRender3D;
				memory::NkUniquePtr<NkTextRenderer> mTextRenderer;
				memory::NkUniquePtr<NkPostProcessStack> mPostProcess;
				memory::NkUniquePtr<NkOverlayRenderer> mOverlay;
				memory::NkUniquePtr<NkVFXSystem> mVFX;
				memory::NkUniquePtr<NkAnimationSystem> mAnimation;
				memory::NkUniquePtr<NkSimulationRenderer> mSimulation;
				memory::NkUniquePtr<class NkPlanarReflectionSystem> mPlanarReflection;
				memory::NkUniquePtr<class NkVoxelAOSystem> mVoxelAO; // Phase H.6

				NkVector<NkOffscreenTarget *> mOffscreenTargets;
				NkTextureHandle mFinalColorOverride{}; // sortie graph -> RT externe (vide=swapchain)
				NkUIOverlayCallback mUIOverlayCb{};	   // overlay UI applicatif (Overlay2D)
				bool mMirrorToScreen = false;		   // MirrorPresent : recopie la cible redirigee vers le swapchain
				uint32 mRenderOverrideW = 0, mRenderOverrideH = 0; // 0 = suit la fenetre
				// TAA (Phase L) : viewProj de la frame PRECEDENTE, conservee ici car
				// la reprojection a besoin de deux frames consecutives. mTAAHasPrev
				// vaut false a la premiere frame (et apres un redimensionnement) :
				// pas d'historique exploitable, la passe se comporte en passe-plat.
				NkMat4f mTAAPrevViewProj = NkMat4f::Identity();
				bool mTAAHasPrev = false;
				// (25/11/2026) E1, L'AGRANDISSEMENT TEMPOREL (NK_AGRANDIR, NkTAAVersion.h) : la
				// taille CALCULEE de la scene, posee par BuildDefaultRenderGraph (== mCfg.width x height sans E1 ; 0
				// avant le premier graphe : RenderW / RenderH rendent alors la taille affichee), et E1 actif dans ce
				// graphe
				uint32 mRenderW = 0, mRenderH = 0;
				bool mUpscaleActive = false;

				uint32 RenderW() const {
					return (mUpscaleActive && mRenderW) ? mRenderW : mCfg.width;
				}

				uint32 RenderH() const {
					return (mUpscaleActive && mRenderH) ? mRenderH : mCfg.height;
				}

				// SetPostConfig a change le JEU de passes (SSAO/bloom/FXAA...) :
				// reconstruire le graphe a l'aplomb de la frame suivante, jamais en
				// pleine frame (meme patron que l'outline de selection).
				bool mPostGraphDirty = false;
				// (19/11/2026) le mode film (NkRenderFilm.h) : l'etat vu a la derniere construction du graphe,
				// et si ses passes y sont (il faut aussi le HDR du post-traitement)
				bool mFilmVu = false;
				bool mFilmInGraph = false;
				// (20/11/2026) LES REFLETS DANS L'ECRAN (NkScreenReflections, Include/NkSsr.glsli) :
				// mSsrActive decide a l'Initialize (postProcess.ssr ou NK_SSR=1, Vulkan, rendu en avant) ; la viewProj
				// de l'image qui a rempli les cibles, et si elles sont valides (false apres une reconstruction du
				// graphe).
				bool mSsrActive = false;
				// (02/12/2026) LA DECISION DES REFLETS, a un seul endroit (Init et ToggleReflections) :
				// mSsrActive, mSsrPasse, mSsrMrt et la variante du nuanceur PBR, depuis mCfg.postProcess.ssr et NK_SSR.
				void DecideReflections();
				// la reponse de la decision, sans rien poser (NkSsrDecide et la garde des liaisons ; configSsr
				// mis a jour par NK_SSR comme a l'Init) : DecideReflections et SetPostConfig la partagent.
				bool PrevoirReflets(bool &configSsr) const;
				// postProcess.ssrBasculable lu a la creation ; mSsrToToggle : un SetPostConfig a change la
				// decision (mSsrPlanned), FlushGraphRebuilds (avant la scene) appelle ToggleReflections, qui l'applique et
				// ne recree que ce qui en depend. D'ici la, l'image en cours garde l'etat d'avant, entier.
				bool mSsrBasculable = false;
				bool mSsrToToggle = false;
				bool mSsrPlanned = false;
				void ToggleReflections();
				bool mSsrHasPrev = false;
				NkMat4f mSsrPrevViewProj = NkMat4f::Identity();
				NkScreenReflections mReflets;
				// (20/11/2026) LA PASSE A PART (NK_SSR=1 ; NK_SSR_ANCIEN=1 : la marche du -15 dans le
				// nuanceur en avant, gardee pour comparer) : pre-passe SsrGeo, marche SsrTrace a demi-resolution,
				// SsrResolve + SsrStore ; le rendu de l'image suivante lit SsrHist (Include/NkSsrLire.glsli).
				// mSsrPreviousVP : la viewProj de l'image d'avant (l'historique) ; mSsrHistValid : SsrHist est rempli ;
				// mSsrResolu : le reflet de l'image precedente existe (le rendu peut le lire) ; mSsrPhase : la phase.
				void FillSsrBlock(NkScreenReflections::PassBlock &b) const;
				bool mSsrPasse = false;
				bool mSsrMrt =
					false; // la cible SsrGeo en seconde sortie de Geometry (sinon : la pre-passe, NK_SSR_PREPASSE=1)
				bool mSsrHistValid = false;
				bool mSsrResolu = false;
				NkMat4f mSsrPreviousVP = NkMat4f::Identity();
				uint32 mSsrPhase = 0;
				void ApplyRenderSize(uint32 w, uint32 h, bool touchDevice);

				bool InitRHI();
				void BuildDefaultRenderGraph();
				// (12/11/2026) LE MSAA : le nombre d'echantillons de la passe Geometry (msaaSamples, ou NK_MSAA=<n>
				// pour un banc), borne a 2, 4 ou 8 et a ce que le materiel accepte ; 1 sans post-traitement.
				uint32 MsaaEffectif(bool hasPP) const;
				uint32 mMsaaActive = 1;

				// Seuil du bright pass, ancre sur le BLANC AFFICHE (donc divise par
				// l'exposition effective). A APPELER A L'EXECUTION DE LA PASSE, pas
				// a la construction du graphe : l'exposition s'adapte a chaque
				// frame alors que le graphe ne se reconstruit presque jamais.
				// Mesure du 15/08 quand il etait fige : seuil 7,24 applique contre
				// 144,8 reclame, facteur 20 stable sur 841 frames.
				float ComputeBloomThreshold() const;

				// ── Helpers d'init/teardown par sous-systeme (utilises a la fois
				//    par Initialize() et par EnableSubsystem/DisableSubsystem) ────
				bool InitShadow();
				bool InitEnvironment();
				bool InitRender2D();
				bool InitRender3D();
				bool InitTextRenderer();
				bool InitPostProcess();
				bool InitOverlay();
				bool InitVFX();
				bool InitAnimation();
				bool InitSimulation();

				// Reconstruit le render graph apres changement de sous-systemes
				void RebuildRenderGraph();
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERERIMPL_H__
