// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// test_format.cpp : le banc du texte .nkvfx, écriture et lecture (critères F1 à F7).
// (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, 11/12/2026)
// =============================================================================
// LE BANC DU FORMAT .nkvfx v1. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce binaire, et deux
// contre-épreuves du CODE vivent dans NkVfxFormat.cpp (variable NK_WS_MUTATION, la même pour tous les bancs) :
//   F1 AU BIT : un système de trois émetteurs aux valeurs retorses (1/3, -0, 1e-7, dénormal, 3,4e38, NaN, infini)
//      écrit puis relu rend chaque champ PORTÉ au bit près (un module absent n'a pas de ligne : ses réglages ne sont
//      pas dans la description) ; NÉGATIF : un seul ulp changé est vu, et « 0.333333 » écrit à la
//      main ne rend pas 1/3 ; CONTRE-ÉPREUVE : vfx-format-six-chiffres le rougit ;
//   F2 À L'OCTET : écrire(lire(écrire(s))) = écrire(s), mêmes octets ; un texte non canonique (commentaires, espaces,
//      CRLF, clés dans le désordre, « 0.30 », « +20 », « 2e1 ») se lit et se réécrit en la forme canonique, octets
//      différents de l'entrée (la comparaison n'est pas vraie d'avance) ;
//   F3 AU HASARD : 20 000 flottants finis tirés sur tous leurs bits : 0 écart au bit ; dans [1e-6, 1e6], aucun
//      repli sur les bits (le décimal suffit) ; CONTRE-ÉPREUVE : vfx-format-six-chiffres le rougit ;
//   F4 LISIBLE : l'émetteur par défaut s'écrit « vie min=0.6 max=1 » et « direction=1.5707963 » (le décimal le plus
//      court), sans ligne de module absent ;
//   F5 STRICT : onze textes fautifs échouent, chacun à SA ligne, et la sortie revient au défaut ; NÉGATIF : les mêmes
//      textes corrigés passent (le refus vient de la faute) ; CONTRE-ÉPREUVE : vfx-format-laxiste le rougit ;
//   F6 LE TAMPON : capacité juste = texte entier ; un octet de moins = 0 et chaîne vide, rien écrit au-delà de la
//      capacité (sentinelles) ; nom interdit ou trop d'émetteurs = 0.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/Text/NkOutput.h"
#include "NKVFXCore/NkVfxFormat.h"

using namespace nkentseu;

namespace {
	constexpr uint32 BUFFER = 16384u;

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

	/// Donne son nom à un émetteur (tronqué à NK_VFX_NAME_MAX - 1 octets).
	void SetName(vfx::NkVfxEmitter &e, const char *name) {
		uint32 i = 0u;
		for (; name[i] != '\0' && i + 1u < vfx::NK_VFX_NAME_MAX; ++i) {
			e.name[i] = name[i];
		}
		for (; i < vfx::NK_VFX_NAME_MAX; ++i) {
			e.name[i] = '\0';
		}
	}

	/// La longueur d'un texte terminé par un zéro.
	uint32 Length(const char *s) {
		uint32 n = 0u;
		while (s[n] != '\0') {
			++n;
		}
		return n;
	}

	/// Vrai si `pattern` apparaît dans `text`.
	bool Contains(const char *text, const char *pattern) {
		const uint32 n = Length(pattern);
		for (const char *p = text; *p != '\0'; ++p) {
			uint32 i = 0u;
			while (i < n && p[i] == pattern[i]) {
				++i;
			}
			if (i == n) {
				return true;
			}
		}
		return false;
	}

	/// Un nom dans un tableau de NK_VFX_NAME_MAX octets (la cible d'un sous-émetteur).
	void SetTargetName(char *dst, const char *name) {
		uint32 i = 0u;
		for (; name[i] != '\0' && i + 1u < vfx::NK_VFX_NAME_MAX; ++i) {
			dst[i] = name[i];
		}
		for (; i < vfx::NK_VFX_NAME_MAX; ++i) {
			dst[i] = '\0';
		}
	}

	/// Chaque champ de l'émetteur k reçoit une valeur différente du défaut (et des autres émetteurs).
	void Fill(vfx::NkVfxEmitter &e, uint32 k) {
		const float32 f = static_cast<float32>(k + 1u);
		e.spawnRate = 12.5f * f;
		e.duration = 1.f / 3.f;
		e.burst = 7u + k;
		e.loop = (k % 2u) == 0u;
		e.zone = static_cast<vfx::NkVfxZone>((k + 1u) % 4u);
		e.zoneRadius = 0.1f * f;
		e.zoneWidth = 1e-7f * f;
		e.minLife = 0.35f;
		e.maxLife = 2.75f * f;
		e.minSpeed = -0.f;
		e.maxSpeed = 123456.789f;
		e.direction = 1.5707963f;
		e.spread = BitsToFloat(1u + k); // dénormal
		e.gravity = -9.81f;
		e.drag = 3.4e38f;
		e.startSize = 0.2f / f;
		e.endSize = 1.17549435e-38f; // plus petit normal
		e.startColor = 0xFF9A48FFu - k;
		e.midColor = 0x00000000u + k;
		e.endColor = 0x12345678u;
		e.shape = static_cast<vfx::NkVfxShape>((k + 2u) % 4u);
		e.additive = (k % 2u) == 1u;
		e.seed = 0xFFFFFFFFu - k;
		e.maxParticles = 64u * (k + 1u);
		e.trail.present = k != 1u;
		e.trail.points = 9u + k;
		e.trail.interval = 0.016666668f;
		e.trail.width = 0.7f;
		e.trail.opacity = BitsToFloat(0x7FC00000u); // NaN
		e.light.present = k != 2u;
		e.light.intensity = 0.06f * f;
		e.light.range = BitsToFloat(0x7F800000u); // infini
		e.light.attenuation = 2.5f;
		e.light.cell = 0.65f;
		e.light.maxGroups = 3u + k;
		e.light.color = 0xFFC080FFu;
		e.light.heat = 0.123456789f;
		e.light.halo = 1e-6f * f;
		e.distortion.present = k != 0u;
		e.distortion.strength = 0.04f * f;
		e.distortion.length = 0.31f;
		e.distortion.speed = 0.95f;
		e.distortion.edge = 0.55f;
		e.distortion.step = 0.061f;
		e.distortion.seed = 42u + k;
		e.distortion.followsEmitter = (k % 2u) == 1u;
		// (v2) Les courbes, présentes selon l'émetteur, aux instants et valeurs retorses.
		e.sizeCurve.present = k != 2u;
		e.sizeCurve.mode = static_cast<vfx::NkVfxInterpolation>(k % 3u);
		e.sizeCurve.count = 3u + k;
		for (uint32 i = 0; i < e.sizeCurve.count; ++i) {
			e.sizeCurve.keys[i].t = static_cast<float32>(i) / static_cast<float32>(e.sizeCurve.count - 1u);
			e.sizeCurve.keys[i].v = 1.f / 3.f + static_cast<float32>(i) * f;
		}
		e.speedCurve.present = k != 0u;
		e.speedCurve.mode = vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth;
		e.speedCurve.count = 1u;
		e.speedCurve.keys[0].t = 0.5f;
		e.speedCurve.keys[0].v = BitsToFloat(0x7FC00000u); // NaN
		e.rotationCurve.present = true;
		e.rotationCurve.mode = vfx::NkVfxInterpolation::NK_VfxInterpolation_Step;
		e.rotationCurve.count = vfx::NK_VFX_KEYS_MAX;
		for (uint32 i = 0; i < vfx::NK_VFX_KEYS_MAX; ++i) {
			e.rotationCurve.keys[i].t = BitsToFloat(i * 3u); // 0 puis des dénormaux croissants
			e.rotationCurve.keys[i].v = -1e-7f * static_cast<float32>(i + k);
		}
		e.gradient.present = k != 1u;
		e.gradient.mode = vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear;
		e.gradient.count = 2u + k;
		for (uint32 i = 0; i < e.gradient.count; ++i) {
			e.gradient.keys[i].t = static_cast<float32>(i) / static_cast<float32>(e.gradient.count - 1u);
			e.gradient.keys[i].color = 0x01020304u * (i + 1u) + k;
		}
		// (v2) La planche d'images.
		e.flipbook.present = k != 0u;
		e.flipbook.columns = 2u + k;
		e.flipbook.rows = 64u;
		e.flipbook.count = 5u + k;
		e.flipbook.frameRate = 1.f / 3.f;
		e.flipbook.randomStart = (k % 2u) == 1u;
		e.flipbook.loop = k == 2u;
		// (v2) Les sous-émetteurs : flammes -> braises à la mort, braises -> fumée à la naissance (une chaîne).
		e.subOnDeath.present = k == 0u;
		SetTargetName(e.subOnDeath.target, "braises");
		e.subOnDeath.count = 64u;
		e.subOnDeath.chance = 1.f / 3.f;
		e.subOnDeath.inheritVelocity = -0.f;
		e.subOnBirth.present = k == 1u;
		SetTargetName(e.subOnBirth.target, "fumée-légère");
		e.subOnBirth.count = 1u;
		e.subOnBirth.chance = 0.f;
		e.subOnBirth.inheritVelocity = 1e-7f;
		// (v2, point 4) Ce que les presets d'Unkeny règlent en plus.
		e.gravityX = -0.15f * f;
		e.offsetX = 1e-7f;
		e.offsetY = -2.5f * f;
		e.wind.present = k != 1u;
		e.wind.influence = 0.55f;
		e.wind.gust = 9.f * f;
		e.lighting.present = k != 0u;
		e.lighting.color = 0xFFB060FFu - k;
		e.lighting.intensity = 2.5f;
		e.lighting.range = 8.f * f;
		e.lighting.flicker = 0.3f;
		e.lighting.shadows = (k % 2u) == 0u;
	}

	/// Le système d'essai de F1 : des émetteurs aux valeurs retorses.
	vfx::NkVfxSystem Example() {
		vfx::NkVfxSystem s;
		s.seed = 20261211u;
		s.cap = 4096u;
		s.space = vfx::NkVfxSpace::NK_VfxSpace_Local;
		s.dimension = vfx::NkVfxDimension::NK_VfxDimension_25D;
		s.emitterCount = 3u;
		const char *names[3] = {"flammes", "braises", "fumée-légère"};
		for (uint32 k = 0; k < 3u; ++k) {
			Fill(s.emitters[k], k);
			SetName(s.emitters[k], names[k]);
		}
		return s;
	}

#define NK_DIFF_R(x)                                                                                                   \
	if (Bits(a.x) != Bits(b.x)) {                                                                                      \
		return #x;                                                                                                     \
	}
#define NK_DIFF_V(x)                                                                                                   \
	if (a.x != b.x) {                                                                                                  \
		return #x;                                                                                                     \
	}

	// Une comparaison par ligne : clang-format recollerait ces macros sans point-virgule, on l'arrête ici.
	// clang-format off
	/// Le nom du premier champ qui diffère (au bit pour les flottants), nullptr si tout est égal.
	const char *Difference(const vfx::NkVfxEmitter &a, const vfx::NkVfxEmitter &b) {
		for (uint32 i = 0; i < vfx::NK_VFX_NAME_MAX; ++i) {
			NK_DIFF_V(name[i])
		}
		NK_DIFF_R(spawnRate)
		NK_DIFF_R(duration)
		NK_DIFF_V(burst)
		NK_DIFF_V(loop)
		NK_DIFF_V(zone)
		NK_DIFF_R(zoneRadius)
		NK_DIFF_R(zoneWidth)
		NK_DIFF_R(minLife)
		NK_DIFF_R(maxLife)
		NK_DIFF_R(minSpeed)
		NK_DIFF_R(maxSpeed)
		NK_DIFF_R(direction)
		NK_DIFF_R(spread)
		NK_DIFF_R(gravity)
		NK_DIFF_R(drag)
		NK_DIFF_R(startSize)
		NK_DIFF_R(endSize)
		NK_DIFF_V(startColor)
		NK_DIFF_V(midColor)
		NK_DIFF_V(endColor)
		NK_DIFF_V(shape)
		NK_DIFF_V(additive)
		NK_DIFF_V(seed)
		NK_DIFF_V(maxParticles)
		// Un module ABSENT ne porte rien dans la description (pas de ligne) : seuls ses réglages présents comptent.
		NK_DIFF_V(trail.present)
		if (a.trail.present) {
			NK_DIFF_V(trail.points)
			NK_DIFF_R(trail.interval)
			NK_DIFF_R(trail.width)
			NK_DIFF_R(trail.opacity)
		}
		NK_DIFF_V(light.present)
		if (a.light.present) {
			NK_DIFF_R(light.intensity)
			NK_DIFF_R(light.range)
			NK_DIFF_R(light.attenuation)
			NK_DIFF_R(light.cell)
			NK_DIFF_V(light.maxGroups)
			NK_DIFF_V(light.color)
			NK_DIFF_R(light.heat)
			NK_DIFF_R(light.halo)
		}
		NK_DIFF_V(distortion.present)
		if (a.distortion.present) {
			NK_DIFF_R(distortion.strength)
			NK_DIFF_R(distortion.length)
			NK_DIFF_R(distortion.speed)
			NK_DIFF_R(distortion.edge)
			NK_DIFF_R(distortion.step)
			NK_DIFF_V(distortion.seed)
			NK_DIFF_V(distortion.followsEmitter)
		}
		// (v2) Les courbes : seules les clés portées comptent.
#define NK_DIFF_CURVE(c)                                                                                               \
	NK_DIFF_V(c.present)                                                                                               \
	if (a.c.present) {                                                                                                 \
		NK_DIFF_V(c.mode)                                                                                              \
		NK_DIFF_V(c.count)                                                                                             \
		for (uint32 i = 0; i < a.c.count && i < vfx::NK_VFX_KEYS_MAX; ++i) {                                           \
			NK_DIFF_R(c.keys[i].t)                                                                                     \
			NK_DIFF_R(c.keys[i].v)                                                                                     \
		}                                                                                                              \
	}
		NK_DIFF_CURVE(speedCurve)
		NK_DIFF_CURVE(rotationCurve)
		NK_DIFF_CURVE(sizeCurve)
#undef NK_DIFF_CURVE
		NK_DIFF_V(gradient.present)
		if (a.gradient.present) {
			NK_DIFF_V(gradient.mode)
			NK_DIFF_V(gradient.count)
			for (uint32 i = 0; i < a.gradient.count && i < vfx::NK_VFX_KEYS_MAX; ++i) {
				NK_DIFF_R(gradient.keys[i].t)
				NK_DIFF_V(gradient.keys[i].color)
			}
		}
		NK_DIFF_V(flipbook.present)
		if (a.flipbook.present) {
			NK_DIFF_V(flipbook.columns)
			NK_DIFF_V(flipbook.rows)
			NK_DIFF_V(flipbook.count)
			NK_DIFF_R(flipbook.frameRate)
			NK_DIFF_V(flipbook.randomStart)
			NK_DIFF_V(flipbook.loop)
		}
#define NK_DIFF_SUB(m)                                                                                                 \
	NK_DIFF_V(m.present)                                                                                               \
	if (a.m.present) {                                                                                                 \
		for (uint32 i = 0; i < vfx::NK_VFX_NAME_MAX; ++i) {                                                            \
			NK_DIFF_V(m.target[i])                                                                                     \
		}                                                                                                              \
		NK_DIFF_V(m.count)                                                                                             \
		NK_DIFF_R(m.chance)                                                                                            \
		NK_DIFF_R(m.inheritVelocity)                                                                                   \
	}
		NK_DIFF_SUB(subOnBirth)
		NK_DIFF_SUB(subOnDeath)
#undef NK_DIFF_SUB
		NK_DIFF_R(gravityX)
		NK_DIFF_R(offsetX)
		NK_DIFF_R(offsetY)
		NK_DIFF_V(wind.present)
		if (a.wind.present) {
			NK_DIFF_R(wind.influence)
			NK_DIFF_R(wind.gust)
		}
		NK_DIFF_V(lighting.present)
		if (a.lighting.present) {
			NK_DIFF_V(lighting.color)
			NK_DIFF_R(lighting.intensity)
			NK_DIFF_R(lighting.range)
			NK_DIFF_R(lighting.flicker)
			NK_DIFF_V(lighting.shadows)
		}
		return nullptr;
	}

	/// Le premier champ qui diffère entre deux systèmes, ou nul s'ils sont égaux.
	const char *Difference(const vfx::NkVfxSystem &a, const vfx::NkVfxSystem &b) {
		NK_DIFF_V(seed)
		NK_DIFF_V(cap)
		NK_DIFF_V(space)
		NK_DIFF_V(dimension)
		NK_DIFF_V(emitterCount)
		for (uint32 k = 0; k < a.emitterCount && k < vfx::NK_VFX_EMITTERS_MAX; ++k) {
			const char *d = Difference(a.emitters[k], b.emitters[k]);
			if (d != nullptr) {
				return d;
			}
		}
		return nullptr;
	}

	// clang-format on
#undef NK_DIFF_R
#undef NK_DIFF_V

	/// Vrai si deux textes ont la même longueur et les mêmes octets.
	bool SameBytes(const char *a, uint32 na, const char *b, uint32 count) {
		if (na != count) {
			return false;
		}
		for (uint32 i = 0; i < na; ++i) {
			if (a[i] != b[i]) {
				return false;
			}
		}
		return true;
	}

	/// Vrai si `s` est le système par défaut (ce que rend une lecture refusée).
	bool IsDefault(const vfx::NkVfxSystem &s) {
		const vfx::NkVfxSystem d;
		return Difference(s, d) == nullptr && s.emitterCount == 0u;
	}

	char gT1[BUFFER];
	char gT2[BUFFER];
} // namespace

TEST_CASE(NKVFXCoreFormat, F1_RoundTripBitExact) {
	const vfx::NkVfxSystem s = Example();
	const uint32 n = vfx::NkVfxWriteText(s, gT1, BUFFER);
	ASSERT_TRUE_MSG(n > 0u, "le systeme s'ecrit");
	vfx::NkVfxSystem reread;
	vfx::NkVfxFormatError err;
	ASSERT_TRUE_MSG(vfx::NkVfxReadText(gT1, n, reread, &err), "le texte ecrit se relit");
	const char *d = Difference(s, reread);
	if (d != nullptr) {
		NkPrintfOutput("[F1] premier champ different : %s\n", d);
	}
	ASSERT_TRUE_MSG(d == nullptr, "chaque champ revient au bit pres");
	// NÉGATIF 1 : le comparateur voit un seul ulp.
	vfx::NkVfxSystem damaged = reread;
	damaged.emitters[1].light.heat = BitsToFloat(Bits(damaged.emitters[1].light.heat) ^ 1u);
	ASSERT_TRUE_MSG(Difference(s, damaged) != nullptr, "NEGATIF : un ulp change est vu");
	// NÉGATIF 2 : six chiffres écrits à la main ne rendent pas 1/3.
	const char *t = "nkvfx 1\nemetteur nom=a\napparition duree=0.333333\nfin\n";
	vfx::NkVfxSystem six;
	ASSERT_TRUE_MSG(vfx::NkVfxReadText(t, Length(t), six), "le texte a six chiffres se lit");
	ASSERT_TRUE_MSG(Bits(six.emitters[0].duration) != Bits(1.f / 3.f), "NEGATIF : 0.333333 n'est pas 1/3 au bit");
}

TEST_CASE(NKVFXCoreFormat, F2_RoundTripByteExact) {
	const vfx::NkVfxSystem s = Example();
	const uint32 n1 = vfx::NkVfxWriteText(s, gT1, BUFFER);
	vfx::NkVfxSystem reread;
	ASSERT_TRUE_MSG(n1 > 0u && vfx::NkVfxReadText(gT1, n1, reread), "ecrit puis relu");
	const uint32 n2 = vfx::NkVfxWriteText(reread, gT2, BUFFER);
	ASSERT_TRUE_MSG(SameBytes(gT1, n1, gT2, n2), "ecrire(lire(ecrire(s))) = ecrire(s), memes octets");
	// Un texte non canonique : il se lit, et sa réécriture est la forme canonique des mêmes valeurs.
	const char *freeText = "# un feu ecrit a la main\r\n"
						   "nkvfx   1\r\n"
						   "\r\n"
						   "emetteur   nom=feu    # le nom\r\n"
						   "\tvie max=1 min=0.60\r\n"
						   "apparition debit=+20 duree=1e0 rafale=0\r\n"
						   "lumiere halo=0 intensite=0.06  groupes=6\r\n"
						   "mouvement dispersion=0.30 direction=1.5707963\r\n"
						   "taille debut=2e-1 fin=0.05\r\n"
						   "fin\r\n";
	vfx::NkVfxSystem read;
	vfx::NkVfxFormatError err;
	const bool ok = vfx::NkVfxReadText(freeText, Length(freeText), read, &err);
	if (!ok) {
		NkPrintfOutput("[F2] refus ligne %u : %s\n", err.line, err.reason != nullptr ? err.reason : "?");
	}
	ASSERT_TRUE_MSG(ok, "le texte non canonique se lit");
	vfx::NkVfxSystem expected;
	expected.emitterCount = 1u;
	SetName(expected.emitters[0], "feu");
	expected.emitters[0].light.present = true;
	ASSERT_TRUE_MSG(Difference(read, expected) == nullptr, "le texte libre donne les valeurs attendues");
	const uint32 nl = vfx::NkVfxWriteText(read, gT1, BUFFER);
	const uint32 na = vfx::NkVfxWriteText(expected, gT2, BUFFER);
	ASSERT_TRUE_MSG(nl > 0u && SameBytes(gT1, nl, gT2, na), "sa reecriture est la forme canonique");
	ASSERT_TRUE_MSG(!SameBytes(gT1, nl, freeText, Length(freeText)),
					"NEGATIF : l'entree libre n'est pas deja canonique");
}

TEST_CASE(NKVFXCoreFormat, F3_RandomFloats) {
	uint32 x = 0x9E3779B9u;
	uint32 gaps = 0u;
	uint32 fallbacksUseful = 0u;
	uint32 drawn = 0u;
	vfx::NkVfxSystem s;
	s.emitterCount = 1u;
	SetName(s.emitters[0], "h");
	while (drawn < 20000u) {
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		if ((x & 0x7F800000u) == 0x7F800000u) {
			continue; // NaN et infinis : couverts par F1
		}
		++drawn;
		const float32 v = BitsToFloat(x);
		s.emitters[0].spawnRate = v;
		const uint32 n = vfx::NkVfxWriteText(s, gT1, BUFFER);
		vfx::NkVfxSystem reread;
		if (n == 0u || !vfx::NkVfxReadText(gT1, n, reread) || Bits(reread.emitters[0].spawnRate) != x) {
			++gaps;
			continue;
		}
		const float32 a = v < 0.f ? -v : v;
		if (a >= 1e-6f && a <= 1e6f && Contains(gT1, "debit=b")) {
			++fallbacksUseful;
		}
	}
	NkPrintfOutput("[F3] %u tires, %u ecarts au bit, %u replis sur les bits dans [1e-6, 1e6]\n", drawn, gaps,
				   fallbacksUseful);
	ASSERT_TRUE_MSG(gaps == 0u, "aucun flottant ne change au bit");
	ASSERT_TRUE_MSG(fallbacksUseful == 0u, "le decimal suffit dans [1e-6, 1e6]");
}

TEST_CASE(NKVFXCoreFormat, F4_Readable) {
	vfx::NkVfxSystem s;
	s.emitterCount = 1u;
	SetName(s.emitters[0], "feu");
	const uint32 n = vfx::NkVfxWriteText(s, gT1, BUFFER);
	ASSERT_TRUE_MSG(n > 0u, "le systeme par defaut s'ecrit");
	ASSERT_TRUE_MSG(Contains(gT1, "nkvfx 2\nsysteme graine=1 plafond=1024 espace=monde dimension=2d\n"), "en-tete");
	ASSERT_TRUE_MSG(!Contains(gT1, "courbe") && !Contains(gT1, "degrade"), "(v2) aucune ligne de courbe absente");
	ASSERT_TRUE_MSG(Contains(gT1, "\nvie min=0.6 max=1\n"), "vie min=0.6 max=1");
	ASSERT_TRUE_MSG(Contains(gT1, " direction=1.5707963 dispersion=0.3 "), "le decimal le plus court");
	ASSERT_TRUE_MSG(!Contains(gT1, "trainee") && !Contains(gT1, "lumiere") && !Contains(gT1, "distorsion"),
					"aucune ligne de module absent");
	ASSERT_TRUE_MSG(Contains(gT1, "\nfin\n"), "l'emetteur se clot");
}

TEST_CASE(NKVFXCoreFormat, F5_Strict) {
	struct Case {
			const char *bad;
			const char *good;
			uint32 line;
	};

	static char fresh[1024];
	{
		uint32 k = 0u;
		const char *head = "nkvfx 1\n";
		for (uint32 i = 0; head[i] != '\0'; ++i) {
			fresh[k++] = head[i];
		}
		for (uint32 e = 0; e < 9u; ++e) {
			const char *l = "emetteur nom=e";
			for (uint32 i = 0; l[i] != '\0'; ++i) {
				fresh[k++] = l[i];
			}
			fresh[k++] = static_cast<char>('0' + e);
			const char *f = "\nfin\n";
			for (uint32 i = 0; f[i] != '\0'; ++i) {
				fresh[k++] = f[i];
			}
		}
		fresh[k] = '\0';
	}
	const Case cases[11] = {
		{"", "nkvfx 1\n", 0u},
		{"nkvfx 3\n", "nkvfx 2\n", 1u}, // la v2 se lit désormais : la version inconnue est la 3
		{"nkvfx 1\nemetteur nom=a\napparition debi=3\nfin\n", "nkvfx 1\nemetteur nom=a\napparition debit=3\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\nvie min=0,6\nfin\n", "nkvfx 1\nemetteur nom=a\nvie min=0.6\nfin\n", 3u},
		{"nkvfx 1\nvie min=0.6\n", "nkvfx 1\nemetteur nom=a\nvie min=0.6\nfin\n", 2u},
		{"nkvfx 1\nemetteur nom=a\n", "nkvfx 1\nemetteur nom=a\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\ncouleur debut=FFFFFFF\nfin\n",
		 "nkvfx 1\nemetteur nom=a\ncouleur debut=FFFFFFFF\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\napparition boucle=peut-etre\nfin\n",
		 "nkvfx 1\nemetteur nom=a\napparition boucle=non\nfin\n", 3u},
		{fresh, "nkvfx 1\nemetteur nom=a\nfin\nemetteur nom=b\nfin\n", 18u},
		{"nkvfx 1\nemetteur\nfin\n", "nkvfx 1\nemetteur nom=x\nfin\n", 2u},
		{"nkvfx 1\nemetteur nom=a\ndebit=3\nfin\n", "nkvfx 1\nemetteur nom=a\napparition debit=3\nfin\n", 3u}};
	uint32 rejectionsExact = 0u;
	uint32 fixedRead = 0u;
	for (uint32 i = 0; i < 11u; ++i) {
		vfx::NkVfxSystem s = Example(); // une sortie déjà remplie : elle doit revenir au défaut
		vfx::NkVfxFormatError err;
		const bool read = vfx::NkVfxReadText(cases[i].bad, Length(cases[i].bad), s, &err);
		const bool good = !read && err.line == cases[i].line && err.reason != nullptr && IsDefault(s);
		if (good) {
			++rejectionsExact;
		} else {
			NkPrintfOutput("[F5] cas %u : lu=%d ligne=%u (attendu %u) raison=%s defaut=%d\n", i, read ? 1 : 0, err.line,
						   cases[i].line, err.reason != nullptr ? err.reason : "-", IsDefault(s) ? 1 : 0);
		}
		vfx::NkVfxSystem c;
		if (vfx::NkVfxReadText(cases[i].good, Length(cases[i].good), c)) {
			++fixedRead;
		} else {
			NkPrintfOutput("[F5] cas %u corrige refuse\n", i);
		}
	}
	NkPrintfOutput("[F5] %u refus a la bonne ligne sur 11, %u corriges lus sur 11\n", rejectionsExact, fixedRead);
	ASSERT_TRUE_MSG(rejectionsExact == 11u, "chaque faute est refusee a sa ligne, sortie remise au defaut");
	ASSERT_TRUE_MSG(fixedRead == 11u, "NEGATIF : les memes textes corriges passent");
}

TEST_CASE(NKVFXCoreFormat, F6_Buffer) {
	const vfx::NkVfxSystem s = Example();
	const uint32 n = vfx::NkVfxWriteText(s, gT1, BUFFER);
	ASSERT_TRUE_MSG(n > 0u && n + 16u < BUFFER, "reference");
	for (uint32 i = 0; i < BUFFER; ++i) {
		gT2[i] = 0x5A;
	}
	ASSERT_TRUE_MSG(vfx::NkVfxWriteText(s, gT2, n + 1u) == n && SameBytes(gT1, n, gT2, n) && gT2[n] == '\0',
					"capacite juste : le texte entier");
	for (uint32 i = 0; i < BUFFER; ++i) {
		gT2[i] = 0x5A;
	}
	const uint32 tooShort = vfx::NkVfxWriteText(s, gT2, n);
	bool intact = true;
	for (uint32 i = n; i < n + 16u; ++i) {
		intact = intact && gT2[i] == 0x5A;
	}
	ASSERT_TRUE_MSG(tooShort == 0u && gT2[0] == '\0' && intact, "un octet de moins : 0, chaine vide, rien au-dela");
	vfx::NkVfxSystem bad = s;
	SetName(bad.emitters[1], "deux mots");
	ASSERT_TRUE_MSG(vfx::NkVfxWriteText(bad, gT2, BUFFER) == 0u, "nom avec espace refuse");
	bad = s;
	bad.emitterCount = vfx::NK_VFX_EMITTERS_MAX + 1u;
	ASSERT_TRUE_MSG(vfx::NkVfxWriteText(bad, gT2, BUFFER) == 0u, "trop d'emetteurs refuse");
}

// F7 (11/12/2026) LA VERSION 1 SE LIT TOUJOURS, LA VERSION 2 S'ÉCRIT :
//   - un texte v1 CANONIQUE (tel que l'écrivain v1 le rendait, gelé ici) se lit, au bit sur les champs posés ; aucun
//     module de la v2 n'en sort présent ; réécrit, il rend « nkvfx 2 » puis EXACTEMENT le même corps (sans module v2,
//     la v2 n'ajoute aucune ligne) ;
//   - une section ou une clé de la v2 dans un texte « nkvfx 1 » est refusée à sa ligne ; NÉGATIF : le même texte
//     sous « nkvfx 2 » se lit ; CONTRE-ÉPREUVE du code : vfx-format-version-ignoree le rougit ;
//   - six courbes fautives sont refusées à leur ligne (aucune clé, instants décroissants, égaux, > 1, neuf clés, mode
//     inconnu) ; NÉGATIF : corrigées, elles passent ; une courbe invalide ne s'écrit pas (0).
TEST_CASE(NKVFXCoreFormat, F7_VersionOneAndTwo) {
	const char *body =
		"systeme graine=7 plafond=512 espace=local dimension=2.5d\n"
		"emetteur nom=braises graine=3 max=64\n"
		"apparition debit=12.5 duree=0.33333334 rafale=4 boucle=non zone=disque rayon=0.2 largeur=0\n"
		"vie min=0.5 max=1.5\n"
		"mouvement vitesseMin=0.25 vitesseMax=2 direction=1.5707963 dispersion=0.4 gravite=-1.6 frein=1.2\n"
		"taille debut=0.42 fin=0.08\n"
		"couleur debut=FFF0A0FF milieu=FF7A1EC8 fin=6E140000\n"
		"forme type=douce additif=oui\n"
		"lumiere intensite=0.06 portee=1.4 attenuation=2 cellule=0.6 groupes=6 couleur=00000000 chaleur=0.5 "
		"halo=0\n"
		"fin\n";
	// (point 4) Réécrit en v2 : les clés v2 des sections v1 (offsetX, offsetY, gravityX) apparaissent à 0, aucune
	// ligne de plus (aucun module v2 n'est présent).
	const char *body2 =
		"systeme graine=7 plafond=512 espace=local dimension=2.5d\n"
		"emetteur nom=braises graine=3 max=64\n"
		"apparition debit=12.5 duree=0.33333334 rafale=4 boucle=non zone=disque rayon=0.2 largeur=0 "
		"decalageX=0 decalageY=0\n"
		"vie min=0.5 max=1.5\n"
		"mouvement vitesseMin=0.25 vitesseMax=2 direction=1.5707963 dispersion=0.4 gravite=-1.6 frein=1.2 "
		"graviteX=0\n"
		"taille debut=0.42 fin=0.08\n"
		"couleur debut=FFF0A0FF milieu=FF7A1EC8 fin=6E140000\n"
		"forme type=douce additif=oui\n"
		"lumiere intensite=0.06 portee=1.4 attenuation=2 cellule=0.6 groupes=6 couleur=00000000 chaleur=0.5 "
		"halo=0\n"
		"fin\n";
	static char v1[2048];
	static char v2[2048];
	const char *t1 = "nkvfx 1\n";
	const char *t2 = "nkvfx 2\n";
	uint32 n1 = 0u;
	uint32 n2 = 0u;
	for (uint32 i = 0; t1[i] != '\0'; ++i) {
		v1[n1++] = t1[i];
		v2[n2++] = t2[i];
	}
	for (uint32 i = 0; body[i] != '\0'; ++i) {
		v1[n1++] = body[i];
	}
	for (uint32 i = 0; body2[i] != '\0'; ++i) {
		v2[n2++] = body2[i];
	}
	v1[n1] = '\0';
	v2[n2] = '\0';
	vfx::NkVfxSystem s;
	vfx::NkVfxFormatError err;
	const bool read = vfx::NkVfxReadText(v1, n1, s, &err);
	if (!read) {
		NkPrintfOutput("[F7] v1 refuse ligne %u : %s\n", err.line, err.reason != nullptr ? err.reason : "-");
	}
	ASSERT_TRUE_MSG(read, "le texte v1 se lit");
	const vfx::NkVfxEmitter &e = s.emitters[0];
	ASSERT_TRUE_MSG(s.emitterCount == 1u && s.seed == 7u && s.dimension == vfx::NkVfxDimension::NK_VfxDimension_25D,
					"systeme v1");
	ASSERT_TRUE_MSG(Bits(e.duration) == Bits(0.33333334f) && Bits(e.gravity) == Bits(-1.6f) && e.burst == 4u &&
						!e.loop && e.midColor == 0xFF7A1EC8u && e.light.present && !e.trail.present,
					"champs v1 au bit");
	ASSERT_TRUE_MSG(!e.speedCurve.present && !e.rotationCurve.present && !e.sizeCurve.present && !e.gradient.present &&
						!e.flipbook.present && !e.subOnBirth.present && !e.subOnDeath.present && !e.wind.present &&
						!e.lighting.present && e.gravityX == 0.f && e.offsetY == 0.f,
					"aucun module v2 ne sort d'un texte v1");
	const uint32 n = vfx::NkVfxWriteText(s, gT1, BUFFER);
	const bool same = SameBytes(gT1, n, v2, n2);
	if (!same) {
		NkPrintfOutput("[F7] reecrit (%u octets, attendu %u) :\n%s\n", n, n2, gT1);
	}
	ASSERT_TRUE_MSG(same, "reecrit : nkvfx 2 puis le meme corps (cles v2 a 0), octet pour octet");
	ASSERT_TRUE_MSG(!SameBytes(gT1, n, v1, n1), "NEGATIF : l'en-tete, lui, a change");

	// Les sections et clés v2 dans un texte v1.
	struct Case {
			const char *bad;
			const char *good;
			uint32 line;
	};

	const Case cases[9] = {
		// (point 4) une CLÉ v2 dans une section v1, sous un en-tête v1
		{"nkvfx 1\nemetteur nom=a\nmouvement frein=1 graviteX=0.5\nfin\n",
		 "nkvfx 2\nemetteur nom=a\nmouvement frein=1 graviteX=0.5\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\ncourbeTaille mode=lisse cles=0:1,1:0\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ncourbeTaille mode=lisse cles=0:1,1:0\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\ndegrade cles=0:FFFFFFFF\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ndegrade cles=0:FFFFFFFF\nfin\n", 3u},
		{"nkvfx 2\nemetteur nom=a\ncourbeVitesse mode=lineaire\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ncourbeVitesse mode=lineaire cles=0:1\nfin\n", 3u},
		{"nkvfx 2\nemetteur nom=a\ncourbeVitesse cles=0.5:1,0.2:2\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ncourbeVitesse cles=0.2:1,0.5:2\nfin\n", 3u},
		{"nkvfx 2\nemetteur nom=a\nvie min=1\ncourbeRotation cles=0.5:1,0.5:2\nfin\n",
		 "nkvfx 2\nemetteur nom=a\nvie min=1\ncourbeRotation cles=0.5:1,0.6:2\nfin\n", 4u},
		{"nkvfx 2\nemetteur nom=a\ncourbeTaille cles=0:1,1.5:2\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ncourbeTaille cles=0:1,1:2\nfin\n", 3u},
		{"nkvfx 2\nemetteur nom=a\ncourbeTaille cles=0:0,0.1:0,0.2:0,0.3:0,0.4:0,0.5:0,0.6:0,0.7:0,0.8:0\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ncourbeTaille cles=0:0,0.1:0,0.2:0,0.3:0,0.4:0,0.5:0,0.6:0,0.7:0\nfin\n", 3u},
		{"nkvfx 2\nemetteur nom=a\ndegrade mode=cubique cles=0:FFFFFFFF\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ndegrade mode=palier cles=0:FFFFFFFF\nfin\n", 3u}};
	uint32 rejectionsExact = 0u;
	uint32 fixedRead = 0u;
	for (uint32 i = 0; i < 9u; ++i) {
		vfx::NkVfxSystem r = Example();
		vfx::NkVfxFormatError er;
		const bool l = vfx::NkVfxReadText(cases[i].bad, Length(cases[i].bad), r, &er);
		if (!l && er.line == cases[i].line && IsDefault(r)) {
			++rejectionsExact;
		} else {
			NkPrintfOutput("[F7] cas %u : lu=%d ligne=%u (attendu %u) raison=%s\n", i, l ? 1 : 0, er.line,
						   cases[i].line, er.reason != nullptr ? er.reason : "-");
		}
		vfx::NkVfxSystem c;
		if (vfx::NkVfxReadText(cases[i].good, Length(cases[i].good), c)) {
			++fixedRead;
		} else {
			NkPrintfOutput("[F7] cas %u corrige refuse\n", i);
		}
	}
	NkPrintfOutput("[F7] %u refus a la bonne ligne sur 9, %u corriges lus sur 9\n", rejectionsExact, fixedRead);
	ASSERT_TRUE_MSG(rejectionsExact == 9u, "v2 dans un texte v1, courbes fautives : refuses a leur ligne");
	ASSERT_TRUE_MSG(fixedRead == 9u, "NEGATIF : corriges, ils passent");
	vfx::NkVfxSystem invalid = Example();
	invalid.emitters[0].sizeCurve.present = true;
	invalid.emitters[0].sizeCurve.count = 0u;
	ASSERT_TRUE_MSG(vfx::NkVfxWriteText(invalid, gT2, BUFFER) == 0u, "une courbe sans cle ne s'ecrit pas");
}
