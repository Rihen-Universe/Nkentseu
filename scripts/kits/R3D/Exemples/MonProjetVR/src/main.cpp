/**
 * @file main.cpp
 * @brief MonProjetVR : NKXR et NKRenderer dans le même programme, avec le kit R3D (version {VERSION}),
 *        qui contient NKXR. Aucun casque n'est nécessaire : NKXR démarre en mode SIMULATEUR (une tête
 *        virtuelle qui regarde autour d'elle), et la fenêtre montre ce que voit chaque œil.
 * @details Chaque image :
 *            1. NKXR : WaitFrame, BeginFrame, LocateViews (la pose et le champ de vision de chaque œil) ;
 *            2. NKRenderer : pour chaque œil, un sol en grille et un cube en fil de fer, projetés avec la
 *               pose de l'œil, dessinés en 2D dans la moitié de la fenêtre ;
 *            3. NKXR : EndFrame.
 *          Les deux images diffèrent un peu : l'écart entre les yeux (IPD) se voit.
 *
 *          Arguments (facultatifs) : --images N   s'arrête seul après N images.
 *          Variables : NK_XR_BACKEND=openxr pour un vrai casque (OpenXR) ; NK_XR_SIM_POSE="lacet,tangage,x,y,z"
 *          fige la tête du simulateur ; NK_GFX_BACKEND et NK_GPU choisissent l'API et la carte.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) {
	d.appName = "MonProjetVR";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// La moitié de fenêtre d'un œil, en pixels.
	struct Panneau {
			float32 x, y, l, h;
	};

	// Le plan proche : un point plus près de l'œil que 5 cm n'est pas projeté.
	constexpr float32 kProche = 0.05f;

	// Un point du monde dans le repère de l'œil. Convention OpenXR : l'œil regarde vers -Z, Y vers le haut.
	NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	// Projette un point du repère de l'œil (devant lui : z <= -kProche) dans le panneau de cet œil.
	NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		const float32 u = (tx - gauche) / (droite - gauche);
		const float32 v = (haut - ty) / (haut - bas);
		return {p.x + u * p.l, p.y + v * p.h};
	}

	// Garde la partie d'un segment d'écran qui tombe dans le panneau (Liang-Barsky) : une ligne ne
	// déborde pas chez l'autre œil. Faux si rien n'est dans le panneau. (PushClip de Render2D ne
	// découpe que dans un Begin() explicite ; ici le tracé passe par la projection par défaut.)
	bool CouperAuPanneau(const Panneau &p, NkVec2f &a, NkVec2f &b) {
		const float32 dx = b.x - a.x, dy = b.y - a.y;
		const float32 pk[4] = {-dx, dx, -dy, dy};
		const float32 qk[4] = {a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y};
		float32 t0 = 0.f, t1 = 1.f;
		for (int32 i = 0; i < 4; ++i) {
			if (pk[i] == 0.f) {
				if (qk[i] < 0.f)
					return false;
				continue;
			}
			const float32 t = qk[i] / pk[i];
			if (pk[i] < 0.f) {
				if (t > t1)
					return false;
				if (t > t0)
					t0 = t;
			} else {
				if (t < t0)
					return false;
				if (t < t1)
					t1 = t;
			}
		}
		const NkVec2f debut = {a.x + dx * t0, a.y + dy * t0};
		b = {a.x + dx * t1, a.y + dy * t1};
		a = debut;
		return true;
	}

	// Un segment du monde : la partie derrière le plan proche est coupée (sinon une ligne qui passe
	// sous les pieds disparaîtrait tout entière), puis le segment est tracé dans le panneau.
	void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &a, const NkVec3f &b,
				 const NkVec4f &couleur) {
		NkVec3f la = VersOeil(vue, a), lb = VersOeil(vue, b);
		const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
		if (!aDevant && !bDevant)
			return;
		if (!aDevant || !bDevant) {
			const float32 t = (-kProche - la.z) / (lb.z - la.z);
			const NkVec3f coupe = {la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche};
			if (!aDevant)
				la = coupe;
			else
				lb = coupe;
		}
		NkVec2f ea = Projeter(vue, p, la), eb = Projeter(vue, p, lb);
		if (CouperAuPanneau(p, ea, eb))
			r2d->DrawLine(ea, eb, couleur, 2.f);
	}

	// Ce que voit un œil : une grille au sol et un cube d'un mètre, à trois mètres devant.
	void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p) {
		r2d->FillRect({p.x, p.y, p.l, p.h}, {0.06f, 0.07f, 0.10f, 1.f});
		const NkVec4f grille = {0.30f, 0.32f, 0.38f, 1.f};
		for (int32 i = -4; i <= 4; ++i) {
			const float32 k = (float32)i;
			Segment(r2d, vue, p, {k, 0.f, -8.f}, {k, 0.f, 0.f}, grille);
			Segment(r2d, vue, p, {-4.f, 0.f, k - 4.f}, {4.f, 0.f, k - 4.f}, grille);
		}
		const NkVec4f orange = {0.95f, 0.60f, 0.20f, 1.f};
		const float32 x0 = -0.5f, x1 = 0.5f, y0 = 0.f, y1 = 1.f, z0 = -3.5f, z1 = -2.5f;
		const NkVec3f c[8] = {{x0, y0, z0}, {x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0},
							  {x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}};
		const int32 aretes[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
									 {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
		for (int32 a = 0; a < 12; ++a)
			Segment(r2d, vue, p, c[aretes[a][0]], c[aretes[a][1]], orange);
		r2d->DrawRect({p.x, p.y, p.l, p.h}, {0.5f, 0.5f, 0.55f, 1.f}, 1.f);
	}

	uint64 LireImages(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n))
				return n;
		}
		return 0;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireImages(state);

	NkWindowConfig cfg;
	cfg.title = "MonProjetVR (NKXR + NKRenderer)";
	cfg.width = 960;
	cfg.height = 480;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[MonProjetVR] la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	// La session XR : le simulateur par défaut ; NK_XR_BACKEND=openxr pour un casque.
	nkxr::NkXrSessionDesc xd;
	xd.window = &fenetre;
	nkxr::NkXrApplyEnvOverrides(xd);
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) {
		logger.Errorf("[MonProjetVR] la session XR a ete refusee\n");
		return 2;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[MonProjetVR] aucune API graphique disponible\n");
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	NkRenderer *rEcran =
		NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		logger.Errorf("[MonProjetVR] le renderer n'a pas pu s'initialiser\n");
		nkxr::NkXrSession::Destroy(session);
		NkDeviceFactory::Destroy(device);
		return 4;
	}
	logger.Infof("[MonProjetVR] API graphique : %s ; systeme XR : %s\n", NkGraphicsApiName(devInit.api),
				 session->GetSystemInfo().systemName);

	const float32 demi = (float32)devInit.width * 0.5f;
	const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = {{0.f, 0.f, demi, (float32)devInit.height},
													 {demi, 0.f, demi, (float32)devInit.height}};
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	uint64 image = 0, vuesLocalisees = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr)
				tourne = false;
		}
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XrEventType_State_Changed &&
				xe.state == nkxr::NkXrSessionState::NK_XrSessionState_Ready)
				session->Begin();
		}
		if (!tourne)
			break;

		bool vuesOk = false;
		nkxr::NkXrFrameState fs;
		const bool xrImage = session->WaitFrame(fs);
		if (xrImage) {
			session->BeginFrame();
			const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XrSpaceType_Stage);
			vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
			if (vuesOk)
				++vuesLocalisees;
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
					if (vuesOk)
						DessinerOeil(r2d, vues[oeil], panneaux[oeil]);
					else
						r2d->FillRect({panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h},
									  {0.2f, 0.05f, 0.05f, 1.f});
				}
			}
			rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
			rEcran->EndFrame();
		}

		if (xrImage) {
			nkxr::NkXrFrameEndInfo fe;
			fe.displayTime = fs.predictedDisplayTime;
			session->EndFrame(fe);
		}

		++image;
		if (imagesMax != 0 && image >= imagesMax)
			tourne = false;
	}

	logger.Infof("[MonProjetVR] %llu images, vues localisees : %llu\n", (unsigned long long)image,
				 (unsigned long long)vuesLocalisees);
	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return vuesLocalisees > 0 ? 0 : 5;
}
