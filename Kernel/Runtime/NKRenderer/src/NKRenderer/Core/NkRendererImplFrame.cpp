/**
 * @file NkRendererImplFrame.cpp
 * @brief NkRendererImpl : l'image (début, fin, présentation), la taille de rendu, les réglages à chaud et les cibles hors écran.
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

		// Défini avec le graphe de rendu (NkRendererImplGraph.cpp).
		bool NkVfxReactiveAllowed();

		// (28/11/2026) L'ORIGINE FLOTTANTE (NkRenderer::ShiftHistory) : les matrices de l'image
		// d'avant passent dans le nouveau repere de rendu, VP' = VP x Translation(d). NK_NOGE_HISTORIQUE_RECALE=0 (lue
		// par Noge, qui n'appelle alors pas) : la contre-epreuve.
		void NkRendererImpl::ShiftHistory(const math::NkVec3f &d) {
			const NkMat4f t = NkMat4f::Translation(d);
			mTAAPrevViewProj = mTAAPrevViewProj * t;
			mSsrPrevViewProj = mSsrPrevViewProj * t;
			mSsrPreviousVP = mSsrPreviousVP * t;
			if (mRender3D)
				mRender3D->ShiftHistory(d);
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
				static uint32 sFrame = 5;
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
						sFrame = (uint32)std::atoi(t);
				}
				if (sQuel > 0 && !sDone && mFrameCounter >= sFrame) {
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
			if (mRender3D.Get() && mRender3D->ConsumeDrawGraphDirty())
				RebuildRenderGraph();
			// (24/12/2026, lot 6) le masque « reactif » des particules se decide dans FlushGraphRebuilds,
			// appele juste plus bas : une vue hors ecran (NogeeView3D) appelle FlushGraphRebuilds SANS BeginFrame, et
			// c'est elle qui porte les particules et le TAA dans Nogee (mesure a 10 h 21 : le renderer de BeginFrame,
			// celui de l'interface, disait « vfx 0 taa 0 » ; la condition posee ici ne voyait jamais la pluie). if
			// (!mReactiveMaskSet && mVFX.Get() && mVFX->HasInstancesToDraw() && NkVfxReactiveAllowed() &&
			// 	NkTAAVersion2() && mPostProcess.Get() && mPostProcess->IsTAAEnabled())
			// 	RebuildRenderGraph(); // (avant 09 h 40 : la meme condition, mais muette ; mesuree inerte dans Nogee)

			// Meme aplomb pour un SetPostConfig qui change le jeu de passes
			// (SSAO/bloom/FXAA/TAA actives ou non) : cf. le commentaire de
			// SetPostConfig : reconstruire en pleine frame est le piege du resize.
			FlushGraphRebuilds();

			// FlushCompilations() retire de BeginFrame : il compilait tous les
			// pipelines avec mCurrentRP={} (avant le 1er Flush qui le set), donc
			// fallback swapchain RP : incompatible avec Geometry HDR. La compilation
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
				bool removedProjection = false;
				if (const char *mutation = env::GetEnvVar("NK_RENDERER_MUTATION")) {
					const char *expected = "projection-2d-absente";
					usize i = 0;
					while (expected[i] != '\0' && mutation[i] == expected[i])
						++i;
					removedProjection = (expected[i] == '\0' && mutation[i] == '\0');
				}
				if (!removedProjection) {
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
			// NB : pas de Reset() ici, le graph persiste entre frames.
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
			// appelle Reset() puis BuildDefaultRenderGraph() : ne PAS appeler le second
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
			// laissait l'ancienne passe en place : activer la SSAO depuis un panneau
			// ne faisait RIEN jusqu'au prochain redimensionnement. On ne reconstruit
			// pas ICI (l'appel arrive en pleine frame, pendant que des ressources
			// transitoires sont encore en vol : le piege documente du resize) : on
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
			// retour), le travail du GPU a l'aplomb de la frame suivante (FlushGraphRebuilds -> ToggleReflections). Sans
			// ssrBasculable : comme avant, un autre « ssr » est retenu dans la configuration et sans effet.
			const bool ssrChange = mSsrBasculable && old.ssr != pp.ssr;
			mCfg.postProcess = pp;
			if (ssrChange) {
				// (avalanche : cocher puis decocher dans la meme image annule la bascule ; seule la derniere demande
				// compte)
				mSsrPlanned = PrevoirReflets(mCfg.postProcess.ssr);
				mSsrToToggle = mSsrPlanned != mSsrActive;
				if (mSsrToToggle)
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
		void NkRendererImpl::DecideReflections() {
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
		void NkRendererImpl::ToggleReflections() {
			mSsrToToggle = false;
			if (!mDevice || !mRender3D)
				return;
			const bool before = mSsrActive;
			DecideReflections();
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
			// Des nuages en volume apparaissent, disparaissent ou changent de qualité : leur passe suit.
			if ((NkSceneClouds().Active() ? NkCloudTargetDivisor(NkSceneClouds().quality) : 0u) != mCloudDivisor)
				mPostGraphDirty = true;
			if (mRender3D && mRender3D->RainPresent() != mRainInGraph) // la pluie commence, ou le sol a fini de sécher
				mPostGraphDirty = true;
			// (24/12/2026, lot 6) LE MASQUE « REACTIF » DES PARTICULES : la premiere image ou des
			// particules sont a dessiner sous le TAA v2 pose la cible RGBA16F et la passe VfxReactif (une seule fois :
			// mReactiveMaskSet est collant). Ici et non dans BeginFrame : une vue hors ecran (NogeeView3D) n'appelle que
			// FlushGraphRebuilds. Les conditions sont celles de BuildDefaultRenderGraph, sans quoi on rebatirait a
			// chaque image. Le prix : l'historique du TAA repart une fois, a l'apparition du premier effet. L'etat des
			// six conditions est DIT a chaque changement (une ligne par transition) : un masque qui ne se pose pas dit
			// laquelle manque.
			{
				const bool aVfx = mVFX.Get() != nullptr;
				const bool aInstances = aVfx && mVFX->HasInstancesToDraw();
				const bool taaActive = mPostProcess.Get() && mPostProcess->IsTAAEnabled();
				const uint32 state = (aVfx ? 1u : 0u) | (aInstances ? 2u : 0u) | (NkVfxReactiveAllowed() ? 4u : 0u) |
									 (NkTAAVersion2() ? 8u : 0u) | (taaActive ? 16u : 0u) |
									 (mReactiveMaskSet ? 32u : 0u);
				if (state != mReactiveStateReported) {
					mReactiveStateReported = state;
					logger.Info("[NkRendererImpl] masque reactif : vfx {0} instances {1} permis {2} taa2 {3} taa {4} "
								"pose {5}\n",
								aVfx ? 1 : 0, aInstances ? 1 : 0, NkVfxReactiveAllowed() ? 1 : 0, NkTAAVersion2() ? 1 : 0,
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
			if (mSsrToToggle) // (02/12/2026) les reflets bascules : avant le graphe neuf, qui en depend
				ToggleReflections();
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