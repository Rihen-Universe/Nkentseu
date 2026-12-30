/**
 * @file main.cpp
 * @brief MonProjetR3D : le plus petit programme 3D construit avec le kit R3D (version {VERSION}).
 * @details Une fenêtre, un sol, un cube et une sphère, éclairés par un soleil. Deux
 *          renderers, comme dans le cours (Cours-NKRHI-NKRenderer, « Ma salle ») :
 *            - rEcran POSSÈDE l'image de la fenêtre (BeginFrame, Present, EndFrame) et ne
 *              dessine que du 2D ;
 *            - rScene dessine la 3D dans une cible hors écran, que rEcran affiche.
 *
 *          Arguments (facultatifs) :
 *            --images N            s'arrête seul après N images (0 = jamais, par défaut) ;
 *            --capture image.png   enregistre la cible 3D en PNG à la dernière image.
 *
 *          Variables d'environnement utiles (voir le LISEZMOI du kit) :
 *            NK_GFX_BACKEND=vulkan|opengl|dx11|dx12   l'API essayée en premier ;
 *            NK_GPU=nvidia|amd|intel|dediee|integree|0|1   la carte graphique.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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

static void ConfigureAppData(NkAppData &d) {
	d.appName = "MonProjetR3D";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// Un objet de la scène : un maillage, une position, une taille, une teinte.
	void Objet(NkRender3D *r3d, NkMeshHandle maillage, const NkVec3f &centre, const NkVec3f &taille,
			   const NkVec3f &teinte, float32 rugosite) {
		NkDrawCall3D dc;
		dc.mesh = maillage;
		dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
		dc.aabb = {{centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f},
				   {centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f}};
		dc.tint = teinte;
		dc.metallic = 0.f;
		dc.roughness = rugosite;
		r3d->Submit(dc);
	}

	// Les arguments de la ligne de commande : --images N, --capture chemin.png
	struct Options {
			uint64 images = 0;
			NkString capture;
	};

	Options LireOptions(const NkEntryState &state) {
		Options o;
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			if (state.args[i] == "--images") {
				uint64 n = 0;
				if (state.args[i + 1].ToUInt64(n))
					o.images = n;
			} else if (state.args[i] == "--capture") {
				o.capture = state.args[i + 1];
			}
		}
		return o;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	const Options options = LireOptions(state);

	NkWindowConfig cfg;
	cfg.title = "MonProjetR3D";
	cfg.width = 960;
	cfg.height = 540;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[MonProjetR3D] la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[MonProjetR3D] aucune API graphique disponible\n");
		return 1;
	}
	logger.Infof("[MonProjetR3D] API graphique : %s\n", NkGraphicsApiName(devInit.api));

	// Le renderer de l'écran : il possède l'image, il ne dessine que du 2D.
	NkRenderer *rEcran =
		NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		logger.Errorf("[MonProjetR3D] le renderer d'ecran n'a pas pu s'initialiser\n");
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// La cible hors écran où la 3D est dessinée (relisible : --capture).
	NkOffscreenDesc od;
	od.width = devInit.width;
	od.height = devInit.height;
	od.hasDepth = true;
	od.hdr = false;
	od.colorFmt = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
	od.readable = true;
	od.readback = true;
	od.name = "MonProjetR3D_Cible";
	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		logger.Errorf("[MonProjetR3D] cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// Le renderer de la scène : la 3D, sans 2D, vers la cible.
	NkRendererConfig cfgScene = NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgScene.Disable(NK_SubsystemFlags_Render_2D);
	cfgScene.Disable(NK_SubsystemFlags_Text);
	cfgScene.Disable(NK_SubsystemFlags_Overlay);
	cfgScene.Enable(NK_SubsystemFlags_Offscreen);
	NkRenderer *rScene = NkRenderer::Create(device, cfgScene);
	if (rScene == nullptr || !rScene->Initialize()) {
		logger.Errorf("[MonProjetR3D] le renderer de la scene n'a pas pu s'initialiser\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}
	rScene->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));

	uint64 image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr)
				tourne = false;
		}
		if (!tourne)
			break;

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = rScene->GetRender3D();

			// Ce que BeginFrame ferait si rScene possédait l'image : on le rejoue.
			rScene->FlushGraphRebuilds();
			r3d->ResetFrame();
			if (auto *mc = rScene->GetMaterialCollection())
				mc->Upload();

			NkCamera3DData cd;
			cd.position = {2.2f, 1.6f, 3.0f};
			cd.target = {0.f, 0.5f, 0.f};
			cd.up = {0.f, 1.f, 0.f};
			cd.fovY = 60.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 100.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.35f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_LightType_Directional;
			soleil.direction = {-0.5f, -1.f, -0.35f};
			soleil.color = {1.f, 0.96f, 0.88f};
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			NkMeshSystem *meshes = rScene->GetMeshSystem();
			{ // le sol : un plan unitaire, mis à l'échelle
				NkDrawCall3D dc;
				dc.mesh = meshes->GetPlane();
				dc.transform = NkMat4f::Scale({6.f, 1.f, 6.f});
				dc.aabb = {{-3.f, 0.f, -3.f}, {3.f, 0.f, 3.f}};
				dc.castShadow = false;
				dc.tint = {0.38f, 0.36f, 0.34f};
				dc.metallic = 0.f;
				dc.roughness = 1.f;
				r3d->Submit(dc);
			}
			Objet(r3d, meshes->GetCube(), {-0.6f, 0.5f, 0.f}, {1.f, 1.f, 1.f}, {0.85f, 0.55f, 0.20f}, 0.6f);
			Objet(r3d, meshes->GetSphere(), {0.8f, 0.4f, 0.4f}, {0.8f, 0.8f, 0.8f}, {0.25f, 0.45f, 0.85f}, 0.3f);

			// Le graphe de la scène s'exécute sur le command buffer de l'écran, AVANT son Present.
			if (auto *graph = rScene->GetRenderGraph())
				graph->Execute(cmd);

			// La cible 3D, montrée dans la fenêtre par le 2D de l'écran.
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(), {0.f, 0.f, (float32)devInit.width, (float32)devInit.height});
			}

			rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
			rEcran->EndFrame();
		}
		++image;

		const bool derniere = (options.images != 0 && image >= options.images);
		if (derniere && !options.capture.Empty()) {
			const bool ok = cible->Capture(options.capture.CStr());
			logger.Infof("[MonProjetR3D] capture -> %s (%s)\n", options.capture.CStr(), ok ? "ok" : "echec");
		}
		if (derniere)
			tourne = false;
	}

	logger.Infof("[MonProjetR3D] %llu images\n", (unsigned long long)image);
	NkRenderer::Destroy(rScene);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
