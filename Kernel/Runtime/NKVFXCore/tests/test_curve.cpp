// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// test_curve.cpp : le banc des courbes et des dégradés sur la vie (critères C1 à C6).
// (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, 11/12/2026)
// =============================================================================
// LE BANC DES COURBES SUR LA VIE. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce binaire, et deux
// contre-épreuves du CODE vivent dans NkVfxCurve.cpp (NK_WS_MUTATION) :
//   C1 LES CLÉS AU BIT : à l'instant de chaque clé, les trois interpolations rendent la valeur de la clé, au bit
//      (cinq clés retorses : 0,1, 0,7, -3,3, 1e-7, 123,456) ; le dégradé rend la couleur de chaque clé ;
//      CONTRE-ÉPREUVE : vfx-courbe-segment-precedent le rougit ;
//   C2 ENTRE LES CLÉS : linéaire de (0, 0) à (1, 2) : 0,5 à t = 0,25 ; lisse : 0,3125 (smoothstep(0,25) = 0,15625,
//      exact) ; palier : 0 jusqu'à la clé suivante ; lisse sur un zigzag de quatre clés : aucun dépassement de ses
//      deux clés et monotone dans chaque segment (1 001 échantillons) ; NÉGATIF : le linéaire au même instant n'est pas
//      le lisse ; CONTRE-ÉPREUVE : vfx-courbe-lisse-lineaire le rougit ;
//   C3 LES BORDS : avant la première clé, après la dernière, NaN, une clé seule, aucune clé (0) ;
//   C4 LE DÉGRADÉ : composante par composante, arrondie au plus proche (00FF8040 -> FF00C0FF à mi-chemin :
//      8080A0A0) ; un dégradé d'alpha seul ne touche pas le RGB ; palier ;
//   C5 LA VALIDITÉ : trois courbes valides passent ; huit invalides sont refusées (aucune clé, neuf clés, instants
//      décroissants, égaux, < 0, > 1, NaN, mode inconnu) ;
//   C6 L'APERÇU : sizeCurve constante 2 double chaque rayon AU BIT ; constante 0 les éteint tous ; un dégradé
//      d'une clé donne sa couleur à chaque point ; NÉGATIF : sans les modules, ni rayons nuls ni cette couleur.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/Text/NkOutput.h"
#include "NKVFXCore/NkVfxPreview.h"
#include "NKVFXCore/NkVfxCurve.h"
#include "NKVFXCore/NkVfxFormat.h"

using namespace nkentseu;

namespace {
	/// Les bits d'un flottant (pour comparer au bit).
	uint32 Bits(float32 x) {
		union {
				float32 f;
				uint32 u;
		} c;

		c.f = x;
		return c.u;
	}

	/// Le flottant dont les bits sont `u`.
	float32 BitsToFloat(uint32 u) {
		union {
				float32 f;
				uint32 u;
		} c;

		c.u = u;
		return c.f;
	}

	/// Remplit une courbe présente : son mode et ses `count` clés (t[i], v[i]).
	void SetKeys(vfx::NkVfxCurve &c, vfx::NkVfxInterpolation mode, const float32 *t, const float32 *v, uint32 count) {
		c.present = true;
		c.mode = mode;
		c.count = count;
		for (uint32 i = 0; i < count && i < vfx::NK_VFX_KEYS_MAX; ++i) {
			c.keys[i].t = t[i];
			c.keys[i].v = v[i];
		}
	}

	constexpr uint32 POINTS = 256u;
	vfx::NkVfxPreviewPoint gA[POINTS];
	vfx::NkVfxPreviewPoint gB[POINTS];

	/// L'effet neuf, comme base d'un essai.
	vfx::NkVfxSystem MakeFire() {
		vfx::NkVfxSystem s;
		vfx::NkVfxNewEffect(s);
		return s;
	}
} // namespace

TEST_CASE(NKVFXCoreCurve, C1_KeysBitExact) {
	const float32 t[5] = {0.f, 0.2f, 0.5f, 0.75f, 1.f};
	const float32 v[5] = {0.1f, 0.7f, -3.3f, 1e-7f, 123.456f};
	uint32 exact = 0u;
	for (uint32 m = 0; m < 3u; ++m) {
		vfx::NkVfxCurve c;
		SetKeys(c, static_cast<vfx::NkVfxInterpolation>(m), t, v, 5u);
		for (uint32 i = 0; i < 5u; ++i) {
			const float32 r = vfx::NkVfxEvaluate(c, t[i]);
			if (Bits(r) == Bits(v[i])) {
				++exact;
			} else {
				NkPrintfOutput("[C1] mode %u cle %u : %.9g au lieu de %.9g\n", m, i, static_cast<float64>(r),
							   static_cast<float64>(v[i]));
			}
		}
	}
	vfx::NkVfxGradient d;
	d.present = true;
	d.count = 4u;
	const uint32 colors[4] = {0xFFF0A0FFu, 0xFF7A1EC8u, 0x12345678u, 0x6E140000u};
	for (uint32 i = 0; i < 4u; ++i) {
		d.keys[i].t = t[i];
		d.keys[i].color = colors[i];
	}
	uint32 colorsExact = 0u;
	for (uint32 m = 0; m < 3u; ++m) {
		d.mode = static_cast<vfx::NkVfxInterpolation>(m);
		for (uint32 i = 0; i < 4u; ++i) {
			colorsExact += vfx::NkVfxEvaluate(d, t[i]) == colors[i] ? 1u : 0u;
		}
	}
	NkPrintfOutput("[C1] %u cles justes sur 15, %u couleurs justes sur 12\n", exact, colorsExact);
	ASSERT_TRUE_MSG(exact == 15u, "chaque cle est atteinte au bit, dans les trois interpolations");
	ASSERT_TRUE_MSG(colorsExact == 12u, "chaque couleur de cle est rendue");
}

TEST_CASE(NKVFXCoreCurve, C2_BetweenKeys) {
	const float32 t[2] = {0.f, 1.f};
	const float32 v[2] = {0.f, 2.f};
	vfx::NkVfxCurve lin, lis, pal;
	SetKeys(lin, vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, t, v, 2u);
	SetKeys(lis, vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth, t, v, 2u);
	SetKeys(pal, vfx::NkVfxInterpolation::NK_VfxInterpolation_Step, t, v, 2u);
	const float32 rLin = vfx::NkVfxEvaluate(lin, 0.25f);
	const float32 rLis = vfx::NkVfxEvaluate(lis, 0.25f);
	const float32 rPal = vfx::NkVfxEvaluate(pal, 0.999f);
	NkPrintfOutput("[C2] lineaire(0,25)=%.9g lisse(0,25)=%.9g palier(0,999)=%.9g\n", static_cast<float64>(rLin),
				   static_cast<float64>(rLis), static_cast<float64>(rPal));
	ASSERT_TRUE_MSG(rLin == 0.5f, "lineaire : 0,5 au quart");
	ASSERT_TRUE_MSG(rLis == 0.3125f, "lisse : 0,3125 au quart (smoothstep)");
	ASSERT_TRUE_MSG(rPal == 0.f, "palier : la cle de gauche jusqu'a la suivante");
	ASSERT_TRUE_MSG(rLin != rLis, "NEGATIF : le lineaire n'est pas le lisse");
	// Un zigzag : aucun dépassement, monotone par segment.
	const float32 tz[4] = {0.f, 0.3f, 0.6f, 1.f};
	const float32 vz[4] = {0.f, 5.f, -2.f, 4.f};
	vfx::NkVfxCurve z;
	SetKeys(z, vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth, tz, vz, 4u);
	uint32 faults = 0u;
	float32 before = vfx::NkVfxEvaluate(z, 0.f);
	uint32 segBefore = 0u;
	for (uint32 i = 0; i <= 1000u; ++i) {
		const float32 x = static_cast<float32>(i) / 1000.f;
		const float32 r = vfx::NkVfxEvaluate(z, x);
		uint32 k = 0u;
		while (k < 2u && x >= tz[k + 1u]) {
			++k;
		}
		const float32 lo = vz[k] < vz[k + 1u] ? vz[k] : vz[k + 1u];
		const float32 hi = vz[k] < vz[k + 1u] ? vz[k + 1u] : vz[k];
		if (r < lo || r > hi) {
			++faults;
		}
		if (k == segBefore && i > 0u) {
			const bool rises = vz[k + 1u] > vz[k];
			if (rises ? r < before : r > before) {
				++faults;
			}
		}
		before = r;
		segBefore = k;
	}
	NkPrintfOutput("[C2] zigzag lisse : %u fautes (depassement ou retour) sur 1001 echantillons\n", faults);
	ASSERT_TRUE_MSG(faults == 0u, "lisse : ni depassement ni retour dans un segment");
}

TEST_CASE(NKVFXCoreCurve, C3_Edges) {
	const float32 t[3] = {0.25f, 0.5f, 0.75f};
	const float32 v[3] = {3.f, -1.f, 7.f};
	vfx::NkVfxCurve c;
	SetKeys(c, vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth, t, v, 3u);
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(c, 0.f) == 3.f && vfx::NkVfxEvaluate(c, -1.f) == 3.f, "avant : la premiere cle");
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(c, 1.f) == 7.f && vfx::NkVfxEvaluate(c, 2.f) == 7.f, "apres : la derniere cle");
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(c, BitsToFloat(0x7FC00000u)) == 3.f, "NaN : la premiere cle");
	vfx::NkVfxCurve one;
	SetKeys(one, vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, t + 1, v + 1, 1u);
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(one, 0.f) == -1.f && vfx::NkVfxEvaluate(one, 0.9f) == -1.f, "une cle : partout");
	vfx::NkVfxCurve empty;
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(empty, 0.5f) == 0.f, "aucune cle : 0");
	vfx::NkVfxGradient dv;
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(dv, 0.5f) == 0u, "degrade sans cle : 0");
}

TEST_CASE(NKVFXCoreCurve, C4_Gradient) {
	vfx::NkVfxGradient d;
	d.present = true;
	d.count = 2u;
	d.keys[0].t = 0.f;
	d.keys[0].color = 0x00FF8040u;
	d.keys[1].t = 1.f;
	d.keys[1].color = 0xFF00C0FFu;
	const uint32 mi = vfx::NkVfxEvaluate(d, 0.5f);
	NkPrintfOutput("[C4] lineaire a mi-chemin : %08X (attendu 8080A0A0)\n", mi);
	ASSERT_TRUE_MSG(mi == 0x8080A0A0u, "chaque composante interpolee, arrondie au plus proche");
	d.mode = vfx::NkVfxInterpolation::NK_VfxInterpolation_Step;
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluate(d, 0.5f) == 0x00FF8040u, "palier : la couleur de gauche");
	d.mode = vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear;
	d.keys[0].color = 0x336699FFu;
	d.keys[1].color = 0x33669900u;
	uint32 touchedRgb = 0u;
	uint32 alphaMoves = 0u;
	uint32 before = 0xFFu;
	for (uint32 i = 0; i <= 100u; ++i) {
		const uint32 c = vfx::NkVfxEvaluate(d, static_cast<float32>(i) / 100.f);
		touchedRgb += (c & 0xFFFFFF00u) != 0x33669900u ? 1u : 0u;
		alphaMoves += (c & 0xFFu) != before ? 1u : 0u;
		before = c & 0xFFu;
	}
	NkPrintfOutput("[C4] alpha seul : rgb touche %u fois, alpha change %u fois sur 101\n", touchedRgb, alphaMoves);
	ASSERT_TRUE_MSG(touchedRgb == 0u, "un degrade d'alpha seul ne touche pas le RGB");
	ASSERT_TRUE_MSG(alphaMoves > 50u, "NEGATIF : l'alpha, lui, change");
}

TEST_CASE(NKVFXCoreCurve, C5_Validity) {
	const float32 t[3] = {0.f, 0.5f, 1.f};
	const float32 v[3] = {1.f, 2.f, 3.f};
	vfx::NkVfxCurve good1, good2, good3;
	SetKeys(good1, vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth, t, v, 3u);
	SetKeys(good2, vfx::NkVfxInterpolation::NK_VfxInterpolation_Step, t + 1, v, 1u);
	const float32 t8[8] = {0.f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 1.f};
	const float32 v8[8] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	SetKeys(good3, vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, t8, v8, 8u);
	const uint32 valid = (vfx::NkVfxCurveValid(good1) ? 1u : 0u) + (vfx::NkVfxCurveValid(good2) ? 1u : 0u) +
						 (vfx::NkVfxCurveValid(good3) ? 1u : 0u);
	vfx::NkVfxCurve f[8];
	for (uint32 i = 0; i < 8u; ++i) {
		SetKeys(f[i], vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, t, v, 3u);
	}
	f[0].count = 0u;
	f[1].count = vfx::NK_VFX_KEYS_MAX + 1u;
	f[2].keys[1].t = 0.f;  // 0, 0, 1 : égaux
	f[3].keys[0].t = 0.6f; // décroissants
	f[4].keys[0].t = -0.1f;
	f[5].keys[2].t = 1.5f;
	f[6].keys[1].t = BitsToFloat(0x7FC00000u);
	f[7].mode = static_cast<vfx::NkVfxInterpolation>(3);
	uint32 rejected = 0u;
	for (uint32 i = 0; i < 8u; ++i) {
		if (!vfx::NkVfxCurveValid(f[i])) {
			++rejected;
		} else {
			NkPrintfOutput("[C5] courbe fautive %u acceptee\n", i);
		}
	}
	vfx::NkVfxGradient dg;
	dg.count = 2u;
	dg.keys[0].t = 0.7f;
	dg.keys[1].t = 0.2f;
	NkPrintfOutput("[C5] %u valides sur 3, %u fautives refusees sur 8\n", valid, rejected);
	ASSERT_TRUE_MSG(valid == 3u, "les courbes valides passent");
	ASSERT_TRUE_MSG(rejected == 8u, "chaque faute est refusee");
	ASSERT_TRUE_MSG(!vfx::NkVfxGradientValid(dg), "un degrade aux instants decroissants est refuse");
}

TEST_CASE(NKVFXCoreCurve, C6_Preview) {
	const vfx::NkVfxSystem without = MakeFire();
	const uint32 n0 = vfx::NkVfxSnapshot(without, gA, POINTS);
	ASSERT_TRUE_MSG(n0 > 0u, "l'effet neuf a des points");
	const float32 t1[1] = {0.5f};
	const float32 two[1] = {2.f};
	const float32 zero[1] = {0.f};
	vfx::NkVfxSystem times2 = without;
	SetKeys(times2.emitters[0].sizeCurve, vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth, t1, two, 1u);
	const uint32 n2 = vfx::NkVfxSnapshot(times2, gB, POINTS);
	uint32 doubles = 0u;
	uint32 nonZeroRadii = 0u;
	for (uint32 i = 0; i < n0 && i < n2; ++i) {
		doubles += Bits(gB[i].radius) == Bits(gA[i].radius * 2.f) ? 1u : 0u;
		nonZeroRadii += gA[i].radius > 0.f ? 1u : 0u;
	}
	vfx::NkVfxSystem off = without;
	SetKeys(off.emitters[0].sizeCurve, vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, t1, zero, 1u);
	off.emitters[0].gradient.present = true;
	off.emitters[0].gradient.count = 1u;
	off.emitters[0].gradient.keys[0].t = 0.3f;
	off.emitters[0].gradient.keys[0].color = 0x11223344u;
	const uint32 n3 = vfx::NkVfxSnapshot(off, gB, POINTS);
	uint32 zeroRadii = 0u;
	uint32 colored = 0u;
	uint32 coloredWithout = 0u;
	for (uint32 i = 0; i < n3; ++i) {
		zeroRadii += gB[i].radius == 0.f ? 1u : 0u;
		colored += gB[i].color == 0x11223344u ? 1u : 0u;
	}
	for (uint32 i = 0; i < n0; ++i) {
		coloredWithout += gA[i].color == 0x11223344u ? 1u : 0u;
	}
	NkPrintfOutput("[C6] %u points ; x2 au bit : %u ; eteints : %u/%u ; colores : %u ; sans module : %u rayons > 0, "
				   "%u colores\n",
				   n0, doubles, zeroRadii, n3, colored, nonZeroRadii, coloredWithout);
	ASSERT_TRUE_MSG(n2 == n0 && doubles == n0, "courbeTaille 2 : chaque rayon double au bit");
	ASSERT_TRUE_MSG(n3 == n0 && zeroRadii == n3, "courbeTaille 0 : chaque rayon nul");
	ASSERT_TRUE_MSG(colored == n3, "le degrade donne sa couleur a chaque point");
	ASSERT_TRUE_MSG(nonZeroRadii == n0 && coloredWithout == 0u, "NEGATIF : sans les modules, rien de tout cela");
}
