/**
 * @file NkRendererImplGraph.cpp
 * @brief NkRendererImpl : le graphe de rendu par défaut et les réglages qu'il lit.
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
		static float NkTracerBloomScatter(int level, float32 radius, uint32 renderW, uint32 renderH) {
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
			for (int k = 0; k <= level && k < 5; ++k) {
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
		// Sans « static » : NkRendererImplFrame.cpp (BeginFrame) lit la même valeur.
		bool NkVfxReactiveAllowed() {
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
		static float32 NkSsrSettings(uint32 i) {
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
		// NkSsrSettings(3);
		static float32 NkSsrSignY(const NkRender3D *r3d) {
			(void)r3d;
			return NkSsrSettings(3);
		}

		// le bloc des passes SsrTrace / SsrResolve / SsrStore (Include/NkSsrPasse.glsli), pour l'image COURANTE
		// (mSsrPrevViewProj vient d'etre pose par SsrPrep) ; passe2.x (historique) et .z (copie) : a l'appelant
		void NkRendererImpl::FillSsrBlock(NkScreenReflections::PassBlock &b) const {
			const NkMat4f &proj = mRender3D->GetRenderProj();
			b.ssrPrevViewProj = mSsrPrevViewProj;
			b.invViewProj = mSsrPrevViewProj.Inverse();
			b.vpBefore = mSsrPreviousVP;
			b.ssrParams =
				NkVec4f{1.f, NkSsrSignY(mRender3D.Get()), NkSsrSettings(0), NkSsrSettings(1)}; // le signe
			// (25/11/2026) RenderW / RenderH : la taille calculee sous E1, mCfg.width / height sinon
			b.ssrParams2 = NkVec4f{0.05f, NkSsrSettings(5), proj[1][1] * 0.5f * (float32)RenderH(), 0.f};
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
			const uint32 ph = NkSsrSettings(7) > 0.5f ? 0u : (ssrCount % 4u);
			b.passe = NkVec4f{kPhase[ph][0], kPhase[ph][1], proj[2][2], proj[3][2]};
			b.passe2 = NkVec4f{0.f, NkSsrSettings(6), 0.f, 0.f};
		}

		// NK_SSR_ALTERNE : la phase courante (true = reflet eteint), avancee une fois par passe Geometry
		static bool sSsrOffByAlternation = false;

		static void NkSsrStepAlternation() {
			static uint32 sImage = 0;
			const float32 n = NkSsrSettings(4);
			if (n < 1.f) {
				sSsrOffByAlternation = false;
				return;
			}
			const bool turnedOff = ((sImage++ / (uint32)n) % 2u) == 1u;
			if (turnedOff != sSsrOffByAlternation)
				logger.Info("[SSR-ALTERNE] image {0} : reflet {1}\n", sImage, turnedOff ? "ETEINT" : "ALLUME");
			sSsrOffByAlternation = turnedOff;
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
				const uint32 phases = active ? NkUpscalePhases(e) : 8u;
				if (mRender3D)
					mRender3D->SetRenderSize(active ? mRenderW : 0u, active ? mRenderH : 0u, phases);
				if (e > 0.f)
					logger.Info("[E1] {0} : rendu {1}x{2}, affiche {3}x{4}, gigue {5} phases\n",
								active ? "ACTIF" : "INACTIF (TAA, 3D, post-traitement ou film)", mRenderW, mRenderH,
								mCfg.width, mCfg.height, phases);
			}
			// dans la suite, RenderW() / RenderH() = la taille de la SCENE ; mCfg.width / height = l'affichee

			// Swapchain (toujours imported : c'est l'output final de la frame).
			// Si une cible finale externe est fournie (viewport editeur sur device
			// partage), on redirige la sortie du graph vers elle (RT echantillonnable)
			// au lieu de la swapchain : pipeline COMPLET (ombres/eclairage/IBL/tonemap).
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
			// est juste un point d'ordonnancement : le RenderGraph ne touche pas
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
			NkGraphResId shadowAtlas = NK_INVALID_RES_ID;
			if (hasShadow) {
				static const bool kShadowsOutside = env::GetEnvVar("NK_GRAPHE_OMBRES_HORS") != nullptr;
				static const bool kShadowMutation = env::GetEnvVar("NK_GRAPHE_OMBRES_MUTATION") != nullptr;
				const NkTextureHandle atlas = mShadow->GetAtlasTexture();
				if (kShadowsOutside || !atlas.IsValid()) {
					g.AddPass("Shadows", NkPassType::NK_PassType_Shadow)
						.SetAlwaysExecute(true) // outputs hors-graph (FBO interne au ShadowSystem)
						.Execute([this](NkICommandBuffer *cmd) {
							// Rend toutes les ombres.
							mShadow->RenderAllShadows(cmd);
						});
				} else {
					shadowAtlas = g.ImportTexture("ShadowAtlas", atlas, NkResourceState::NK_ResourceState_Shader_Read);
					auto &sp = g.AddPass("Shadows", NkPassType::NK_PassType_Shadow);
					if (!kShadowMutation)
						sp.WritesExterne(shadowAtlas, NkResourceState::NK_ResourceState_Shader_Read);
					sp.Execute([this](NkICommandBuffer *cmd) {
						// Rend toutes les ombres.
						mShadow->RenderAllShadows(cmd);
					});
				}
			}

			// ── Nuages en volume (NkVolumetricClouds.h) ───────────────────────
			// Calculés avant la géométrie dans leur cible, posés par elle juste après le ciel. Sans nuage ou sans cible
			// HDR : pas de passe, le graphe d'avant.
			NkGraphResId cloudColor = NK_INVALID_RES_ID;
			mCloudDivisor = NkSceneClouds().Active() ? NkCloudTargetDivisor(NkSceneClouds().quality) : 0u;
			if (has3D && hasPP && mCloudDivisor > 0u) {
				const uint32 cloudW = (RenderW() + mCloudDivisor - 1u) / mCloudDivisor;
				const uint32 cloudH = (RenderH() + mCloudDivisor - 1u) / mCloudDivisor;
				NkTextureDesc cloudDesc =
					NkTextureDesc::RenderTarget(cloudW, cloudH, NkGPUFormat::NK_GPUFormat_RGBA16_Float);
				cloudDesc.debugName = "Clouds";
				cloudColor = g.CreateTransient("Clouds", cloudDesc);
				auto &clouds = g.AddPass("Clouds", NkPassType::NK_PassType_Post_Process);
				clouds.SetColor(0, cloudColor, NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 1.f});
				clouds.Execute([this, cloudColor, cloudW, cloudH](NkICommandBuffer *cmd) {
					mRender3D->TraceClouds(cmd, mRenderGraph->GetResourceTexture(cloudColor), cloudW, cloudH,
										   mRenderGraph->GetPassRenderPass("Clouds"));
				});
			}
			// ── La pluie (NkRain.h) : ce qui est à l'abri, vu d'en haut ───────
			mRainInGraph = has3D && mRender3D->RainPresent();
			if (has3D)
				mRender3D->BindRainShelter(mRainInGraph);
			if (mRainInGraph) {
				// La passe de rendu et ses barrières sont à NkRain, comme celles de l'atlas des ombres.
				g.AddPass("RainShelter", NkPassType::NK_PassType_Shadow)
					.SetAlwaysExecute(true)
					.Execute([this](NkICommandBuffer *cmd) { mRender3D->CastRainShelter(cmd); });
			}
			// La carte du soleil voilé, lue par tous les nuanceurs qui lisent une ombre portée (NkShadowAtlas.glsli).
			NkGraphResId cloudShadow = NK_INVALID_RES_ID;
			if (has3D && mCloudDivisor > 0u) {
				const NkTextureHandle map = mRender3D->AcquireCloudShadow();
				if (map.IsValid()) {
					// La taille se dit au graphe : sans elle, la passe garde celle de la fenêtre.
					const NkTextureDesc mapDesc = NkTextureDesc::RenderTarget(NkVolumetricClouds::kShadowSize,
																			  NkVolumetricClouds::kShadowSize,
																			  NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
					cloudShadow =
						g.ImportTexture("CloudShadow", map, NkResourceState::NK_ResourceState_Shader_Read, mapDesc);
					auto &veil = g.AddPass("CloudShadow", NkPassType::NK_PassType_Post_Process);
					// Chargée, pas effacée : la carte se refait par bandes.
					veil.SetColor(0, cloudShadow, NkLoadOp::NK_LoadOp_Load);
					veil.Execute([this](NkICommandBuffer *cmd) {
						mRender3D->CastCloudShadow(cmd, mRenderGraph->GetPassRenderPass("CloudShadow"));
					});
				}
			} else if (has3D) {
				mRender3D->ReleaseCloudShadow();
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
				if (shadowAtlas != NK_INVALID_RES_ID) // (19/12/2026) A2 : l'eclairage lit l'atlas
					lit.Reads(shadowAtlas);
				if (cloudShadow != NK_INVALID_RES_ID)
					lit.Reads(cloudShadow);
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
				if (shadowAtlas != NK_INVALID_RES_ID) // (19/12/2026) A2 : les transparents lisent l'atlas
					fwd.Reads(shadowAtlas);
				if (cloudColor != NK_INVALID_RES_ID)
					fwd.Reads(cloudColor);
				if (cloudShadow != NK_INVALID_RES_ID)
					fwd.Reads(cloudShadow);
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
					if (shadowAtlas != NK_INVALID_RES_ID) // (19/12/2026) A2 : la scene lit l'atlas
						geom.Reads(shadowAtlas);
					if (cloudColor != NK_INVALID_RES_ID)
						geom.Reads(cloudColor);
					if (cloudShadow != NK_INVALID_RES_ID)
						geom.Reads(cloudShadow);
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
					if (shadowAtlas != NK_INVALID_RES_ID) // (19/12/2026) A2 : la scene lit l'atlas
						geom.Reads(shadowAtlas);
					if (cloudColor != NK_INVALID_RES_ID)
						geom.Reads(cloudColor);
					if (cloudShadow != NK_INVALID_RES_ID)
						geom.Reads(cloudShadow);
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
								NkSsrStepAlternation();
								const NkVec4f parSsr1{(mSsrResolu && !sSsrOffByAlternation) ? 1.f : 0.f,
													  NkSsrSignY(mRender3D.Get()), // le signe du dorsal
													  NkSsrSettings(0), NkSsrSettings(1)};
								const NkVec4f parSsr2{0.05f, 0.f, 0.f, NkSsrSettings(2)};
								mRender3D->SetSsr(ssrTargets, mSsrPrevViewProj, parSsr1, parSsr2);
								mRender3D->SetSsrGeo(!mSsrMrt && !sSsrOffByAlternation);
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
								NkSsrStepAlternation();
								const NkVec4f parSsr1{(mSsrHasPrev && !sSsrOffByAlternation) ? 1.f : 0.f,
													  NkSsrSignY(mRender3D.Get()), // le signe du dorsal
													  NkSsrSettings(0), NkSsrSettings(1)};
								const NkVec4f parSsr2{0.05f, NkSsrSettings(5), projSsr[1][1] * 0.5f * (float32)RenderH(),
													  NkSsrSettings(2)};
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
			// avance son stockage, d'où HasInstancesToDraw, le critère même de la passe VFX) const char *envReactif
			// = env::GetEnvVar("NK_VFX_REACTIF"); const bool reactifPermis = !(envReactif && envReactif[0] == '0');
			// const bool reactiveMask =
			// 	reactifPermis && motionForTAA && hasVFX && mVFX->GetActiveParticleCount() > 0u;
			const bool reactiveMask =
				NkVfxReactiveAllowed() && motionForTAA && hasVFX && (mReactiveMaskSet || mVFX->HasInstancesToDraw());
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
						if (mRender3D && !sSsrOffByAlternation)
							mRender3D->FlushSsrGeo(cmd, mRenderGraph->GetPassRenderPass("SsrGeo"));
					});
				}
				auto &sp = g.AddPass("SsrPrep", NkPassType::NK_PassType_Post_Process);
				sp.Reads(hdrSsr);
				sp.Reads(profSsr);
				sp.SetColor(0, ssrIds[0], NkLoadOp::NK_LoadOp_Clear, {0.f, 0.f, 0.f, 60000.f});
				sp.Execute([this, hdrSsr, profSsr](NkICommandBuffer *cmd) {
					if (!mRender3D || sSsrOffByAlternation)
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
						if (!sSsrOffByAlternation)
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
						if (!mRender3D || sSsrOffByAlternation || !mSsrHasPrev)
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
						if (!mRender3D || sSsrOffByAlternation || !mSsrHasPrev) {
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

			// ── La pluie : par-dessus les transparents, avant l'exposition ────
			if (mRainInGraph && hasPP) {
				g.AddPass("Rain", NkPassType::NK_PassType_Transparent)
					.Reads(mainDepth)
					.SetColor(0, mainColor, NkLoadOp::NK_LoadOp_Load)
					.Execute([this, mainDepth](NkICommandBuffer *cmd) {
						mRender3D->DrawRain(cmd, mRenderGraph->GetResourceTexture(mainDepth), RenderW(), RenderH(),
											mRenderGraph->GetPassRenderPass("Rain"));
					});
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
						// la matrice REELLEMENT utilisee par le rendu (clipZ01 +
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
					const int level = i; // (09/12/2026) le halo du traceur : l'eparpillement par niveau
					up.Execute([this, src, srcW, srcH, level](NkICommandBuffer *cmd) {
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
								radiusTr > 0.f ? NkTracerBloomScatter(level, radiusTr, RenderW(), RenderH())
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
			// OpenGL. Le tonemap RETOURNE l'image en Y (yFlipUV) : la cible finale est
			// donc en repere haut-bas alors que la scene et `mainDepth` sont en repere
			// bas-haut. Resultat constate en capture : overlays dessines a l'envers
			// (gizmo tete-beche, lignes de sol convergeant vers le bas). Et meme en
			// corrigeant le signe en Y, la PROFONDEUR de la scene resterait dans
			// l'autre repere : la cage depth-testee serait occultee au mauvais endroit.
			// Ici, meme cible et meme profondeur que la geometrie : rien de tout cela.
			//
			// LIMITE ASSUMEE : les overlays traversent encore tonemap / TAA / FXAA,
			// donc leurs couleurs sont legerement comprimees par ACES. Le HALO : la
			// gene signalee : disparait ; la teinte exacte demanderait soit un drapeau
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
				// TAA (Phase L) : ALTERNATIVE au FXAA, pas un cumul, enchainer les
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
				// render pass : meme modele que la passe d'ombres. Reads(mainColor)
				// reste necessaire pour que le RG insere la barriere
				// COLOR_ATTACHMENT -> SHADER_READ sur le HDR avant l'echantillonnage.
				// ── LE JETON D'ORDRE, ET POURQUOI IL EXISTE ──────────────────────
				// Le tonemap CONSOMME ce que l'auto-exposition PRODUIT (la cible 1x1,
				// binding 4). Cette dependance est REELLE et le graphe ne la voyait
				// pas : la cible est hors-graph, donc aucune passe ne declarait
				// dependre d'AutoExposure.
				//
				// L'ordre etait pourtant correct : par la rencontre de TROIS
				// proprietes independantes, verifiees le 15/08 : (1) le tri de Kahn
				// a une file STABLE (FIFO sur l'index de declaration) ; (2) les
				// lectures d'AutoExposure sont un SOUS-ENSEMBLE de celles du
				// tonemap, donc elle est prete au plus tot ; (3) elle est declaree
				// avant lui. Qu'UNE seule de ces trois change : un Reads ajoute au
				// tonemap, une passe deplacee : et l'ordre s'inverse EN SILENCE :
				// le tonemap exposerait alors avec la mesure de la frame
				// precedente, ce qui ne se voit pas en regime etabli et saute aux
				// yeux sur une transition.
				//
				// Un jeton 1x1 rend l'invariant EXPLICITE : ce qui etait une
				// coincidence structurelle devient une arete du graphe. Cout : un
				// pixel. Il ne transporte aucune donnee : seulement l'ordre.
				NkGraphResId aeOrderTok = NK_INVALID_RES_ID;
				if (mPostProcess && mPostProcess->IsAutoExposureEnabled()) {
					aeOrderTok = g.CreateTransient(
						"AutoExposureOrder", NkTextureDesc::RenderTarget(1, 1, NkGPUFormat::NK_GPUFormat_R8_Unorm));
					auto &ae = g.AddPass("AutoExposure", NkPassType::NK_PassType_Post_Process);
					ae.Reads(mainColor);
					// Ecriture DECLAREE mais jamais faite : le jeton n'est pas un
					// attachement de cette passe (elle rend hors-graph). C'est
					// exactement ce qu'on veut : une arete de dependance, pas un
					// transfert.
					ae.WritesStorage(aeOrderTok);
					// LA MESURE PORTE SUR CE QUI SERA AFFICHE : le tonemap compose
					// scene + halo, donc la mesure doit lire les deux. En ne voyant
					// que la scene, elle s'ouvrait face a une source eblouissante
					// posee dans un decor sombre : puis amplifiait le halo qu'elle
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
				// la passe precedente. Declare uniquement quand l'auto tourne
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
				NkGraphResId hdrColorId = mainColor; // capturé par valeur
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
				// ToneLDR n'etait jamais rendu lisible : `Reads(id)` seul ne suffit pas.
				// Preuve d'alors : en forcant le fragment shader a une couleur
				// constante, l'ecran devenait integralement rouge (le draw et le blit
				// marchaient, seul l'echantillonnage echouait). La passe AutoExposure
				// s'en sort de la meme position parce que PostProcess relit mainColor
				// juste apres AVEC un attachement, et declenche la transition pour elle.
				//
				// Correctif : les deux moities de l'historique deviennent des transients
				// du graph (ils PERSISTENT entre frames : le graph n'est reset qu'au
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
				// masquant le defaut en le ramenant au minimum local : l'image avait
				// l'air correcte a 1,2 % pres alors qu'aucune accumulation n'avait lieu.
				// Ici chaque passe a une cible fixe et s'execute a chaque frame :
				//   TAA         : ToneLDR + historique -> TAAOut
				//   TAA_Store   : TAAOut -> historique (pour la frame suivante)
				//   TAA_Present : TAAOut -> ecran
				// Cout : une copie plein ecran par frame (~0,1 ms en 1080p), en echange
				// d'un comportement qui ne depend plus de la facon dont chaque backend
				// honore un loadOp LOAD sur une passe qui ne dessine rien.
				// Contournement ECARTE : ajouter Reads(toneTexId) sur TAA_Present, la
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
						// ecrit l'historique, que seule la passe TAA lit : le tri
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
							// echoue" : les deux se manifestent par un historique noir.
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
							const float32 sharpness = mUpscaleActive ? NkUpscaleSharpness() : 0.f;
							if (sharpness <= 0.f || sPresentHist ||
								!mPostProcess->RunSharpenInPass(
									cmd, res, blitTarget, mRenderGraph->GetPassRenderPass("TAA_Present"), sharpness))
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
						static int sToneFrame = -1;
						if (sToneFrame < 0) {
							const char *tv = std::getenv("NK_AGENT_TONELDR_TRAME");
							sToneFrame = tv ? std::atoi(tv) : 0;
						}
						// ⚠️ On compte les EXECUTIONS DE CETTE PASSE, pas mFrameCounter : celui-ci
						// s'incremente dans EndFrame, que le modeleur n'atteint jamais -- avec lui
						// la porte ne s'ouvrait jamais (mesure : 0 PNG a la trame 60).
						static int sTonePasses = 0;
						++sTonePasses;
						if (ldr.IsValid() && !mDbgToneDone && !mDbgTonePending && sTonePasses >= sToneFrame &&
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
			// est enregistré (SetUIOverlayCallback : ex. NKUI de l'éditeur Nogee) ;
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
	} // namespace renderer
} // namespace nkentseu