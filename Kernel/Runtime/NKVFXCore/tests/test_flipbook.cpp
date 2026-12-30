// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// test_flipbook.cpp : le banc des images animées d'une particule (critères I1 à I6).
// (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, 11/12/2026)
// =============================================================================
// LE BANC DES IMAGES ANIMÉES. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce binaire, et une
// contre-épreuve du CODE vit dans NkVfxFlipbook.cpp (NK_WS_MUTATION) :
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

#include "NKCore/Text/NkOutput.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxFlipbook.h"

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

	/// Un mélange de bits, pour fabriquer des tirages variés.
	uint32 Hash(uint32 x) {
		x ^= x >> 16;
		x *= 0x7FEB352Du;
		x ^= x >> 15;
		x *= 0x846CA68Bu;
		x ^= x >> 16;
		return x;
	}

	/// La longueur d'un texte terminé par un zéro.
	uint32 Length(const char *s) {
		uint32 n = 0u;
		while (s[n] != '\0') {
			++n;
		}
		return n;
	}

	/// Une planche présente de `columns` x `rows` cases, réglages par défaut.
	vfx::NkVfxModuleFlipbook MakeFlipbook(uint32 columns, uint32 rows) {
		vfx::NkVfxModuleFlipbook m;
		m.present = true;
		m.columns = columns;
		m.rows = rows;
		return m;
	}

	char gText[8192];
} // namespace

TEST_CASE(NKVFXCoreFlipbook, I1_OverLife) {
	const vfx::NkVfxModuleFlipbook m = MakeFlipbook(4u, 2u);
	const float32 life = 1.6f;
	uint32 exact = vfx::NkVfxFrameAtTime(m, 0.f, life, 0u) == 0u ? 1u : 0u;
	for (uint32 k = 0; k < 8u; ++k) {
		const float32 age = life * (static_cast<float32>(k) + 0.5f) / 8.f;
		const uint32 i = vfx::NkVfxFrameAtTime(m, age, life, 0u);
		exact += i == k ? 1u : 0u;
	}
	exact += vfx::NkVfxFrameAtTime(m, life, life, 0u) == 7u ? 1u : 0u;
	uint32 backtracks = 0u;
	uint32 seen = 0u;
	uint32 before = 0u;
	for (uint32 s = 0; s < 1000u; ++s) {
		const uint32 i = vfx::NkVfxFrameAtTime(m, life * static_cast<float32>(s) / 1000.f, life, 0u);
		backtracks += i < before ? 1u : 0u;
		seen |= 1u << i;
		before = i;
	}
	NkPrintfOutput("[I1] %u justes sur 10, %u reculs, images vues %02X (attendu FF)\n", exact, backtracks, seen);
	ASSERT_TRUE_MSG(exact == 10u, "l'image 0 a la naissance, la k au milieu de sa part, la 7 a la mort");
	ASSERT_TRUE_MSG(backtracks == 0u && seen == 0xFFu, "la suite ne recule pas et montre les 8 images");
}

TEST_CASE(NKVFXCoreFlipbook, I2_FrameRate) {
	vfx::NkVfxModuleFlipbook m = MakeFlipbook(4u, 2u);
	m.frameRate = 10.f;
	const uint32 a = vfx::NkVfxFrameAtTime(m, 0.25f, 5.f, 0u);
	const uint32 b = vfx::NkVfxFrameAtTime(m, 1.f, 5.f, 0u);
	m.loop = false;
	const uint32 c = vfx::NkVfxFrameAtTime(m, 1.f, 5.f, 0u);
	NkPrintfOutput("[I2] 0,25 s : %u ; 1 s en boucle : %u ; 1 s sans boucle : %u\n", a, b, c);
	ASSERT_TRUE_MSG(a == 2u, "10 images/s : la 2 a 0,25 s");
	ASSERT_TRUE_MSG(b == 2u, "en boucle : 10 modulo 8");
	ASSERT_TRUE_MSG(c == 7u, "sans boucle : la derniere");
	ASSERT_TRUE_MSG(b != c, "NEGATIF : la boucle change l'image");
}

TEST_CASE(NKVFXCoreFlipbook, I3_Random) {
	vfx::NkVfxModuleFlipbook m = MakeFlipbook(4u, 2u);
	m.randomStart = true;
	uint32 count[8] = {};
	uint32 changed = 0u;
	for (uint32 p = 0; p < 8000u; ++p) {
		const uint32 t = Hash(p * 0x9E3779B9u + 17u);
		const uint32 i0 = vfx::NkVfxFrameAtTime(m, 0.f, 2.f, t);
		const uint32 i1 = vfx::NkVfxFrameAtTime(m, 1.99f, 2.f, t);
		changed += i0 != i1 ? 1u : 0u;
		++count[i0 < 8u ? i0 : 0u];
	}
	uint32 outside = 0u;
	for (uint32 k = 0; k < 8u; ++k) {
		outside += (count[k] < 800u || count[k] > 1200u) ? 1u : 0u;
	}
	m.randomStart = false;
	uint32 nonZero = 0u;
	for (uint32 p = 0; p < 100u; ++p) {
		nonZero += vfx::NkVfxFrameAtTime(m, 0.f, 2.f, Hash(p)) != 0u ? 1u : 0u;
	}
	NkPrintfOutput("[I3] changees en vie : %u ; comptes %u %u %u %u %u %u %u %u ; hors bornes : %u ; sans hasard non "
				   "nulles : %u\n",
				   changed, count[0], count[1], count[2], count[3], count[4], count[5], count[6], count[7], outside,
				   nonZero);
	ASSERT_TRUE_MSG(changed == 0u, "cadence 0 et hasard : l'image tiree reste toute la vie");
	ASSERT_TRUE_MSG(outside == 0u, "chaque image tiree 1000 +- 20 % fois sur 8000");
	ASSERT_TRUE_MSG(nonZero == 0u, "NEGATIF : sans hasard, toutes commencent a l'image 0");
}

TEST_CASE(NKVFXCoreFlipbook, I4_Cells) {
	const vfx::NkVfxModuleFlipbook m = MakeFlipbook(4u, 2u);
	const vfx::NkVfxFrameRect r = vfx::NkVfxFrameRectOf(m, 5u);
	NkPrintfOutput("[I4] image 5 : (%.9g ; %.9g)-(%.9g ; %.9g)\n", static_cast<float64>(r.u0),
				   static_cast<float64>(r.v0), static_cast<float64>(r.u1), static_cast<float64>(r.v1));
	ASSERT_TRUE_MSG(r.u0 == 0.25f && r.v0 == 0.5f && r.u1 == 0.5f && r.v1 == 1.f, "image 5 de 4 x 2");
	const vfx::NkVfxModuleFlipbook t = MakeFlipbook(3u, 3u);
	uint32 seams = 0u;
	for (uint32 i = 0; i < 9u; ++i) {
		const vfx::NkVfxFrameRect a = vfx::NkVfxFrameRectOf(t, i);
		if (i % 3u != 2u) {
			const vfx::NkVfxFrameRect b = vfx::NkVfxFrameRectOf(t, i + 1u);
			seams += Bits(a.u1) != Bits(b.u0) ? 1u : 0u;
		}
		if (i + 3u < 9u) {
			const vfx::NkVfxFrameRect b = vfx::NkVfxFrameRectOf(t, i + 3u);
			seams += Bits(a.v1) != Bits(b.v0) ? 1u : 0u;
		}
	}
	const vfx::NkVfxFrameRect first = vfx::NkVfxFrameRectOf(t, 0u);
	const vfx::NkVfxFrameRect last = vfx::NkVfxFrameRectOf(t, 8u);
	NkPrintfOutput("[I4] 3 x 3 : %u coutures ; bords %.9g %.9g %.9g %.9g\n", seams, static_cast<float64>(first.u0),
				   static_cast<float64>(first.v0), static_cast<float64>(last.u1), static_cast<float64>(last.v1));
	ASSERT_TRUE_MSG(seams == 0u, "les cases se touchent au bit");
	ASSERT_TRUE_MSG(first.u0 == 0.f && first.v0 == 0.f && last.u1 == 1.f && last.v1 == 1.f,
					"la planche va de 0 a 1 exactement");
	ASSERT_TRUE_MSG(first.u1 != last.u1, "NEGATIF : deux cases differentes n'ont pas le meme bord");
}

TEST_CASE(NKVFXCoreFlipbook, I5_Count) {
	vfx::NkVfxModuleFlipbook m = MakeFlipbook(4u, 4u);
	m.count = 13u;
	uint32 highest = 0u;
	for (uint32 s = 0; s <= 1000u; ++s) {
		const uint32 i = vfx::NkVfxFrameAtTime(m, static_cast<float32>(s) / 1000.f, 1.f, 0u);
		highest = i > highest ? i : highest;
	}
	NkPrintfOutput("[I5] 13 images sur 16 cases : la plus haute montree %u\n", highest);
	ASSERT_TRUE_MSG(highest == 12u, "jamais au-dela de la 12, la 12 a la mort");
	ASSERT_TRUE_MSG(vfx::NkVfxFrameCount(m) == 13u, "13 images jouees");
}

TEST_CASE(NKVFXCoreFlipbook, I6_ValidityAndFormat) {
	vfx::NkVfxModuleFlipbook f[4] = {MakeFlipbook(0u, 2u), MakeFlipbook(2u, 65u), MakeFlipbook(2u, 2u),
									 MakeFlipbook(2u, 2u)};
	f[2].count = 5u;
	f[3].frameRate = BitsToFloat(0x7FC00000u);
	uint32 rejected = 0u;
	for (uint32 i = 0; i < 4u; ++i) {
		rejected += vfx::NkVfxFlipbookValid(f[i]) ? 0u : 1u;
	}
	ASSERT_TRUE_MSG(rejected == 4u, "quatre modules fautifs refuses");
	ASSERT_TRUE_MSG(vfx::NkVfxFlipbookValid(MakeFlipbook(64u, 64u)), "NEGATIF : 64 x 64 passe");

	struct Case {
			const char *text;
			bool read;
			uint32 line;
	};

	const Case cases[6] = {
		{"nkvfx 1\nemetteur nom=a\nimages colonnes=4 lignes=2\nfin\n", false, 3u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=4 lignes=2\nfin\n", true, 0u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=0 lignes=2\nfin\n", false, 3u},
		{"nkvfx 2\nemetteur nom=a\nvie min=1\nimages colonnes=2 lignes=2 nombre=5\nfin\n", false, 4u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=2 lignes=65\nfin\n", false, 3u},
		{"nkvfx 2\nemetteur nom=a\nimages colonnes=8 lignes=8 nombre=64 cadence=24 hasard=oui boucle=non\nfin\n", true,
		 0u}};
	uint32 exact = 0u;
	for (uint32 i = 0; i < 6u; ++i) {
		vfx::NkVfxSystem s;
		vfx::NkVfxFormatError e;
		const bool read = vfx::NkVfxReadText(cases[i].text, Length(cases[i].text), s, &e);
		const bool good = read == cases[i].read && (read ? s.emitters[0].flipbook.present : e.line == cases[i].line);
		exact += good ? 1u : 0u;
		if (!good) {
			NkPrintfOutput("[I6] cas %u : lu=%d ligne=%u raison=%s\n", i, read ? 1 : 0, e.line,
						   e.reason != nullptr ? e.reason : "-");
		}
	}
	vfx::NkVfxSystem s;
	s.emitterCount = 1u;
	s.emitters[0].name[0] = 'a';
	s.emitters[0].flipbook = MakeFlipbook(3u, 2u);
	s.emitters[0].flipbook.frameRate = 12.5f;
	const uint32 n = vfx::NkVfxWriteText(s, gText, sizeof(gText));
	vfx::NkVfxSystem r;
	const bool reread = n > 0u && vfx::NkVfxReadText(gText, n, r);
	s.emitters[0].flipbook.rows = 0u;
	const uint32 n0 = vfx::NkVfxWriteText(s, gText, sizeof(gText));
	NkPrintfOutput("[I6] %u cas de texte justes sur 6 ; aller-retour %d ; module invalide ecrit : %u octets\n", exact,
				   reread ? 1 : 0, n0);
	ASSERT_TRUE_MSG(exact == 6u, "v1 refuse images, v2 l'accepte, ses fautes refusees a leur ligne");
	ASSERT_TRUE_MSG(reread && r.emitters[0].flipbook.present && r.emitters[0].flipbook.columns == 3u &&
						r.emitters[0].flipbook.rows == 2u && Bits(r.emitters[0].flipbook.frameRate) == Bits(12.5f),
					"le module fait l'aller-retour");
	ASSERT_TRUE_MSG(n0 == 0u, "un module invalide ne s'ecrit pas");
}
