// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_software_coverage.cpp — banc du balayage du dorsal LOGICIEL (NkSWScan.h, le code meme de
// NkSoftwareRenderer2D::RasterizeTriangle) et du polygone lisse de NKGui, mesure au PIXEL, sans fenetre.
//
// ORIGINE (19/11/2026, Rodolf sur les captures du Ludo NKORA) : « des anneaux avec des fissures », « des effets de
// lumiere pas progressifs mais tres massifs ». Mesure : un disque translucide montrait une ligne claire le long de
// chaque arete interieure de son eventail (arete partagee peinte deux fois), un degrade lent devenait un aplat par
// ligne (span juge « uni » sur son pas par pixel), un cercle lisse etait tronque a 64 points.
//
// PRE-ENREGISTREMENT (criteres ecrits avant la mesure) :
//   (c1) recouvrement : l'eventail interieur d'un disque (48 et 200 points) ne couvre AUCUN pixel deux fois ;
//   (c2) fissure : tout pixel dont le centre est a moins de r - 1 du centre est couvert (0 pixel de fond) ;
//   (c3) disque translucide (alpha 128) sur du noir : a l'interieur (d < r - 1), tous les pixels a +-1 niveau ;
//   (c4) bord : |alpha mesure - couverture vraie clamp(r - d + 0.5)| <= 0,25 partout (aucune marche) ; la meme
//        mesure SANS lissage (smoothLines = false, dans ce binaire) depasse 0,4 : le critere sait rougir ;
//   (c5) anneau translucide (AddCircle, epaisseur 6) : dans son coeur, tous les pixels a +-1 niveau ;
//   (c6) un span est « uni » seulement si le canal varie de moins d'un demi-niveau sur TOUTE sa longueur : un halo
//        qui perd 60 niveaux d'alpha sur 150 px n'est pas uni ;
//   (c7) AddConvexPolySmooth accepte plus de 64 points : 200 points -> 400 sommets, et le bord suit le cercle.
// Contre-epreuves (mutations, a remettre) : NkSWCoveredPixels `dernier = floor(xD + 0.5)` -> (c1)(c3)(c5) rouges ;
// NkSWUniformChannel sur le pas par pixel -> (c6) rouge ; plafond de 64 points remis -> (c7) rouge.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKGui/Core/NkGuiDrawList.h"
#include "NKCanvas/Backend/Software/NkSWScan.h"

#include <cmath>

using namespace nkentseu;
using namespace nkentseu::nkgui;
using namespace nkentseu::renderer;

namespace {

	static constexpr int32 L = 128; ///< cote de la toile d'essai

	/// Une toile d'essai : une valeur (0..255) et un compte de couvertures par pixel.
	struct Canvas {
			float32 v[L * L];
			int32 n[L * L];

			void Clear() {
				for (int32 i = 0; i < L * L; ++i) {
					v[i] = 0.f;
					n[i] = 0;
				}
			}
	};

	NkSWVertex Vertex(const NkGuiVertex &p) {
		const uint32 c = p.col;
		return {p.pos.x,
				p.pos.y,
				static_cast<float32>(c & 0xFFu),
				static_cast<float32>((c >> 8) & 0xFFu),
				static_cast<float32>((c >> 16) & 0xFFu),
				static_cast<float32>((c >> 24) & 0xFFu),
				p.uv.x,
				p.uv.y};
	}

	/// Rend les triangles [t0, t1) de la liste : chaque pixel couvert compte, et recoit le canal rouge melange par
	/// son alpha (« dessus » : v = v (1 - a) + r a), comme le chemin general du dorsal.
	void Render(const NkGuiDrawList &dl, uint32 t0, uint32 t1, Canvas &t) {
		const uint32 nt = static_cast<uint32>(dl.idx.Size() / 3u);
		if (t1 > nt)
			t1 = nt; // une liste plus courte que prevu (polygone tronque) se mesure, elle ne plante pas
		for (uint32 k = t0; k < t1; ++k) {
			const NkSWVertex a = Vertex(dl.vtx[dl.idx[k * 3 + 0]]);
			const NkSWVertex b = Vertex(dl.vtx[dl.idx[k * 3 + 1]]);
			const NkSWVertex c = Vertex(dl.vtx[dl.idx[k * 3 + 2]]);
			NkSWScanTriangle(a, b, c, 0, 0, L, L, [&](const NkSWSpan &s) {
				float32 r = s.r, al = s.a;
				for (int32 x = s.x0; x <= s.x1; ++x) {
					const int32 i = s.y * L + x;
					const float32 f = al / 255.f;
					t.v[i] = t.v[i] * (1.f - f) + r * f;
					t.n[i] += 1;
					r += s.dr;
					al += s.da;
				}
			});
		}
	}

	float32 Distance(int32 x, int32 y, float32 cx, float32 cy) {
		const float32 dx = static_cast<float32>(x) + 0.5f - cx, dy = static_cast<float32>(y) + 0.5f - cy;
		return sqrtf(dx * dx + dy * dy);
	}

	int32 Circle(math::NkVec2f *p, int32 n, float32 cx, float32 cy, float32 r) {
		for (int32 i = 0; i < n; ++i) {
			const float32 a = 6.28318530718f * static_cast<float32>(i) / static_cast<float32>(n);
			p[i] = math::NkVec2f(cx + cosf(a) * r, cy + sinf(a) * r);
		}
		return n;
	}

	static Canvas gCanvas; ///< hors de la pile (128 x 128 x 8 octets)

	/// (c1)(c2) pour un disque de `n` points : nombre de pixels couverts deux fois, nombre de fissures.
	void FanInner(int32 n, int32 &doubles, int32 &cracks) {
		const float32 cx = 64.37f, cy = 64.61f, r = 40.3f;
		math::NkVec2f p[256];
		Circle(p, n, cx, cy, r);
		NkGuiDrawList dl;
		dl.AddConvexPolySmooth(p, n, NkColor(255, 255, 255, 128));
		gCanvas.Clear();
		Render(dl, 0, static_cast<uint32>(n - 2), gCanvas); // l'eventail interieur : les n - 2 premiers triangles
		doubles = 0;
		cracks = 0;
		for (int32 y = 0; y < L; ++y)
			for (int32 x = 0; x < L; ++x) {
				const int32 i = y * L + x;
				if (gCanvas.n[i] > 1)
					++doubles;
				if (Distance(x, y, cx, cy) < r - 1.f && gCanvas.n[i] == 0)
					++cracks;
			}
	}

	/// (c4) l'ecart maximal entre l'alpha rendu et la couverture vraie, dans la bande du bord.
	float32 EdgeGap(bool smooth) {
		const float32 cx = 63.83f, cy = 64.29f, r = 37.6f;
		math::NkVec2f p[256];
		const int32 n = 160;
		Circle(p, n, cx, cy, r);
		NkGuiDrawList dl;
		dl.smoothLines = smooth;
		dl.AddConvexPolySmooth(p, n, NkColor(255, 255, 255, 255));
		gCanvas.Clear();
		Render(dl, 0, static_cast<uint32>(dl.idx.Size() / 3u), gCanvas);
		float32 worst = 0.f;
		for (int32 y = 0; y < L; ++y)
			for (int32 x = 0; x < L; ++x) {
				const float32 d = Distance(x, y, cx, cy);
				if (fabsf(d - r) > 2.f)
					continue;
				float32 trueValue = r - d + 0.5f;
				trueValue = trueValue < 0.f ? 0.f : (trueValue > 1.f ? 1.f : trueValue);
				const float32 e = fabsf(gCanvas.v[y * L + x] / 255.f - trueValue);
				if (e > worst)
					worst = e;
			}
		return worst;
	}

} // namespace

TEST_CASE(NKCanvasSoftwareCoverage, C0_CoverageBounds) {
	int32 a = 0, b = 0;
	NkSWCoveredPixels(10.f, 11.f, a, b); // un pixel pile
	ASSERT_EQUAL(10, a);
	ASSERT_EQUAL(10, b);
	NkSWCoveredPixels(10.6f, 11.1f, a, b); // aucun centre dedans
	ASSERT_TRUE(b < a);
	NkSWCoveredLines(0.3f, 2.5f, a, b); // centres 0.5 et 1.5 ; 2.5 exclu (arete basse)
	ASSERT_EQUAL(0, a);
	ASSERT_EQUAL(1, b);
	// Deux spans qui se touchent en `m` : ni recouvrement ni trou, ou que tombe `m`.
	for (int32 k = 0; k <= 40; ++k) {
		const float32 m = 5.f + 0.25f * static_cast<float32>(k) + 0.013f;
		int32 a0 = 0, b0 = 0, a1 = 0, b1 = 0;
		NkSWCoveredPixels(3.3f, m, a0, b0);
		NkSWCoveredPixels(m, 20.7f, a1, b1);
		ASSERT_EQUAL(b0 + 1, a1);
	}
}

TEST_CASE(NKCanvasSoftwareCoverage, C1_C2_FanWithoutOverlapOrCrack) {
	int32 doubles = -1, fissures = -1;
	FanInner(48, doubles, fissures);
	ASSERT_EQUAL(0, doubles);
	ASSERT_EQUAL(0, fissures);
	FanInner(200, doubles, fissures);
	ASSERT_EQUAL(0, doubles);
	ASSERT_EQUAL(0, fissures);
}

TEST_CASE(NKCanvasSoftwareCoverage, C3_UniformTranslucentDisk) {
	const float32 cx = 64.37f, cy = 64.61f, r = 40.3f;
	math::NkVec2f p[256];
	Circle(p, 96, cx, cy, r);
	NkGuiDrawList dl;
	dl.AddConvexPolySmooth(p, 96, NkColor(255, 255, 255, 128));
	gCanvas.Clear();
	Render(dl, 0, static_cast<uint32>(dl.idx.Size() / 3u), gCanvas);
	float32 mini = 1000.f, maxi = -1.f;
	for (int32 y = 0; y < L; ++y)
		for (int32 x = 0; x < L; ++x)
			if (Distance(x, y, cx, cy) < r - 1.f) {
				const float32 v = gCanvas.v[y * L + x];
				mini = v < mini ? v : mini;
				maxi = v > maxi ? v : maxi;
			}
	ASSERT_TRUE(maxi - mini <= 1.f);
	ASSERT_NEAR(128.f, mini, 1.5f);
}

TEST_CASE(NKCanvasSoftwareCoverage, C4_EdgeWithoutStep) {
	const float32 lisse = EdgeGap(true);
	const float32 net = EdgeGap(false); // contre-epreuve dans le binaire
	ASSERT_TRUE(lisse <= 0.25f);
	ASSERT_TRUE(net > 0.4f);
}

TEST_CASE(NKCanvasSoftwareCoverage, C5_TranslucentRingWithoutCrack) {
	const float32 cx = 64.21f, cy = 63.77f, r = 33.4f, ep = 6.f;
	NkGuiDrawList dl;
	dl.AddCircle(math::NkVec2f(cx, cy), r, NkColor(255, 255, 255, 128), ep);
	gCanvas.Clear();
	Render(dl, 0, static_cast<uint32>(dl.idx.Size() / 3u), gCanvas);
	float32 mini = 1000.f, maxi = -1.f;
	int32 seen = 0;
	for (int32 y = 0; y < L; ++y)
		for (int32 x = 0; x < L; ++x)
			if (fabsf(Distance(x, y, cx, cy) - r) < ep * 0.5f - 1.f) {
				const float32 v = gCanvas.v[y * L + x];
				mini = v < mini ? v : mini;
				maxi = v > maxi ? v : maxi;
				++seen;
			}
	ASSERT_TRUE(seen > 500);
	ASSERT_TRUE(maxi - mini <= 1.f);
}

TEST_CASE(NKCanvasSoftwareCoverage, C6_SlowGradientIsNotFlat) {
	ASSERT_FALSE(NkSWUniformChannel(60.f / 150.f, 150)); // un halo qui s'eteint
	ASSERT_FALSE(NkSWUniformChannel(0.2f, 300));
	ASSERT_TRUE(NkSWUniformChannel(0.001f, 300));
	ASSERT_TRUE(NkSWUniformChannel(5.f, 1)); // un seul pixel est toujours uni
}

TEST_CASE(NKCanvasSoftwareCoverage, C7_SmoothPolygonOver64Points) {
	math::NkVec2f p[256];
	const float32 cx = 300.f, cy = 300.f, r = 250.f;
	Circle(p, 200, cx, cy, r);
	NkGuiDrawList dl;
	dl.AddConvexPolySmooth(p, 200, NkColor(255, 255, 255, 255));
	ASSERT_EQUAL(400, static_cast<int>(dl.vtx.Size()));
	if (dl.vtx.Size() < 400)
		return; // tronque : deja rouge, on ne lit pas hors de la liste
	// Le dernier sommet interieur est sur le cercle, rentre d'un demi-pixel.
	const NkGuiVertex &v = dl.vtx[398];
	const float32 dx = v.pos.x - cx, dy = v.pos.y - cy;
	ASSERT_NEAR(r - 0.5f, sqrtf(dx * dx + dy * dy), 0.05f);
}
