// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_lumieres_emises.cpp (NKVFX, 10/12/2026, vfx-4)
// =============================================================================
// LE BANC DES LUMIÈRES ÉMISES 3D (NKVFX/NkVfxLumieresEmises), le premier usage de NKVFXCore par NKVFX. Critères ÉCRITS
// AVANT LA MESURE :
//   L1 l'énergie des lumières = celle des braises quand le plafond mord (5 cellules, 2 lumières : 2 rendues, 3
//      fusionnées, écart relatif < 1e-5) ; NÉGATIF dans ce binaire : la même mesure, une lumière retirée, rougit ;
//   L2 les axes : deux braises d'une cellule en (x 0,1 ; z 0,7 ; énergie 1) et (x 0,5 ; z 0,7 ; énergie 3) donnent
//      x = 0,4 et z = 0,7 (< 1e-6) ; CONTRE-ÉPREUVE : NK_WS_MUTATION=vfx-lumieres-axes (x et z échangés) le rougit ;
//   L3 la hauteur pondérée par l'énergie : les mêmes braises aux hauteurs 1 et 3 donnent y = 2,5 (< 1e-5), et non la
//      moyenne simple 2 ; CONTRE-ÉPREUVE : NK_WS_MUTATION=vfx-lumieres-hauteur le rougit ;
//   L4 rien en silence : 1030 braises -> 6 refusées comptées, 1024 retenues, une lumière de 1024 braises ; une braise
//      de hauteur NaN n'entre pas dans la hauteur (y = 2 exactement, fini).
// L1 et L4 comptent ce que le noyau rend (ses propres critères N3 et N5 sont dans NKVFXCore_Tests) ; L2 et L3 jugent ce
// que NKVFX ajoute (le passage du plan (x, z) au noyau, la hauteur), d'où leurs deux mutations dans le produit.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKVFX/NkVfxLumieresEmises.h"

using namespace nkentseu;

namespace {
	float32 AbsF(float32 x) {
		return x < 0.f ? -x : x;
	}

	vfx::NkVfxEmission3D Braise(float32 x, float32 y, float32 z, float32 e) {
		vfx::NkVfxEmission3D m;
		m.x = x;
		m.y = y;
		m.z = z;
		m.r = e;
		m.g = e * 0.5f;
		m.b = e * 0.25f;
		return m;
	}

	float32 EnergieLumieres(const vfx::NkVfxLumiere3D *l, uint32 n) {
		float32 s = 0.f;
		for (uint32 i = 0; i < n; ++i) {
			s += l[i].r + l[i].g + l[i].b;
		}
		return s;
	}

	float32 EnergieBraises(const vfx::NkVfxEmission3D *m, uint32 n) {
		float32 s = 0.f;
		for (uint32 i = 0; i < n; ++i) {
			s += m[i].r + m[i].g + m[i].b;
		}
		return s;
	}

	/// Les braises de L2 et L3 : une cellule, énergies 1 et 3, hauteurs 1 et 3.
	uint32 DeuxBraises(vfx::NkVfxLumiere3D *l) {
		vfx::NkVfxEmission3D m[2] = {Braise(0.1f, 1.f, 0.7f, 1.f), Braise(0.5f, 3.f, 0.7f, 3.f)};
		return vfx::NkVfxLumieresDesBraises(m, 2u, 1.f, l, 4u, nullptr);
	}

	vfx::NkVfxEmission3D gBeaucoup[1030];
} // namespace

TEST_CASE(NKVFXLumieresEmises, L1_EnergieConserveePlafond) {
	vfx::NkVfxEmission3D m[5];
	for (uint32 i = 0; i < 5u; ++i) {
		m[i] = Braise(2.f * static_cast<float32>(i) + 0.5f, 1.f, 0.5f, 1.f + static_cast<float32>(i));
	}
	vfx::NkVfxLumiere3D l[4];
	vfx::NkVfxBilanLumieres3D b;
	const uint32 n = vfx::NkVfxLumieresDesBraises(m, 5u, 1.f, l, 2u, &b);
	const float32 total = EnergieBraises(m, 5u);
	ASSERT_TRUE_MSG(n == 2u && b.lumieres == 2u && b.fusionnees == 3u, "2 lumieres rendues, 3 groupes fusionnes et comptes");
	ASSERT_TRUE_MSG(AbsF(EnergieLumieres(l, n) - total) <= 1e-5f * total, "plafond qui mord : energie conservee");
	// NEGATIF : la meme mesure sur une sortie amputee d'une lumiere doit tomber (le critere voit une perte).
	ASSERT_TRUE_MSG(AbsF(EnergieLumieres(l, n - 1u) - total) > 1e-5f * total, "negatif : une lumiere en moins se voit");
}

TEST_CASE(NKVFXLumieresEmises, L2_AxesDuPlan) {
	vfx::NkVfxLumiere3D l[4];
	const uint32 n = DeuxBraises(l);
	ASSERT_TRUE_MSG(n == 1u, "une cellule, une lumiere");
	ASSERT_TRUE_MSG(AbsF(l[0].x - 0.4f) <= 1e-6f && AbsF(l[0].z - 0.7f) <= 1e-6f, "barycentre x = 0,4 et z = 0,7");
}

TEST_CASE(NKVFXLumieresEmises, L3_HauteurPonderee) {
	vfx::NkVfxLumiere3D l[4];
	const uint32 n = DeuxBraises(l);
	ASSERT_TRUE_MSG(n == 1u, "une cellule, une lumiere");
	ASSERT_TRUE_MSG(AbsF(l[0].y - 2.5f) <= 1e-5f, "hauteur ponderee par l'energie = 2,5 (pas la moyenne simple 2)");
}

TEST_CASE(NKVFXLumieresEmises, L4_RienEnSilence) {
	for (uint32 i = 0; i < 1030u; ++i) {
		gBeaucoup[i] = Braise(0.5f, 2.f, 0.5f, 1.f);
	}
	gBeaucoup[0].y = gBeaucoup[0].y - gBeaucoup[0].y;
	gBeaucoup[0].y = gBeaucoup[0].y / gBeaucoup[0].y; // NaN (0/0), sans bibliotheque
	vfx::NkVfxLumiere3D l[4];
	vfx::NkVfxBilanLumieres3D b;
	const uint32 n = vfx::NkVfxLumieresDesBraises(gBeaucoup, 1030u, 1.f, l, 4u, &b);
	ASSERT_TRUE_MSG(b.refusees == 6u && b.braises == 1024u, "6 braises refusees comptees, 1024 retenues");
	ASSERT_TRUE_MSG(n == 1u && l[0].nb == 1024u, "une lumiere de 1024 braises");
	ASSERT_TRUE_MSG(l[0].y == 2.f, "la braise de hauteur NaN n'entre pas dans la hauteur");
}
