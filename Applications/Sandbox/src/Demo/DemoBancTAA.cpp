// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file DemoBancTAA.cpp
 * @brief (17/11/2026, temps-reel-realiste) LE BANC DU TAA : `renderdemo --demo=BancTAA`.
 * @details POURQUOI UN BANC A LUI. Un anticrenelage temporel se juge sur une SUITE d'images, pas sur une : la
 *          stabilite camera immobile, le papillotement en mouvement, la traine d'un objet qui bouge. Le mode realiste
 *          de NKCraft ne capture qu'une image par vue ; ici chaque image est capturee, et la pose de la camera est une
 *          fonction du NUMERO d'image (pas de la montre) : deux courses avec deux anticrenelages, ou une course a 4x la
 *          taille (la reference suréchantillonnee), voient EXACTEMENT les memes poses.
 *
 *          LA SCENE : ce qui crenele. Deux palissades de barreaux (2 px puis sous le pixel), deux lisses presque
 *          horizontales, des marches, une sphere metallique lisse (reflet du soleil sous le pixel), une boite vernie
 *          tournee, trois fils fins CONTRE LE CIEL (la silhouette sur le ciel, que l'ancien TAA laissait sans
 *          historique), et une boite rouge qui GLISSE (vecteurs de mouvement, traine). Soleil avec ombres, ciel Hosek,
 *          IBL du ciel. Ni SSAO, ni bloom, ni exposition automatique (ils ont leur propre bruit, ou dependent de la
 *          taille) : le banc mesure l'anticrenelage, rien d'autre.
 *
 *          LA CAMERA : immobile jusqu'a l'image 47, puis translation laterale de 1 cm par image (~1,2 pixel en 960x540
 *          a 7 m) ; la boite rouge glisse de 2 cm par image a partir de la 48e.
 *
 *          LE CONTRAT D'ENVIRONNEMENT (avec NK_MAXFRAMES, NK_WIN_W, NK_WIN_H, NK_FENETRE_CACHEE de main.cpp) :
 *            NK_BANC_AA          aucun | fxaa | taa (defaut taa) : l'anticrenelage de la config (DemoBancTAA_Config)
 *            NK_BANC_TAA_SORTIE  prefixe des captures (defaut « banc_taa ») -> <prefixe>_<image sur 3 chiffres>.png
 *            NK_BANC_TAA_DEBUT   premiere image capturee (defaut 36) ; NK_BANC_TAA_FIN : derniere (defaut 111)
 *            NK_BANC_TAA_CHRONO  <n> : aucune capture ; temps moyen par image des images 61 a 60+n (journal « TEMPS »)
 *            NK_BANC_TAA_W, _H   taille de RENDU (SetRenderSizeOverride + cible de cette taille) ; defaut : la fenetre
 *            NK_BANC_TAA_LUMIERE <image> : le soleil passe de 3 a 3,9 a cette image (le retard de l'historique)
 *            NK_BANC_TAA_CAMFIXE 1 : la camera ne bouge jamais, la boite glisse seule des la 48e image (le fantome)
 *            NK_BANC_TAA_VERTICAL 1 : (18/11/2026) la camera MONTE de 1 cm par image au lieu de glisser (le signe Y des
 * vecteurs) NK_BANC_EXPO_LOCALE <force> : (18/11/2026, trr7) l'exposition AUTOMATIQUE allumee et l'exposition locale a
 * cette force (0 : eteinte) : le chrono de son cout en vraie taille (avec NK_BANC_TAA_W/H et _CHRONO)
 *            NK_BANC_TAA_VARIANTES <bits> : (02/12/2026, trr21) les variantes du TAA posees par la CONFIGURATION
 *                                 (NkPostConfig::taaVariants) ; NK_TAA_VARIANTE, la variable de mesure, l'emporte
 *          La version du TAA (v2 ou v1) vient du moteur : NK_TAA_V1=1 (NkTAAVersion.h), la contre-epreuve.
 *          Le depouillement : Tests\temps_reel_realiste\outils\banc_taa.py.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "DemoCommon.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/PostProcess/NkPostProcessStack.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace demo {

		namespace {
			constexpr uint32 kImmobileJusqua = 47u; ///< la derniere image ou la camera est immobile

			// un entier positif lu dans l'environnement (chiffres seuls), sinon le defaut
			uint32 BancEntier(const char *nom, uint32 defaut) {
				const char *v = ::nkentseu::env::GetEnvVar(nom);
				if (!v || !v[0])
					return defaut;
				uint32 n = 0;
				for (const char *p = v; *p; ++p) {
					if (*p < '0' || *p > '9')
						return defaut;
					n = n * 10u + (uint32)(*p - '0');
				}
				return n;
			}

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *b && *a == *b) {
					++a;
					++b;
				}
				return *a == 0 && *b == 0;
			}

			struct BancTAAState {
					renderer::NkOffscreenTarget cible;
					bool cibleInit = false;
					bool cibleOk = false;
					uint32 debut = 36u, fin = 111u;
					char prefixe[400] = {0};
					uint32 captures = 0, echecs = 0;
					bool journalFait = false;
					// NK_BANC_TAA_CHRONO=<n> : AUCUNE capture (la relecture et le PNG domineraient) ; temps moyen par
					// image (montre murale, vsync coupee par la config) des images 60 a 60+n, camera en mouvement
					// la TAILLE DE RENDU (NK_BANC_TAA_W / _H) : la fenetre est bornee par l'ecran (3840x2160 demande ->
					// 3840x1421 obtenu le 17/11, cadrage different) ; la reference se rend donc par
					// SetRenderSizeOverride dans une cible de cette taille, la fenetre n'y est pour rien
					uint32 rw = 0, rh = 0;
					uint32 lumiere = 0;	 ///< NK_BANC_TAA_LUMIERE : l'image ou le soleil change (0 = jamais)
					uint32 camFixe = 0;	 ///< NK_BANC_TAA_CAMFIXE=1 : la camera ne bouge jamais, la boite glisse seule
					uint32 vertical = 0; ///< NK_BANC_TAA_VERTICAL=1 (18/11/2026) : la camera monte de 1 cm par image au
										 ///< lieu de glisser
					bool surtaille = false;
					uint32 chrono = 0, nChrono = 0, nGpu = 0;
					float64 sommeMs = 0.0, maxMs = 0.0, sommeGpu = 0.0; // GPU : horodatages du moteur (OpenGL seul)
					NkElapsedTime tPrec{};
			};

			NkAABB Boite(const NkVec3f &c, const NkVec3f &demi) {
				NkAABB b;
				b.min = {c.x - demi.x, c.y - demi.y, c.z - demi.z};
				b.max = {c.x + demi.x, c.y + demi.y, c.z + demi.z};
				return b;
			}

			// un pave : centre, tailles, rotation autour de Y (degres), matiere
			void Pave(NkRender3D *r3d, NkMeshHandle cube, const NkVec3f &c, const NkVec3f &t, float32 rotYDeg,
					  const NkVec3f &teinte, float32 rug, float32 metal) {
				NkDrawCall3D dc;
				dc.mesh = cube;
				dc.transform = NkMat4f::Translate(c) *
							   NkMat4f::RotationY(NkAngle::FromRad(math::NkRadiansFromDegrees(rotYDeg))) *
							   NkMat4f::Scale(t);
				const float32 r = 0.5f * (t.x + t.y + t.z); // borne large, rotation comprise
				dc.aabb = Boite(c, {r, r, r});
				dc.tint = teinte;
				dc.alpha = 1.f;
				dc.roughness = rug;
				dc.metallic = metal;
				dc.castShadow = true;
				dc.receiveShadow = true;
				r3d->Submit(dc);
			}
		} // namespace

		// la config de MESURE (appelee par BuildConfig, main.cpp) : ForGame, une cascade, sans SSAO, bloom ni
		// exposition automatique ; l'anticrenelage selon NK_BANC_AA
		NkRendererConfig DemoBancTAA_Config(NkGraphicsApi api, uint32 w, uint32 h) {
			NkRendererConfig c = NkRendererConfig::ForGame(api, w, h);
			c.shadow.cascadeCount = 1;
			c.postProcess.ssao = false;
			c.postProcess.bloom = false;
			c.postProcess.autoExposureStrength = 0.f;
			c.ibl.drawSkybox = true;
			const char *aa = ::nkentseu::env::GetEnvVar("NK_BANC_AA");
			c.postProcess.taa = !(aa && aa[0]) || Egal(aa, "taa");
			c.postProcess.fxaa = Egal(aa, "fxaa");
			// (02/12/2026, trr21) NK_BANC_TAA_VARIANTES <bits> : les variantes posees par la CONFIGURATION
			// (NkPostConfig::taaVariants, la demande D1 du rendu de Noge) : le banc de la configuration contre
			// NK_TAA_VARIANTE
			const uint32 variantes = BancEntier("NK_BANC_TAA_VARIANTES", 0xFFFFFFFFu);
			if (variantes != 0xFFFFFFFFu)
				c.postProcess.taaVariants = (int32)variantes;
			const char *el = ::nkentseu::env::GetEnvVar("NK_BANC_EXPO_LOCALE");
			if (el && el[0])
				c.postProcess.autoExposureStrength = 1.f; // (trr7) l'exposition locale exige l'automatique
			c.vsync = false;
			return c;
		}

		bool DemoBancTAA_Init(DemoCtx &ctx) {
			auto *st = new BancTAAState();
			ctx.userData = st;
			st->debut = BancEntier("NK_BANC_TAA_DEBUT", 36u);
			st->fin = BancEntier("NK_BANC_TAA_FIN", 111u);
			st->lumiere = BancEntier("NK_BANC_TAA_LUMIERE", 0u);
			st->camFixe = BancEntier("NK_BANC_TAA_CAMFIXE", 0u);
			st->vertical = BancEntier("NK_BANC_TAA_VERTICAL", 0u);
			st->rw = BancEntier("NK_BANC_TAA_W", 0u);
			st->rh = BancEntier("NK_BANC_TAA_H", 0u);
			st->surtaille = st->rw >= 64u && st->rh >= 64u;
			if (!st->surtaille) {
				st->rw = ctx.width;
				st->rh = ctx.height;
			}
			st->chrono = BancEntier("NK_BANC_TAA_CHRONO", 0u);
			if (st->chrono > 0u) { // pas de capture : le chrono mesure le rendu, pas l'ecriture des PNG
				st->debut = 1u;
				st->fin = 0u;
			}
			const char *s = ::nkentseu::env::GetEnvVar("NK_BANC_TAA_SORTIE");
			NkSnprintf(st->prefixe, sizeof(st->prefixe), "%s", (s && s[0]) ? s : "banc_taa");
			const char *aa = ::nkentseu::env::GetEnvVar("NK_BANC_AA");
			const char *v1 = ::nkentseu::env::GetEnvVar("NK_TAA_V1");
			logger.Infof("[BancTAA] anticrenelage %s%s, %ux%u, captures %u a %u -> %s_###.png\n",
						 (aa && aa[0]) ? aa : "taa", (v1 && v1[0] == '1') ? " (TAA v1 : NK_TAA_V1=1)" : "", ctx.width,
						 ctx.height, st->debut, st->fin, st->prefixe);
			return true;
		}

		void DemoBancTAA_Frame(DemoCtx &ctx, float32 /*dt*/) {
			auto *st = (BancTAAState *)ctx.userData;
			if (!st || !ctx.renderer)
				return;
			// la cible de capture : la sortie finale y est redirigee une fois pour toutes (meme chemin que
			// NK_CAPTURE de main.cpp : SetFinalColorTarget + relecture)
			if (!st->cibleInit) {
				st->cibleInit = true;
				// le chrono sans vsync : avec, les quatre anticrenelages sortaient a 6,944 ms (144 Hz) -- la montre
				// mesurait l'ecran, pas le rendu (17/11, la config `vsync = false` ne suffisait pas)
				if (st->chrono > 0u)
					ctx.renderer->SetVSync(false);
				if (const char *el = ::nkentseu::env::GetEnvVar("NK_BANC_EXPO_LOCALE")) {
					if (el[0] && ctx.renderer->GetPostProcess()) {
						float32 f = 0.f;
						(void)::nkentseu::string::NkParseFloat(NkStringView(el), f);
						ctx.renderer->GetPostProcess()->SetExpositionLocaleForce(f);
						logger.Infof("[BancTAA] exposition automatique ; exposition locale, force %.2f\n", (double)f);
					}
				}
				if (st->surtaille) {
					ctx.renderer->SetRenderSizeOverride(st->rw, st->rh);
					logger.Infof("[BancTAA] taille de rendu %ux%u (fenetre %ux%u)\n", st->rw, st->rh, ctx.width,
								 ctx.height);
				}
				renderer::NkOffscreenDesc od;
				od.width = st->rw;
				od.height = st->rh;
				od.hasDepth = false;
				od.colorFmt = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
				od.readback = true;
				od.name = "BancTAA";
				st->cibleOk = st->cible.Init(ctx.renderer->GetDevice(), ctx.renderer->GetTextures(), od);
				if (st->cibleOk)
					ctx.renderer->SetFinalColorTarget(
						ctx.renderer->GetTextures()->GetRHIHandle(st->cible.GetColorResult()));
				else
					logger.Errorf("[BancTAA] REFUS : cible hors ecran refusee, aucune capture\n");
			}
			if (!ctx.renderer->BeginFrame())
				return;
			auto *r3d = ctx.renderer->GetRender3D();
			auto *meshSys = ctx.renderer->GetMeshSystem();
			if (!r3d || !meshSys) {
				ctx.renderer->Present();
				ctx.renderer->EndFrame();
				return;
			}
			const uint32 f = ctx.frame;
			const float32 pas = f > kImmobileJusqua ? (float32)(f - kImmobileJusqua) : 0.f;
			const float32 pasPrec = f > kImmobileJusqua + 1u ? (float32)(f - 1u - kImmobileJusqua) : 0.f;

			// NK_BANC_TAA_CAMFIXE=1 : la camera reste immobile, seule la boite glisse -- le temoin du FANTOME (la
			// traine qu'un historique garde laisse derriere un objet qui bouge devant un fond immobile)
			const float32 pasCam = st->camFixe ? 0.f : pas;
			NkCamera3DData cd;
			const float32 pasX = st->vertical ? 0.f : 0.01f * pasCam;
			const float32 pasY = st->vertical ? 0.01f * pasCam : 0.f;
			cd.position = {pasX, 1.6f + pasY, 6.f};
			cd.target = {pasX, 0.8f + pasY, 0.f};
			cd.up = {0.f, 1.f, 0.f};
			cd.fovY = 50.f;
			cd.aspect = (float32)st->rw / (float32)st->rh;
			cd.nearPlane = 0.05f;
			cd.farPlane = 300.f;
			NkCamera3D cam(cd);
			NkSceneContext sctx;
			sctx.camera = cam;
			sctx.time = 0.f;
			const NkVec3f dirSoleil = {-0.42f, -0.72f, -0.55f};
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_LightType_Directional;
			soleil.direction = dirSoleil;
			soleil.color = {1.f, 0.96f, 0.90f};
			// NK_BANC_TAA_LUMIERE=<image> : le soleil passe de 3 a 3,9 a cette image (camera immobile) -- le temoin du
			// RETARD d'un historique garde trop longtemps (l'anti-fantome dynamique du TAA v2 garde l'historique des
			// pixels « calmes » : un changement de lumiere doit le relancer)
			soleil.intensity = (st->lumiere > 0u && f >= st->lumiere) ? 3.9f : 3.f;
			soleil.castShadow = true;
			sctx.lights.PushBack(soleil);
			NkSkyParams ciel;
			ciel.model = NkSkyModel::NK_SkyModel_Hosek;
			ciel.sunDirection = dirSoleil;
			ciel.turbidity = 2.5f;
			ciel.sunDisc = true;
			ciel.sunIntensity = 1.f;
			ciel.clouds = false;
			ciel.starIntensity = 0.f;
			r3d->SetSkyParams(ciel);
			r3d->SetIBLUseEnv(true);
			r3d->SetSkyboxEnabled(true);
			r3d->BeginScene(sctx);

			const NkMeshHandle cube = meshSys->GetCube();
			// le sol
			{
				NkDrawCall3D sol;
				sol.mesh = meshSys->GetPlane();
				sol.transform = NkMat4f::Scale({15.f, 1.f, 15.f});
				sol.aabb = {{-15.f, -0.01f, -15.f}, {15.f, 0.01f, 15.f}};
				sol.tint = {0.55f, 0.53f, 0.50f};
				sol.roughness = 0.8f;
				sol.metallic = 0.f;
				sol.castShadow = false;
				sol.receiveShadow = true;
				r3d->Submit(sol);
			}
			// la palissade proche (barreaux de 2,5 cm : ~2 pixels) et la lointaine (2 cm a 12 m : sous le pixel)
			for (int32 i = 0; i < 40; ++i)
				Pave(r3d, cube, {-3.9f + 0.2f * (float32)i, 0.7f, -1.f}, {0.025f, 1.4f, 0.025f}, 0.f,
					 {0.85f, 0.85f, 0.82f}, 0.6f, 0.f);
			for (int32 i = 0; i < 60; ++i)
				Pave(r3d, cube, {-6.f + 0.2f * (float32)i, 0.9f, -6.f}, {0.02f, 1.8f, 0.02f}, 0.f,
					 {0.15f, 0.15f, 0.16f}, 0.5f, 0.f);
			// deux lisses presque horizontales (penchees de 2 degres : l'escalier de pixels le plus long)
			for (int32 k = 0; k < 2; ++k) {
				NkDrawCall3D dc;
				dc.mesh = cube;
				const NkVec3f c = {0.f, 0.4f + 0.8f * (float32)k, -0.95f};
				dc.transform = NkMat4f::Translate(c) *
							   NkMat4f::RotationZ(NkAngle::FromRad(math::NkRadiansFromDegrees(2.f))) *
							   NkMat4f::Scale({8.f, 0.02f, 0.02f});
				dc.aabb = Boite(c, {4.1f, 0.2f, 0.05f});
				dc.tint = {0.9f, 0.88f, 0.8f};
				dc.roughness = 0.5f;
				r3d->Submit(dc);
			}
			// des marches
			for (int32 i = 0; i < 10; ++i)
				Pave(r3d, cube, {2.6f, 0.075f + 0.15f * (float32)i, 1.2f - 0.3f * (float32)i}, {1.2f, 0.15f, 0.3f}, 0.f,
					 {0.7f, 0.66f, 0.6f}, 0.7f, 0.f);
			// la sphere metallique lisse : un reflet de soleil plus petit qu'un pixel
			{
				NkDrawCall3D sp;
				sp.mesh = meshSys->GetSphere(48, 48);
				sp.transform = NkMat4f::Translate({-2.f, 0.6f, 1.f}) * NkMat4f::Scale({1.2f, 1.2f, 1.2f});
				sp.aabb = Boite({-2.f, 0.6f, 1.f}, {1.2f, 1.2f, 1.2f});
				sp.tint = {0.95f, 0.93f, 0.88f};
				sp.roughness = 0.12f;
				sp.metallic = 1.f;
				r3d->Submit(sp);
			}
			// une boite vernie tournee
			Pave(r3d, cube, {0.9f, 0.4f, 1.4f}, {0.8f, 0.8f, 0.8f}, 30.f, {0.08f, 0.09f, 0.1f}, 0.25f, 0.f);
			// trois fils contre le ciel
			for (int32 k = 0; k < 3; ++k) {
				NkDrawCall3D dc;
				dc.mesh = cube;
				const NkVec3f c = {0.f, 3.0f + 0.35f * (float32)k, -4.f};
				dc.transform =
					NkMat4f::Translate(c) *
					NkMat4f::RotationZ(NkAngle::FromRad(math::NkRadiansFromDegrees(3.f + 2.f * (float32)k))) *
					NkMat4f::Scale({12.f, 0.015f, 0.015f});
				dc.aabb = Boite(c, {6.1f, 0.7f, 0.05f});
				dc.tint = {0.05f, 0.05f, 0.05f};
				dc.roughness = 0.6f;
				r3d->Submit(dc);
			}
			// la boite rouge qui glisse (2 cm par image) : sa pose precedente part avec elle (vecteurs de mouvement)
			{
				NkDrawCall3D dc;
				dc.mesh = cube;
				const NkVec3f c = {-3.f + 0.02f * pas, 0.35f, 2.4f};
				const NkVec3f cp = {-3.f + 0.02f * pasPrec, 0.35f, 2.4f};
				dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale({0.5f, 0.7f, 0.5f});
				dc.prevTransform = NkMat4f::Translate(cp) * NkMat4f::Scale({0.5f, 0.7f, 0.5f});
				dc.hasPrevTransform = true;
				dc.aabb = Boite(c, {0.5f, 0.5f, 0.5f});
				dc.tint = {0.65f, 0.12f, 0.08f};
				dc.roughness = 0.45f;
				r3d->Submit(dc);
			}

			ctx.renderer->Present();
			ctx.renderer->EndFrame();

			if (st->chrono > 0u) {
				const NkElapsedTime t = NkChrono::Now();
				if (f > 60u && f <= 60u + st->chrono) {
					const float64 ms = (t - st->tPrec).ToMilliseconds();
					st->sommeMs += ms;
					if (ms > st->maxMs)
						st->maxMs = ms;
					++st->nChrono;
					const NkRendererStats &stats = ctx.renderer->GetStats();
					if (stats.gpuTimeValid) {
						st->sommeGpu += (float64)stats.gpuTimeMs;
						++st->nGpu;
					}
					if (f == 60u + st->chrono) {
						logger.Infof("[BancTAA] TEMPS %.3f ms par image en moyenne (max %.3f) sur %u images, %ux%u\n",
									 st->sommeMs / (float64)st->nChrono, st->maxMs, st->nChrono, st->rw, st->rh);
						if (st->nGpu > 0u)
							logger.Infof("[BancTAA] GPU %.3f ms par image en moyenne sur %u images\n",
										 st->sommeGpu / (float64)st->nGpu, st->nGpu);
						else
							logger.Infof("[BancTAA] GPU n/d (aucun horodatage sur ce dorsal)\n");
					}
				}
				st->tPrec = t;
			}
			if (st->cibleOk && f >= st->debut && f <= st->fin) {
				if (ctx.device)
					ctx.device->WaitIdle();
				char chemin[460];
				NkSnprintf(chemin, sizeof(chemin), "%s_%03u.png", st->prefixe, f);
				if (st->cible.Capture(chemin))
					++st->captures;
				else
					++st->echecs;
				if (f == st->fin)
					logger.Infof("[BancTAA] FIN : %u capture(s), %u echec(s)\n", st->captures, st->echecs);
			}
			if (!st->journalFait) {
				st->journalFait = true;
				logger.Infof("[BancTAA] premiere image rendue (image %u)\n", f);
			}
		}

		void DemoBancTAA_Shutdown(DemoCtx &ctx) {
			auto *st = (BancTAAState *)ctx.userData;
			if (!st)
				return;
			if (st->cibleOk && ctx.renderer)
				ctx.renderer->SetFinalColorTarget(NkTextureHandle{});
			st->cible.Shutdown();
			delete st;
			ctx.userData = nullptr;
		}

	} // namespace demo
} // namespace nkentseu
