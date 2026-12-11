// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_planche.cpp (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, vfx-7, 11/12/2026)
// =============================================================================
// LE BANC DES IMAGES ANIMÉES. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce binaire, et une
// contre-épreuve du CODE vit dans NkVfxPlanche.cpp (NK_WS_MUTATION) :
//   I1 SUR LA VIE (4 x 2, cadence 0) : à l'âge 0 l'image 0, à âge/vie = (k + 0,5) / 8 l'image k, à la mort la 7 ;
//      sur 1 000 âges croissants la suite ne recule jamais et montre les 8 images ; CONTRE-ÉPREUVE :
//      vfx-images-decalee le rougit ;
//   I2 LA CADENCE (10 images/s, 8 images) : 0,25 s -> 2 ; 1 s -> 2 en boucle, 7 sans boucle ; NÉGATIF : boucle et
//      sans boucle diffèrent ;
//   I3 LE HASARD : à cadence 0, l'image tirée est la même de la naissance à la mort ; 8 000 tirages (hachés) donnent
//      chaque image de 1 000 +- 20 % fois ; NÉGATIF : sans hasard, toutes commencent à l'image 0 ;
//   I4 LES CASES : 4 x 2, image 5 -> (0,25 ; 0,5)-(0,5 ; 1) exactement ; 3 x 3 (pas une puissance de deux) : le bord
//      droit d'une case est le bord gauche de la suivante AU BIT, la planche va de 0 à 1 exactement ;
//   I5 NOMBRE (4 x 4, 13 images) : jamais au-delà de la 12, la 12 à la mort ;
//   I6 LA VALIDITÉ ET LE FORMAT : quatre modules fautifs refusés (0 colonne, 65 lignes, nombre > cases, cadence
//      NaN) ; le texte « images » refusé dans un texte v1, accepté en v2 (NÉGATIF), et ses fautes refusées à leur
//      ligne ; un module invalide ne s'écrit pas.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/Text/NkSortie.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxPlanche.h"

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

	uint32 Hacher(uint32 x) {
		x ^= x >> 16;
		x *= 0x7FEB352Du;
		x ^= x >> 15;
		x *= 0x846CA68Bu;
		x ^= x >> 16;
		return x;
	}

	uint32 Longueur(const char *s) {
		uint32 n = 0u;
		while (s[n] != '\0') {
			++n;
		}
		return n;
	}

	vfx::NkVfxModuleImages Planche(uint32 c, uint32 l) {
		vfx::NkVfxModuleImages m;
		m.present = true;
		m.colonnes = c;
		m.lignes = l;
		return m;
	}

	char gTexte[8192];
} // namespace

TEST_CASE(NKVFXCorePlanche, I1_SurLaVie) {
	const vfx::NkVfxModuleImages m = Planche(4u, 2u);
	const float32 vie = 1.6f;
	uint32 justes = vfx::NkVfxImageAuTemps(m, 0.f, vie, 0u) == 0u ? 1u : 0u;
	for (uint32 k = 0; k < 8u; ++k) {
		const float32 age = vie * (static_cast<float32>(k) + 0.5f) / 8.f;
		const uint32 i = vfx::NkVfxImageAuTemps(m, age, vie, 0u);
		justes += i == k ? 1u : 0u;
	}
	justes += vfx::NkVfxImageAuTemps(m, vie, vie, 0u) == 7u ? 1u : 0u;
	uint32 reculs = 0u;
	uint32 vues = 0u;
	uint32 avant = 0u;
	for (uint32 s = 0; s < 1000u; ++s) {
		const uint32 i = vfx::NkVfxImageAuTemps(m, vie * static_cast<float32>(s) / 1000.f, vie, 0u);
		reculs += i < avant ? 1u : 0u;
		vues |= 1u << i;
		avant = i;
	}
	NkPrintfSortie("[I1] %u justes sur 10, %u reculs, images vues %02X (attendu FF)\n", justes, reculs, vues);
	ASSERT_TRUE_MSG(justes == 10u, "l'image 0 a la naissance, la k au milieu de sa part, la 7 a la mort");
	ASSERT_TRUE_MSG(reculs == 0u && vues == 0xFFu, "la suite ne recule pas et montre les 8 images");
}

TEST_CASE(NKVFXCorePlanche, I2_Cadence) {
	vfx::NkVfxModuleImages m = Planche(4u, 2u);
	m.cadence = 10.f;
	const uint32 a = vfx::NkVfxImageAuTemps(m, 0.25f, 5.f, 0u);
	const uint32 b = vfx::NkVfxImageAuTemps(m, 1.f, 5.f, 0u);
	m.boucle = false;
	const uint32 c = vfx::NkVfxImageAuTemps(m, 1.f, 5.f, 0u);
	NkPrintfSortie("[I2] 0,25 s : %u ; 1 s en boucle : %u ; 1 s sans boucle : %u\n", a, b, c);
	ASSERT_TRUE_MSG(a == 2u, "10 images/s : la 2 a 0,25 s");
	ASSERT_TRUE_MSG(b == 2u, "en boucle : 10 modulo 8");
	ASSERT_TRUE_MSG(c == 7u, "sans boucle : la derniere");
	ASSERT_TRUE_MSG(b != c, "NEGATIF : la boucle change l'image");
}

TEST_CASE(NKVFXCorePlanche, I3_Hasard) {
	vfx::NkVfxModuleImages m = Planche(4u, 2u);
	m.hasard = true;
	uint32 compte[8] = {};
	uint32 changees = 0u;
	for (uint32 p = 0; p < 8000u; ++p) {
		const uint32 t = Hacher(p * 0x9E3779B9u + 17u);
		const uint32 i0 = vfx::NkVfxImageAuTemps(m, 0.f, 2.f, t);
		const uint32 i1 = vfx::NkVfxImageAuTemps(m, 1.99f, 2.f, t);
		changees += i0 != i1 ? 1u : 0u;
		++compte[i0 < 8u ? i0 : 0u];
	}
	uint32 hors = 0u;
	for (uint32 k = 0; k < 8u; ++k) {
		hors += (compte[k] < 800u || compte[k] > 1200u) ? 1u : 0u;
	}
	m.hasard = false;
	uint32 nonNulles = 0u;
	for (uint32 p = 0; p < 100u; ++p) {
		nonNulles += vfx::NkVfxImageAuTemps(m, 0.f, 2.f, Hacher(p)) != 0u ? 1u : 0u;
	}
	NkPrintfSortie("[I3] changees en vie : %u ; comptes %u %u %u %u %u %u %u %u ; hors bornes : %u ; sans hasard non "
				   "nulles : %u\n",
				   changees, compte[0], compte[1], compte[2], compte[3], compte[4], compte[5], compte[6], compte[7], hors,
				   nonNulles);
	ASSERT_TRUE_MSG(changees == 0u, "cadence 0 et hasard : l'image tiree reste toute la vie");
	ASSERT_TRUE_MSG(hors == 0u, "chaque image tiree 1000 +- 20 % fois sur 8000");
	ASSERT_TRUE_MSG(nonNulles == 0u, "NEGATIF : sans hasard, toutes commencent a l'image 0");
}

TEST_CASE(NKVFXCorePlanche, I4_Cases) {
	const vfx::NkVfxModuleImages m = Planche(4u, 2u);
	const vfx::NkVfxRectImage r = vfx::NkVfxRectDeImage(m, 5u);
	NkPrintfSortie("[I4] image 5 : (%.9g ; %.9g)-(%.9g ; %.9g)\n", static_cast<float64>(r.u0),
				   static_cast<float64>(r.v0), static_cast<float64>(r.u1), static_cast<float64>(r.v1));
	ASSERT_TRUE_MSG(r.u0 == 0.25f && r.v0 == 0.5f && r.u1 == 0.5f && r.v1 == 1.f, "image 5 de 4 x 2");
	const vfx::NkVfxModuleImages t = Planche(3u, 3u);
	uint32 coutures = 0u;
	for (uint32 i = 0; i < 9u; ++i) {
		const vfx::NkVfxRectImage a = vfx::NkVfxRectDeImage(t, i);
		if (i % 3u != 2u) {
			const vfx::NkVfxRectImage b = vfx::NkVfxRectDeImage(t, i + 1u);
			coutures += Bits(a.u1) != Bits(b.u0) ? 1u : 0u;
		}
		if (i + 3u < 9u) {
			const vfx::NkVfxRectImage b = vfx::NkVfxRectDeImage(t, i + 3u);
			coutures += Bits(a.v1) != Bits(b.v0) ? 1u : 0u;
		}
	}
	const vfx::NkVfxRectImage premiere = vfx::NkVfxRectDeImage(t, 0u);
	const vfx::NkVfxRectImage derniere = vfx::NkVfxRectDeImage(t, 8u);
	NkPrintfSortie("[I4] 3 x 3 : %u coutures ; bords %.9g %.9g %.9g %.9g\n", coutures,
				   static_cast<float64>(premiere.u0), static_cast<float64>(premiere.v0),
				   static_cast<float64>(derniere.u1), static_cast<float64>(derniere.v1));
	ASSERT_TRUE_MSG(coutures == 0u, "les cases se touchent au bit");
	ASSERT_TRUE_MSG(premiere.u0 == 0.f && premiere.v0 == 0.f && derniere.u1 == 1.f && derniere.v1 == 1.f,
					"la planche va de 0 a 1 exactement");
	ASSERT_TRUE_MSG(premiere.u1 != derniere.u1, "NEGATIF : deux cases differentes n'ont pas le meme bord");
}

TEST_CASE(NKVFXCorePlanche, I5_Nombre) {
	vfx::NkVfxModuleImages m = Planche(4u, 4u);
	m.nombre = 13u;
	uint32 maxi = 0u;
	for (uint32 s = 0; s <= 1000u; ++s) {
		const uint32 i = vfx::NkVfxImageAuTemps(m, static_cast<float32>(s) / 1000.f, 1.f, 0u);
		maxi = i > maxi ? i : maxi;
	}
	NkPrintfSortie("[I5] 13 images sur 16 cases : la plus haute montree %u\n", maxi);
	ASSERT_TRUE_MSG(maxi == 12u, "jamais au-dela de la 12, la 12 a la mort");
	ASSERT_TRUE_MSG(vfx::NkVfxImagesTotal(m) == 13u, "13 images jouees");
}

TEST_CASE(NKVFXCorePlanche, I6_ValiditeEtFormat) {
	vfx::NkVfxModuleImages f[4] = {Planche(0u, 2u), Planche(2u, 65u), Planche(2u, 2u), Planche(2u, 2u)};
	f[2].nombre = 5u;
	f[3].cadence = DeBits(0x7FC00000u);
	uint32 refusees = 0u;
	for (uint32 i = 0; i < 4u; ++i) {
		refusees += vfx::NkVfxImagesValide(f[i]) ? 0u : 1u;
	}
	ASSERT_TRUE_MSG(refusees == 4u, "quatre modules fautifs refuses");
	ASSERT_TRUE_MSG(vfx::NkVfxImagesValide(Planche(64u, 64u)), "NEGATIF : 64 x 64 passe");
	struct Cas {
			const char *texte;
			bool lu;
			uint32 ligne;
	};
	const Cas cas[6] = {
		{"nkvfx 1\nemetteur nom=a\nimages colonnes=4 lignes=2\nfin\n", false, 3u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=4 lignes=2\nfin\n", true, 0u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=0 lignes=2\nfin\n", false, 3u},
		{"nkvfx 2\nemetteur nom=a\nvie min=1\nimages colonnes=2 lignes=2 nombre=5\nfin\n", false, 4u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=2 lignes=65\nfin\n", false, 3u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=8 lignes=8 nombre=64 cadence=24 hasard=oui boucle=non\nfin\n", true,
		 0u}};
	uint32 justes = 0u;
	for (uint32 i = 0; i < 6u; ++i) {
		vfx::NkVfxSysteme s;
		vfx::NkVfxErreurFormat e;
		const bool lu = vfx::NkVfxLireTexte(cas[i].texte, Longueur(cas[i].texte), s, &e);
		const bool bon = lu == cas[i].lu && (lu ? s.emetteurs[0].images.present : e.ligne == cas[i].ligne);
		justes += bon ? 1u : 0u;
		if (!bon) {
			NkPrintfSortie("[I6] cas %u : lu=%d ligne=%u raison=%s\n", i, lu ? 1 : 0, e.ligne,
						   e.raison != nullptr ? e.raison : "-");
		}
	}
	vfx::NkVfxSysteme s;
	s.nbEmetteurs = 1u;
	s.emetteurs[0].nom[0] = 'a';
	s.emetteurs[0].images = Planche(3u, 2u);
	s.emetteurs[0].images.cadence = 12.5f;
	const uint32 n = vfx::NkVfxEcrireTexte(s, gTexte, sizeof(gTexte));
	vfx::NkVfxSysteme r;
	const bool relu = n > 0u && vfx::NkVfxLireTexte(gTexte, n, r);
	s.emetteurs[0].images.lignes = 0u;
	const uint32 n0 = vfx::NkVfxEcrireTexte(s, gTexte, sizeof(gTexte));
	NkPrintfSortie("[I6] %u cas de texte justes sur 6 ; aller-retour %d ; module invalide ecrit : %u octets\n", justes,
				   relu ? 1 : 0, n0);
	ASSERT_TRUE_MSG(justes == 6u, "v1 refuse images, v2 l'accepte, ses fautes refusees a leur ligne");
	ASSERT_TRUE_MSG(relu && r.emetteurs[0].images.present && r.emetteurs[0].images.colonnes == 3u &&
						r.emetteurs[0].images.lignes == 2u && Bits(r.emetteurs[0].images.cadence) == Bits(12.5f),
					"le module fait l'aller-retour");
	ASSERT_TRUE_MSG(n0 == 0u, "un module invalide ne s'ecrit pas");
}
