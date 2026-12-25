// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Projet 3D écrit DEPUIS ZÉRO par un apprenant, avec le seul kit R3D (le workflow build-kits-mac le
// construit comme le dit le LISEZMOI du kit). Un sol gris et un cube ROUGE, dessinés par NKRenderer dans
// une cible hors écran, montrée dans la fenêtre ; la dernière image de la cible est écrite en PNG.
//
// Le critère du workflow (critere_image.py rouge) cherche le cube rouge dans la capture. Sa contre-épreuve
// retire la ligne marquée CUBE_ROUGE (l'apprenant qui oublie de soumettre son cube) : le critère doit manquer.
//
// Arguments : --images N (120 par défaut) : s'arrête seul après N images ; --capture chemin.png ;
//             --cachee : la fenêtre ne se montre pas (essai sur un poste où personne ne doit la voir).
// =============================================================================

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "MonProjet3DDepuisZero"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

int nkmain(const NkEntryState &state) {
	uint64 imagesMax = 120;
	NkString capture;
	bool cachee = false;
	for (usize i = 0; i < state.args.Size(); ++i) {
		uint64 n = 0;
		if (state.args[i] == "--cachee") cachee = true;
		if (i + 1 >= state.args.Size()) continue;
		if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n) && n > 0) imagesMax = n;
		if (state.args[i] == "--capture") capture = state.args[i + 1];
	}

	NkWindowConfig cfg;
	cfg.title = "Mon projet 3D";
	cfg.width = 640;
	cfg.height = 400;
	cfg.centered = true;
	cfg.vsync = true;
	cfg.visible = !cachee;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[3D depuis zero] la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[3D depuis zero] aucune API graphique disponible\n");
		return 1;
	}
	logger.Infof("[3D depuis zero] API graphique : %s\n", NkGraphicsApiName(devInit.api));

	NkRenderer *ecran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (ecran == nullptr || !ecran->Initialize()) {
		logger.Errorf("[3D depuis zero] le renderer d'ecran n'a pas pu s'initialiser\n");
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	NkOffscreenDesc od;
	od.width = devInit.width;
	od.height = devInit.height;
	od.hasDepth = true;
	od.hdr = false;
	od.colorFmt = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
	od.readable = true;
	od.readback = true;
	od.name = "MonProjet3D_Cible";
	NkOffscreenTarget *cible = ecran->CreateOffscreen(od);
	NkRendererConfig cfgScene = NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgScene.Disable(NK_SubsystemFlags_Render_2D);
	cfgScene.Disable(NK_SubsystemFlags_Text);
	cfgScene.Disable(NK_SubsystemFlags_Overlay);
	cfgScene.Enable(NK_SubsystemFlags_Offscreen);
	NkRenderer *scene = (cible != nullptr) ? NkRenderer::Create(device, cfgScene) : nullptr;
	if (scene == nullptr || !scene->Initialize()) {
		logger.Errorf("[3D depuis zero] la cible ou le renderer de la scene a ete refuse\n");
		NkRenderer::Destroy(ecran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}
	scene->SetFinalColorTarget(ecran->GetTextures()->GetRHIHandle(cible->GetColorResult()));

	uint64 image = 0;
	bool capturee = false;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		if (!tourne) break;

		if (ecran->BeginFrame()) {
			NkICommandBuffer *cmd = ecran->GetCmd();
			NkRender3D *r3d = scene->GetRender3D();
			scene->FlushGraphRebuilds();
			r3d->ResetFrame();
			if (auto *mc = scene->GetMaterialCollection()) mc->Upload();

			NkCamera3DData cd;
			cd.position = { 0.f, 1.4f, 3.2f };
			cd.target = { 0.f, 0.5f, 0.f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 55.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 100.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.35f);
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_LightType_Directional;
			soleil.direction = { -0.4f, -1.f, -0.5f };
			soleil.color = { 1.f, 1.f, 1.f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			NkMeshSystem *maillages = scene->GetMeshSystem();
			NkDrawCall3D sol;
			sol.mesh = maillages->GetPlane();
			sol.transform = NkMat4f::Scale({ 6.f, 1.f, 6.f });
			sol.aabb = { { -3.f, 0.f, -3.f }, { 3.f, 0.f, 3.f } };
			sol.castShadow = false;
			sol.tint = { 0.40f, 0.40f, 0.40f };
			sol.metallic = 0.f;
			sol.roughness = 1.f;
			r3d->Submit(sol);
			NkDrawCall3D cube;
			cube.mesh = maillages->GetCube();
			cube.transform = NkMat4f::Translate({ 0.f, 0.5f, 0.f }) * NkMat4f::Scale({ 1.2f, 1.f, 1.2f });
			cube.aabb = { { -0.6f, 0.f, -0.6f }, { 0.6f, 1.f, 0.6f } };
			cube.tint = { 0.90f, 0.08f, 0.06f };
			cube.metallic = 0.f;
			cube.roughness = 0.5f;
			r3d->Submit(cube); // CUBE_ROUGE

			if (auto *graphe = scene->GetRenderGraph()) graphe->Execute(cmd);
			if (auto *r2d = ecran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(), { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height });
			}
			ecran->Present();
			ecran->EndFrame();
		}
		++image;
		if (image >= imagesMax) {
			if (!capture.Empty()) {
				capturee = cible->Capture(capture.CStr());
				logger.Infof("[3D depuis zero] capture -> %s (%s)\n", capture.CStr(), capturee ? "ok" : "echec");
			}
			tourne = false;
		}
	}

	logger.Infof("[3D depuis zero] %llu images\n", (unsigned long long)image);
	NkRenderer::Destroy(scene);
	NkRenderer::Destroy(ecran);
	NkDeviceFactory::Destroy(device);
	return (capture.Empty() || capturee) ? 0 : 4;
}
