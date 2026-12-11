// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_courbe.cpp (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, vfx-7, 11/12/2026)
// =============================================================================
// LE BANC DES COURBES SUR LA VIE. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce binaire, et deux
// contre-épreuves du CODE vivent dans NkVfxCourbe.cpp (NK_WS_MUTATION) :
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
//   C6 L'APERÇU : courbeTaille constante 2 double chaque rayon AU BIT ; constante 0 les éteint tous ; un dégradé
//      d'une clé donne sa couleur à chaque point ; NÉGATIF : sans les modules, ni rayons nuls ni cette couleur.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/Text/NkSortie.h"
#include "NKVFXCore/NkVfxApercu.h"
#include "NKVFXCore/NkVfxCourbe.h"
#include "NKVFXCore/NkVfxFormat.h"

using namespace nkentseu;

namespace {
	uint32 Bits(float32 x) {
		union {
				float32 f;
				uint32 u;
		} c;
		c.f = x;
		return c.u;
	}

	float32 DeBits(uint32 u) {
		union {
				float32 f;
				uint32 u;
		} c;
		c.u = u;
		return c.f;
	}

	void Poser(vfx::NkVfxCourbe &c, vfx::NkVfxInterpolation mode, const float32 *t, const float32 *v, uint32 nb) {
		c.present = true;
		c.mode = mode;
		c.nb = nb;
		for (uint32 i = 0; i < nb && i < vfx::NK_VFX_CLES_MAX; ++i) {
			c.cles[i].t = t[i];
			c.cles[i].v = v[i];
		}
	}

	constexpr uint32 POINTS = 256u;
	vfx::NkVfxPointApercu gA[POINTS];
	vfx::NkVfxPointApercu gB[POINTS];

	vfx::NkVfxSysteme UnFeu() {
		vfx::NkVfxSysteme s;
		vfx::NkVfxEffetNeuf(s);
		return s;
	}
} // namespace

TEST_CASE(NKVFXCoreCourbe, C1_ClesAuBit) {
	const float32 t[5] = {0.f, 0.2f, 0.5f, 0.75f, 1.f};
	const float32 v[5] = {0.1f, 0.7f, -3.3f, 1e-7f, 123.456f};
	uint32 justes = 0u;
	for (uint32 m = 0; m < 3u; ++m) {
		vfx::NkVfxCourbe c;
		Poser(c, static_cast<vfx::NkVfxInterpolation>(m), t, v, 5u);
		for (uint32 i = 0; i < 5u; ++i) {
			const float32 r = vfx::NkVfxEvaluer(c, t[i]);
			if (Bits(r) == Bits(v[i])) {
				++justes;
			} else {
				NkPrintfSortie("[C1] mode %u cle %u : %.9g au lieu de %.9g\n", m, i, static_cast<float64>(r),
							   static_cast<float64>(v[i]));
			}
		}
	}
	vfx::NkVfxDegrade d;
	d.present = true;
	d.nb = 4u;
	const uint32 couleurs[4] = {0xFFF0A0FFu, 0xFF7A1EC8u, 0x12345678u, 0x6E140000u};
	for (uint32 i = 0; i < 4u; ++i) {
		d.cles[i].t = t[i];
		d.cles[i].couleur = couleurs[i];
	}
	uint32 couleursJustes = 0u;
	for (uint32 m = 0; m < 3u; ++m) {
		d.mode = static_cast<vfx::NkVfxInterpolation>(m);
		for (uint32 i = 0; i < 4u; ++i) {
			couleursJustes += vfx::NkVfxEvaluer(d, t[i]) == couleurs[i] ? 1u : 0u;
		}
	}
	NkPrintfSortie("[C1] %u cles justes sur 15, %u couleurs justes sur 12\n", justes, couleursJustes);
	ASSERT_TRUE_MSG(justes == 15u, "chaque cle est atteinte au bit, dans les trois interpolations");
	ASSERT_TRUE_MSG(couleursJustes == 12u, "chaque couleur de cle est rendue");
}

TEST_CASE(NKVFXCoreCourbe, C2_EntreLesCles) {
	const float32 t[2] = {0.f, 1.f};
	const float32 v[2] = {0.f, 2.f};
	vfx::NkVfxCourbe lin, lis, pal;
	Poser(lin, vfx::NkVfxInterpolation::NK_LINEAIRE, t, v, 2u);
	Poser(lis, vfx::NkVfxInterpolation::NK_LISSE, t, v, 2u);
	Poser(pal, vfx::NkVfxInterpolation::NK_PALIER, t, v, 2u);
	const float32 rLin = vfx::NkVfxEvaluer(lin, 0.25f);
	const float32 rLis = vfx::NkVfxEvaluer(lis, 0.25f);
	const float32 rPal = vfx::NkVfxEvaluer(pal, 0.999f);
	NkPrintfSortie("[C2] lineaire(0,25)=%.9g lisse(0,25)=%.9g palier(0,999)=%.9g\n", static_cast<float64>(rLin),
				   static_cast<float64>(rLis), static_cast<float64>(rPal));
	ASSERT_TRUE_MSG(rLin == 0.5f, "lineaire : 0,5 au quart");
	ASSERT_TRUE_MSG(rLis == 0.3125f, "lisse : 0,3125 au quart (smoothstep)");
	ASSERT_TRUE_MSG(rPal == 0.f, "palier : la cle de gauche jusqu'a la suivante");
	ASSERT_TRUE_MSG(rLin != rLis, "NEGATIF : le lineaire n'est pas le lisse");
	// Un zigzag : aucun dépassement, monotone par segment.
	const float32 tz[4] = {0.f, 0.3f, 0.6f, 1.f};
	const float32 vz[4] = {0.f, 5.f, -2.f, 4.f};
	vfx::NkVfxCourbe z;
	Poser(z, vfx::NkVfxInterpolation::NK_LISSE, tz, vz, 4u);
	uint32 fautes = 0u;
	float32 avant = vfx::NkVfxEvaluer(z, 0.f);
	uint32 segAvant = 0u;
	for (uint32 i = 0; i <= 1000u; ++i) {
		const float32 x = static_cast<float32>(i) / 1000.f;
		const float32 r = vfx::NkVfxEvaluer(z, x);
		uint32 k = 0u;
		while (k < 2u && x >= tz[k + 1u]) {
			++k;
		}
		const float32 lo = vz[k] < vz[k + 1u] ? vz[k] : vz[k + 1u];
		const float32 hi = vz[k] < vz[k + 1u] ? vz[k + 1u] : vz[k];
		if (r < lo || r > hi) {
			++fautes;
		}
		if (k == segAvant && i > 0u) {
			const bool monte = vz[k + 1u] > vz[k];
			if (monte ? r < avant : r > avant) {
				++fautes;
			}
		}
		avant = r;
		segAvant = k;
	}
	NkPrintfSortie("[C2] zigzag lisse : %u fautes (depassement ou retour) sur 1001 echantillons\n", fautes);
	ASSERT_TRUE_MSG(fautes == 0u, "lisse : ni depassement ni retour dans un segment");
}

TEST_CASE(NKVFXCoreCourbe, C3_Bords) {
	const float32 t[3] = {0.25f, 0.5f, 0.75f};
	const float32 v[3] = {3.f, -1.f, 7.f};
	vfx::NkVfxCourbe c;
	Poser(c, vfx::NkVfxInterpolation::NK_LISSE, t, v, 3u);
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(c, 0.f) == 3.f && vfx::NkVfxEvaluer(c, -1.f) == 3.f, "avant : la premiere cle");
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(c, 1.f) == 7.f && vfx::NkVfxEvaluer(c, 2.f) == 7.f, "apres : la derniere cle");
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(c, DeBits(0x7FC00000u)) == 3.f, "NaN : la premiere cle");
	vfx::NkVfxCourbe une;
	Poser(une, vfx::NkVfxInterpolation::NK_LINEAIRE, t + 1, v + 1, 1u);
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(une, 0.f) == -1.f && vfx::NkVfxEvaluer(une, 0.9f) == -1.f, "une cle : partout");
	vfx::NkVfxCourbe vide;
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(vide, 0.5f) == 0.f, "aucune cle : 0");
	vfx::NkVfxDegrade dv;
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(dv, 0.5f) == 0u, "degrade sans cle : 0");
}

TEST_CASE(NKVFXCoreCourbe, C4_Degrade) {
	vfx::NkVfxDegrade d;
	d.present = true;
	d.nb = 2u;
	d.cles[0].t = 0.f;
	d.cles[0].couleur = 0x00FF8040u;
	d.cles[1].t = 1.f;
	d.cles[1].couleur = 0xFF00C0FFu;
	const uint32 mi = vfx::NkVfxEvaluer(d, 0.5f);
	NkPrintfSortie("[C4] lineaire a mi-chemin : %08X (attendu 8080A0A0)\n", mi);
	ASSERT_TRUE_MSG(mi == 0x8080A0A0u, "chaque composante interpolee, arrondie au plus proche");
	d.mode = vfx::NkVfxInterpolation::NK_PALIER;
	ASSERT_TRUE_MSG(vfx::NkVfxEvaluer(d, 0.5f) == 0x00FF8040u, "palier : la couleur de gauche");
	d.mode = vfx::NkVfxInterpolation::NK_LINEAIRE;
	d.cles[0].couleur = 0x336699FFu;
	d.cles[1].couleur = 0x33669900u;
	uint32 rgbTouche = 0u;
	uint32 alphaBouge = 0u;
	uint32 avant = 0xFFu;
	for (uint32 i = 0; i <= 100u; ++i) {
		const uint32 c = vfx::NkVfxEvaluer(d, static_cast<float32>(i) / 100.f);
		rgbTouche += (c & 0xFFFFFF00u) != 0x33669900u ? 1u : 0u;
		alphaBouge += (c & 0xFFu) != avant ? 1u : 0u;
		avant = c & 0xFFu;
	}
	NkPrintfSortie("[C4] alpha seul : rgb touche %u fois, alpha change %u fois sur 101\n", rgbTouche, alphaBouge);
	ASSERT_TRUE_MSG(rgbTouche == 0u, "un degrade d'alpha seul ne touche pas le RGB");
	ASSERT_TRUE_MSG(alphaBouge > 50u, "NEGATIF : l'alpha, lui, change");
}

TEST_CASE(NKVFXCoreCourbe, C5_Validite) {
	const float32 t[3] = {0.f, 0.5f, 1.f};
	const float32 v[3] = {1.f, 2.f, 3.f};
	vfx::NkVfxCourbe bon1, bon2, bon3;
	Poser(bon1, vfx::NkVfxInterpolation::NK_LISSE, t, v, 3u);
	Poser(bon2, vfx::NkVfxInterpolation::NK_PALIER, t + 1, v, 1u);
	const float32 t8[8] = {0.f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 1.f};
	const float32 v8[8] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	Poser(bon3, vfx::NkVfxInterpolation::NK_LINEAIRE, t8, v8, 8u);
	const uint32 valides = (vfx::NkVfxCourbeValide(bon1) ? 1u : 0u) + (vfx::NkVfxCourbeValide(bon2) ? 1u : 0u) +
						   (vfx::NkVfxCourbeValide(bon3) ? 1u : 0u);
	vfx::NkVfxCourbe f[8];
	for (uint32 i = 0; i < 8u; ++i) {
		Poser(f[i], vfx::NkVfxInterpolation::NK_LINEAIRE, t, v, 3u);
	}
	f[0].nb = 0u;
	f[1].nb = vfx::NK_VFX_CLES_MAX + 1u;
	f[2].cles[1].t = 0.f; // 0, 0, 1 : égaux
	f[3].cles[0].t = 0.6f; // décroissants
	f[4].cles[0].t = -0.1f;
	f[5].cles[2].t = 1.5f;
	f[6].cles[1].t = DeBits(0x7FC00000u);
	f[7].mode = static_cast<vfx::NkVfxInterpolation>(3);
	uint32 refusees = 0u;
	for (uint32 i = 0; i < 8u; ++i) {
		if (!vfx::NkVfxCourbeValide(f[i])) {
			++refusees;
		} else {
			NkPrintfSortie("[C5] courbe fautive %u acceptee\n", i);
		}
	}
	vfx::NkVfxDegrade dg;
	dg.nb = 2u;
	dg.cles[0].t = 0.7f;
	dg.cles[1].t = 0.2f;
	NkPrintfSortie("[C5] %u valides sur 3, %u fautives refusees sur 8\n", valides, refusees);
	ASSERT_TRUE_MSG(valides == 3u, "les courbes valides passent");
	ASSERT_TRUE_MSG(refusees == 8u, "chaque faute est refusee");
	ASSERT_TRUE_MSG(!vfx::NkVfxDegradeValide(dg), "un degrade aux instants decroissants est refuse");
}

TEST_CASE(NKVFXCoreCourbe, C6_Apercu) {
	const vfx::NkVfxSysteme sans = UnFeu();
	const uint32 n0 = vfx::NkVfxInstantane(sans, gA, POINTS);
	ASSERT_TRUE_MSG(n0 > 0u, "l'effet neuf a des points");
	const float32 t1[1] = {0.5f};
	const float32 deux[1] = {2.f};
	const float32 zero[1] = {0.f};
	vfx::NkVfxSysteme fois2 = sans;
	Poser(fois2.emetteurs[0].courbeTaille, vfx::NkVfxInterpolation::NK_LISSE, t1, deux, 1u);
	const uint32 n2 = vfx::NkVfxInstantane(fois2, gB, POINTS);
	uint32 doubles = 0u;
	uint32 rayonsNonNuls = 0u;
	for (uint32 i = 0; i < n0 && i < n2; ++i) {
		doubles += Bits(gB[i].rayon) == Bits(gA[i].rayon * 2.f) ? 1u : 0u;
		rayonsNonNuls += gA[i].rayon > 0.f ? 1u : 0u;
	}
	vfx::NkVfxSysteme eteint = sans;
	Poser(eteint.emetteurs[0].courbeTaille, vfx::NkVfxInterpolation::NK_LINEAIRE, t1, zero, 1u);
	eteint.emetteurs[0].degrade.present = true;
	eteint.emetteurs[0].degrade.nb = 1u;
	eteint.emetteurs[0].degrade.cles[0].t = 0.3f;
	eteint.emetteurs[0].degrade.cles[0].couleur = 0x11223344u;
	const uint32 n3 = vfx::NkVfxInstantane(eteint, gB, POINTS);
	uint32 nuls = 0u;
	uint32 colores = 0u;
	uint32 coloresSans = 0u;
	for (uint32 i = 0; i < n3; ++i) {
		nuls += gB[i].rayon == 0.f ? 1u : 0u;
		colores += gB[i].couleur == 0x11223344u ? 1u : 0u;
	}
	for (uint32 i = 0; i < n0; ++i) {
		coloresSans += gA[i].couleur == 0x11223344u ? 1u : 0u;
	}
	NkPrintfSortie("[C6] %u points ; x2 au bit : %u ; eteints : %u/%u ; colores : %u ; sans module : %u rayons > 0, "
				   "%u colores\n",
				   n0, doubles, nuls, n3, colores, rayonsNonNuls, coloresSans);
	ASSERT_TRUE_MSG(n2 == n0 && doubles == n0, "courbeTaille 2 : chaque rayon double au bit");
	ASSERT_TRUE_MSG(n3 == n0 && nuls == n3, "courbeTaille 0 : chaque rayon nul");
	ASSERT_TRUE_MSG(colores == n3, "le degrade donne sa couleur a chaque point");
	ASSERT_TRUE_MSG(rayonsNonNuls == n0 && coloresSans == 0u, "NEGATIF : sans les modules, rien de tout cela");
}
