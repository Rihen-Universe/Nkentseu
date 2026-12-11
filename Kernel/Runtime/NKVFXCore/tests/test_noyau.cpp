// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_noyau.cpp (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, vfx-2, 10/12/2026)
// =============================================================================
// LE BANC DU NOYAU SANS HÔTE. Critères ÉCRITS AVANT LA MESURE ; chacun porte, DANS CE BINAIRE, son négatif : la même
// mesure sur une entrée fautive ou un réglage fautif doit le faire tomber (un critère qui ne peut pas échouer ne
// prouve rien).
//   N1 l'énergie des groupes = celle des émissions (trois cellules ; écart relatif < 1e-5) ;
//   N2 le barycentre pondéré : (0,1 ; énergie 1) et (0,5 ; énergie 3) dans une cellule donnent x = 0,4 (< 1e-6) ;
//   N3 le plafond COMPTÉ et l'énergie CONSERVÉE : 5 cellules, 2 groupes -> 2 rendus, 3 fusionnés, énergie égale
//      (< 1e-5) ; NÉGATIF : `conserver` faux PERD de l'énergie (plus de 1 %) ;
//   N4 même entrée, mêmes valeurs champ par champ ; entrée renversée : mêmes cellules, mêmes barycentres (< 1e-5) ;
//   N5 une émission d'énergie nulle ou NaN n'entre pas (points = 3 sur 5) ;
//   N6 la distorsion : nulle hors du rectangle, EXACTEMENT nulle sur son bord, |d| <= 1,1 x force partout, non nulle au
//      coeur ; NÉGATIF : force doublée, le déplacement au coeur double (le critère voit l'amplitude) ;
//   N7 le ruban : droite horizontale de demi-largeur 0,25 -> bords à +- 0,25 exactement ; un point confondu sauté ;
//      un seul point -> rien ; épingle -> tous les bords finis et bornés par ongletMax x demi-largeur.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKVFXCore/NkVfxNoyau2D.h"

using namespace nkentseu;

namespace {
	float32 AbsF(float32 x) {
		return x < 0.f ? -x : x;
	}

	float32 Energie(const vfx::NkVfxGroupeLumiere *g, uint32 n) {
		float32 s = 0.f;
		for (uint32 i = 0; i < n; ++i) {
			s += g[i].r + g[i].g + g[i].b;
		}
		return s;
	}

	vfx::NkVfxEmission Em(float32 x, float32 y, float32 e) {
		vfx::NkVfxEmission m;
		m.x = x;
		m.y = y;
		m.r = e;
		m.g = e * 0.5f;
		m.b = e * 0.25f;
		return m;
	}

	float32 Somme(const vfx::NkVfxEmission *m, uint32 n) {
		float32 s = 0.f;
		for (uint32 i = 0; i < n; ++i) {
			s += m[i].r + m[i].g + m[i].b;
		}
		return s;
	}

	bool Fini(float32 x) {
		return x == x && x < 1e30f && x > -1e30f;
	}
} // namespace

TEST_CASE(NKVFXCoreNoyau, N1_EnergieConservee) {
	const vfx::NkVfxEmission m[6] = {Em(0.1f, 0.1f, 1.f), Em(0.2f, 0.3f, 0.5f), Em(1.4f, 0.2f, 2.f),
									 Em(1.5f, 0.1f, 0.25f), Em(3.1f, 2.2f, 0.75f), Em(3.2f, 2.3f, 1.f)};
	vfx::NkVfxGroupeLumiere g[8];
	vfx::NkVfxBilanGroupes b;
	const uint32 n = vfx::NkVfxRegrouperEmissions(m, 6u, 1.f, g, 8u, &b, true);
	const float32 total = Somme(m, 6u);
	ASSERT_TRUE_MSG(n == 3u && b.points == 6u, "trois cellules, six emissions retenues");
	ASSERT_TRUE_MSG(AbsF(Energie(g, n) - total) <= 1e-5f * total, "energie des groupes = energie des emissions");
}

TEST_CASE(NKVFXCoreNoyau, N2_Barycentre) {
	const vfx::NkVfxEmission m[2] = {Em(0.1f, 0.5f, 1.f), Em(0.5f, 0.5f, 3.f)};
	vfx::NkVfxGroupeLumiere g[2];
	const uint32 n = vfx::NkVfxRegrouperEmissions(m, 2u, 1.f, g, 2u, nullptr, true);
	ASSERT_TRUE_MSG(n == 1u && AbsF(g[0].x - 0.4f) <= 1e-6f, "barycentre pondere x = 0,4");
}

TEST_CASE(NKVFXCoreNoyau, N3_PlafondCompteEnergieGardee) {
	vfx::NkVfxEmission m[5];
	for (uint32 i = 0; i < 5u; ++i) {
		m[i] = Em(static_cast<float32>(i) * 2.f + 0.5f, 0.5f, 1.f + static_cast<float32>(i));
	}
	const float32 total = Somme(m, 5u);
	vfx::NkVfxGroupeLumiere g[2];
	vfx::NkVfxBilanGroupes b;
	const uint32 n = vfx::NkVfxRegrouperEmissions(m, 5u, 1.f, g, 2u, &b, true);
	ASSERT_TRUE_MSG(n == 2u && b.groupes == 2u && b.fusionnes == 3u, "2 groupes rendus, 3 fusionnes et comptes");
	ASSERT_TRUE_MSG(AbsF(Energie(g, n) - total) <= 1e-5f * total, "plafond qui mord : energie conservee");
	// NÉGATIF : la façon naïve (jeter) doit perdre, sinon le critère ci-dessus ne verrait pas une perte.
	vfx::NkVfxGroupeLumiere j[2];
	const uint32 nj = vfx::NkVfxRegrouperEmissions(m, 5u, 1.f, j, 2u, nullptr, false);
	ASSERT_TRUE_MSG(total - Energie(j, nj) > 0.01f * total, "negatif : jeter les groupes ecartes perd de l'energie");
}

TEST_CASE(NKVFXCoreNoyau, N4_Determinisme) {
	vfx::NkVfxEmission m[12];
	vfx::NkVfxEmission r[12];
	for (uint32 i = 0; i < 12u; ++i) {
		m[i] = Em(static_cast<float32>(i % 4u) * 0.7f + 0.05f, static_cast<float32>(i / 4u) * 0.9f + 0.1f,
				  0.3f + 0.1f * static_cast<float32>(i));
		r[11u - i] = m[i];
	}
	vfx::NkVfxGroupeLumiere a[6], b[6], c[6];
	const uint32 na = vfx::NkVfxRegrouperEmissions(m, 12u, 1.f, a, 6u, nullptr, true);
	const uint32 nb = vfx::NkVfxRegrouperEmissions(m, 12u, 1.f, b, 6u, nullptr, true);
	const uint32 nc = vfx::NkVfxRegrouperEmissions(r, 12u, 1.f, c, 6u, nullptr, true);
	bool memes = na == nb && na > 1u;
	bool cellules = na == nc;
	for (uint32 i = 0; i < na && i < 6u; ++i) {
		// Champ par champ (pas de memcmp sur une structure : un bourrage ferait mentir la comparaison).
		memes = memes && a[i].x == b[i].x && a[i].y == b[i].y && a[i].r == b[i].r && a[i].g == b[i].g &&
				a[i].b == b[i].b && a[i].nb == b[i].nb && a[i].cx == b[i].cx && a[i].cy == b[i].cy;
		cellules = cellules && i < nc && a[i].cx == c[i].cx && a[i].cy == c[i].cy && AbsF(a[i].x - c[i].x) <= 1e-5f &&
				   AbsF(a[i].y - c[i].y) <= 1e-5f;
	}
	ASSERT_TRUE_MSG(memes, "meme entree, memes valeurs");
	ASSERT_TRUE_MSG(cellules, "entree renversee : memes cellules, memes barycentres");
}

TEST_CASE(NKVFXCoreNoyau, N5_SansEnergieNiNaN) {
	const float32 zero = 0.f;
	const float32 nan = zero / zero;
	vfx::NkVfxEmission m[5] = {Em(0.1f, 0.1f, 1.f), Em(0.2f, 0.1f, 0.f), Em(0.3f, 0.1f, 1.f), Em(0.4f, 0.1f, 1.f),
							   Em(0.5f, 0.1f, 1.f)};
	m[4].r = nan;
	vfx::NkVfxGroupeLumiere g[4];
	vfx::NkVfxBilanGroupes b;
	const uint32 n = vfx::NkVfxRegrouperEmissions(m, 5u, 1.f, g, 4u, &b, true);
	ASSERT_TRUE_MSG(b.points == 3u, "une emission nulle ou NaN n'entre pas (3 sur 5)");
	ASSERT_TRUE_MSG(n == 1u && Fini(Energie(g, n)), "le groupe reste fini");
}

TEST_CASE(NKVFXCoreNoyau, N6_Distorsion) {
	vfx::NkVfxZoneDistorsion z;
	z.x0 = 100.f;
	z.y0 = 40.f;
	z.x1 = 200.f;
	z.y1 = 160.f;
	z.force = 5.f;
	z.longueur = 24.f;
	z.vitesse = 30.f;
	z.temps = 0.7f;
	z.phase = vfx::NkVfxPhaseDeGraine(7u);
	bool horsNul = true;
	bool bordNul = true;
	bool borne = true;
	float32 coeur = 0.f;
	for (int32 j = 0; j <= 40; ++j) {
		for (int32 i = 0; i <= 40; ++i) {
			const float32 x = 60.f + static_cast<float32>(i) * 4.5f;
			const float32 y = 10.f + static_cast<float32>(j) * 4.5f;
			const math::NkVec2f d = vfx::NkVfxDecalageDistorsion(z, x, y);
			const float32 a = math::NkSqrt(d.x * d.x + d.y * d.y);
			if (!vfx::NkVfxDansZone(z, x, y)) {
				horsNul = horsNul && d.x == 0.f && d.y == 0.f;
			}
			borne = borne && Fini(a) && a <= 1.1f * z.force;
			coeur = a > coeur ? a : coeur;
		}
	}
	for (int32 k = 0; k <= 20; ++k) {
		const float32 t = static_cast<float32>(k) / 20.f;
		const math::NkVec2f g = vfx::NkVfxDecalageDistorsion(z, z.x0, z.y0 + t * (z.y1 - z.y0));
		const math::NkVec2f h = vfx::NkVfxDecalageDistorsion(z, z.x0 + t * (z.x1 - z.x0), z.y0);
		bordNul = bordNul && g.x == 0.f && g.y == 0.f && h.x == 0.f && h.y == 0.f;
	}
	ASSERT_TRUE_MSG(horsNul, "hors du rectangle : deplacement nul");
	ASSERT_TRUE_MSG(bordNul, "sur le bord : deplacement EXACTEMENT nul");
	ASSERT_TRUE_MSG(borne && coeur > 0.5f, "|d| <= 1,1 x force, et non nul au coeur");
	// NÉGATIF : la même mesure voit l'amplitude (force doublée, déplacement doublé au même point).
	vfx::NkVfxZoneDistorsion z2 = z;
	z2.force = 10.f;
	const math::NkVec2f d1 = vfx::NkVfxDecalageDistorsion(z, 150.f, 120.f);
	const math::NkVec2f d2 = vfx::NkVfxDecalageDistorsion(z2, 150.f, 120.f);
	ASSERT_TRUE_MSG(AbsF(d2.x - 2.f * d1.x) <= 1e-4f && AbsF(d2.y - 2.f * d1.y) <= 1e-4f && (d1.x != 0.f || d1.y != 0.f),
					"negatif : force doublee, deplacement double");
}

TEST_CASE(NKVFXCoreNoyau, N7_Ruban) {
	const math::NkVec2f droite[4] = {math::NkVec2f(3.f, 1.f), math::NkVec2f(2.f, 1.f), math::NkVec2f(2.f, 1.f),
									 math::NkVec2f(0.f, 1.f)};
	const float32 w[4] = {0.25f, 0.25f, 0.25f, 0.25f};
	math::NkVec2f gch[4], drt[4];
	uint32 src[4] = {};
	const uint32 n = vfx::NkVfxConstruireRuban(droite, w, 4u, 2.f, gch, drt, src);
	bool bords = n == 3u && src[0] == 0u && src[1] == 1u && src[2] == 3u;
	for (uint32 k = 0; k < n; ++k) {
		bords = bords && AbsF(AbsF(gch[k].y - 1.f) - 0.25f) <= 1e-6f && AbsF(AbsF(drt[k].y - 1.f) - 0.25f) <= 1e-6f &&
				AbsF((gch[k].y - 1.f) + (drt[k].y - 1.f)) <= 1e-6f;
	}
	ASSERT_TRUE_MSG(bords, "droite : bords a +- demi-largeur, point confondu saute");
	ASSERT_TRUE_MSG(vfx::NkVfxConstruireRuban(droite, w, 1u, 2.f, gch, drt, nullptr) == 0u, "un seul point : rien");
	const math::NkVec2f epingle[3] = {math::NkVec2f(0.f, 0.f), math::NkVec2f(1.f, 0.f), math::NkVec2f(0.f, 0.001f)};
	const uint32 ne = vfx::NkVfxConstruireRuban(epingle, w, 3u, 2.f, gch, drt, nullptr);
	bool borne = ne == 3u;
	for (uint32 k = 0; k < ne; ++k) {
		const float32 dx = gch[k].x - epingle[k].x;
		const float32 dy = gch[k].y - epingle[k].y;
		borne = borne && Fini(dx) && Fini(dy) && math::NkSqrt(dx * dx + dy * dy) <= 2.f * 0.25f + 1e-5f;
	}
	ASSERT_TRUE_MSG(borne, "epingle : bords finis, onglet borne");
}
