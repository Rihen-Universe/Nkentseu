// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Projet VR écrit DEPUIS ZÉRO par un apprenant, avec le seul kit R3D ou le seul kit NKXR (le workflow
// build-kits-mac le construit avec chacun). Sur le modèle de MonProjetVR, mais SANS fenêtre ni carte
// graphique : NKXR démarre son SIMULATEUR (aucun casque), donne la pose et le champ de vision de chaque
// œil, et le programme dessine lui-même ce que voit chaque œil (une grille au sol et un cube orange à
// trois mètres devant) dans une image, gauche et droite côte à côte, écrite en BMP.
//
// L'écart entre les yeux (IPD) doit se voir : l'œil gauche voit le cube plus à droite que l'œil droit.
// C'est le critère du workflow (critere_image.py stereo) ; NK_XR_SIM_IPD=0 l'annule (sa contre-épreuve).
//
// Arguments (facultatifs) : --images N (30 par défaut) : les vues localisées à attendre ;
//                           --capture chemin.bmp (vr.bmp par défaut) : l'image des deux yeux.
// Codes de sortie : 0 tout va bien ; 2 session XR refusée ; 3 aucune vue localisée ; 4 image non écrite.
// =============================================================================

#include "NKWindow/NKMain.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"
#include "NKFileSystem/NkFile.h"
#include "NKXR/NKXR.h"

using namespace nkentseu;
using math::NkVec2f;
using math::NkVec3f;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MonProjetVRDepuisZero"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	constexpr int32 kLargeurOeil = 320;
	constexpr int32 kHauteur = 240;
	constexpr float32 kProche = 0.05f;

	struct Couleur {
		uint8 r, g, b;
	};

	// L'image des deux yeux, en RVB, la ligne 0 en haut.
	struct Image {
		NkVector<nk_uint8> rvb;
		void Remplir(Couleur c) {
			rvb.Resize((usize)(2 * kLargeurOeil * kHauteur * 3));
			for (usize i = 0; i + 2 < rvb.Size(); i += 3) {
				rvb[i] = c.r;
				rvb[i + 1] = c.g;
				rvb[i + 2] = c.b;
			}
		}
		void Point(int32 x, int32 y, Couleur c) {
			if (x < 0 || y < 0 || x >= 2 * kLargeurOeil || y >= kHauteur) return;
			const usize i = ((usize)y * (usize)(2 * kLargeurOeil) + (usize)x) * 3;
			rvb[i] = c.r;
			rvb[i + 1] = c.g;
			rvb[i + 2] = c.b;
		}
	};

	// Un point du monde dans le repère de l'œil (convention OpenXR : l'œil regarde vers -Z).
	NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	// Projette un point de l'œil (devant lui) en pixels, dans la moitié d'image de cet œil.
	NkVec2f Projeter(const nkxr::NkXrView &vue, int32 oeil, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		const float32 u = (tx - gauche) / (droite - gauche);
		const float32 v = (haut - ty) / (haut - bas);
		return { (float32)(oeil * kLargeurOeil) + u * (float32)kLargeurOeil, v * (float32)kHauteur };
	}

	// Un segment du monde, coupé au plan proche, tracé point par point dans la moitié de son œil.
	void Segment(Image &img, const nkxr::NkXrView &vue, int32 oeil, const NkVec3f &a, const NkVec3f &b, Couleur c) {
		NkVec3f la = VersOeil(vue, a), lb = VersOeil(vue, b);
		const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
		if (!aDevant && !bDevant) return;
		if (!aDevant || !bDevant) {
			const float32 t = (-kProche - la.z) / (lb.z - la.z);
			const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
			if (!aDevant) la = coupe; else lb = coupe;
		}
		const NkVec2f ea = Projeter(vue, oeil, la), eb = Projeter(vue, oeil, lb);
		const float32 dx = eb.x - ea.x, dy = eb.y - ea.y;
		const float32 pas = math::NkMax(math::NkFabs(dx), math::NkFabs(dy));
		const int32 n = (int32)math::NkMin(pas, 4096.f) + 1;
		const int32 xMin = oeil * kLargeurOeil, xMax = xMin + kLargeurOeil;
		for (int32 i = 0; i <= n; ++i) {
			const float32 t = (float32)i / (float32)n;
			const int32 x = (int32)(ea.x + dx * t), y = (int32)(ea.y + dy * t);
			if (x >= xMin && x < xMax) {
				img.Point(x, y, c);
				img.Point(x, y + 1, c);
			}
		}
	}

	void DessinerOeil(Image &img, const nkxr::NkXrView &vue, int32 oeil) {
		const Couleur grille = { 77, 82, 97 };
		for (int32 i = -4; i <= 4; ++i) {
			const float32 k = (float32)i;
			Segment(img, vue, oeil, { k, 0.f, -8.f }, { k, 0.f, 0.f }, grille);
			Segment(img, vue, oeil, { -4.f, 0.f, k - 4.f }, { 4.f, 0.f, k - 4.f }, grille);
		}
		const Couleur orange = { 242, 153, 51 };
		const float32 x0 = -0.5f, x1 = 0.5f, y0 = 0.f, y1 = 1.f, z0 = -3.5f, z1 = -2.5f;
		const NkVec3f c[8] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
							   { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
		const int32 aretes[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
									  { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		for (int32 a = 0; a < 12; ++a) Segment(img, vue, oeil, c[aretes[a][0]], c[aretes[a][1]], orange);
	}

	void Ecrire32(NkVector<nk_uint8> &o, uint32 v) {
		for (int32 i = 0; i < 4; ++i) o.PushBack((nk_uint8)((v >> (8 * i)) & 0xFFu));
	}

	void Ecrire16(NkVector<nk_uint8> &o, uint32 v) {
		o.PushBack((nk_uint8)(v & 0xFFu));
		o.PushBack((nk_uint8)((v >> 8) & 0xFFu));
	}

	// BMP 24 bits, lignes du bas vers le haut (largeur 640 : 1920 octets par ligne, sans bourrage).
	bool EcrireBmp(const Image &img, const char *chemin) {
		const uint32 largeur = (uint32)(2 * kLargeurOeil), hauteur = (uint32)kHauteur;
		const uint32 ligne = largeur * 3u, taille = ligne * hauteur;
		NkVector<nk_uint8> o;
		o.Reserve((usize)(54u + taille));
		o.PushBack('B');
		o.PushBack('M');
		Ecrire32(o, 54u + taille);
		Ecrire32(o, 0u);
		Ecrire32(o, 54u);
		Ecrire32(o, 40u);
		Ecrire32(o, largeur);
		Ecrire32(o, hauteur);
		Ecrire16(o, 1u);
		Ecrire16(o, 24u);
		Ecrire32(o, 0u);
		Ecrire32(o, taille);
		Ecrire32(o, 2835u);
		Ecrire32(o, 2835u);
		Ecrire32(o, 0u);
		Ecrire32(o, 0u);
		for (int32 y = (int32)hauteur - 1; y >= 0; --y) {
			for (uint32 x = 0; x < largeur; ++x) {
				const usize i = ((usize)y * (usize)largeur + (usize)x) * 3;
				o.PushBack(img.rvb[i + 2]);
				o.PushBack(img.rvb[i + 1]);
				o.PushBack(img.rvb[i]);
			}
		}
		return NkFile::WriteAllBytes(chemin, o);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	uint64 imagesVoulues = 30;
	NkString capture = "vr.bmp";
	for (usize i = 0; i + 1 < state.args.Size(); ++i) {
		uint64 n = 0;
		if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n) && n > 0) imagesVoulues = n;
		if (state.args[i] == "--capture") capture = state.args[i + 1];
	}

	// La session XR : le simulateur par défaut (aucun casque, aucune fenêtre).
	nkxr::NkXrSessionDesc xd;
	nkxr::NkXrApplyEnvOverrides(xd);
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) {
		logger.Errorf("[VR depuis zero] la session XR a ete refusee\n");
		return 2;
	}
	logger.Infof("[VR depuis zero] systeme XR : %s\n", session->GetSystemInfo().systemName);

	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	nkxr::NkXrView dernieres[nkxr::NK_XR_EYE_COUNT];
	uint64 vuesLocalisees = 0, tours = 0;
	while (vuesLocalisees < imagesVoulues && tours < imagesVoulues * 1000u) {
		++tours;
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XrEventType_State_Changed &&
				xe.state == nkxr::NkXrSessionState::NK_XrSessionState_Ready)
				session->Begin();
		}
		nkxr::NkXrFrameState fs;
		if (!session->WaitFrame(fs)) continue;
		session->BeginFrame();
		const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XrSpaceType_Stage);
		if (session->LocateViews(scene, fs.predictedDisplayTime, vues)) {
			++vuesLocalisees;
			for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) dernieres[oeil] = vues[oeil];
		}
		nkxr::NkXrFrameEndInfo fe;
		fe.displayTime = fs.predictedDisplayTime;
		session->EndFrame(fe);
	}
	logger.Infof("[VR depuis zero] %llu tours, vues localisees : %llu\n", (unsigned long long)tours,
				 (unsigned long long)vuesLocalisees);
	if (vuesLocalisees == 0) {
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	logger.Infof("[VR depuis zero] oeil gauche x=%.4f, oeil droit x=%.4f\n", dernieres[0].position.x,
				 dernieres[1].position.x);

	Image img;
	img.Remplir({ 16, 18, 26 });
	for (int32 oeil = 0; oeil < (int32)nkxr::NK_XR_EYE_COUNT && oeil < 2; ++oeil) DessinerOeil(img, dernieres[oeil], oeil);
	const bool ecrite = EcrireBmp(img, capture.CStr());
	logger.Infof("[VR depuis zero] capture -> %s (%s)\n", capture.CStr(), ecrite ? "ok" : "echec");
	nkxr::NkXrSession::Destroy(session);
	return ecrite ? 0 : 4;
}
