// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// test_producer.cpp : le banc du producteur et des sous-émetteurs (critères P1 à P6).
// (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, 11/12/2026)
// =============================================================================
// LE BANC DU PRODUCTEUR ET DES SOUS-ÉMETTEURS. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce
// binaire, et deux contre-épreuves du CODE vivent dans NkVfxProducer.cpp (NK_WS_MUTATION) :
//   P1 DÉTERMINISME AU BIT : trois émetteurs (courbes, planche au hasard, sous-émetteur de mort), 180 pas : Step() x
//   180,
//      Advance(2 pas) x 90 et Advance par tranches de 1, 3 et 2 pas rendent les mêmes particules, champ par champ ;
//      NÉGATIF : une autre graine change au moins une particule ;
//   P2 À LA MORT : dix parents de même vie meurent au même pas ; 40 éclats naissent (4 chacun), chacun EXACTEMENT à la
//      dernière position d'un parent, chaque position 4 fois ; NÉGATIF : chance 0, ou pas de sous-émetteur : aucun
//      éclat ; CONTRE-ÉPREUVE : vfx-sous-muet le rougit ;
//   P3 À LA NAISSANCE : chance 1 : deux fils par parent exactement ; chance 0,5 : un nombre pair de fils, entre 30 et
//      70 % du double des parents, de génération 1 ; chance 0 : aucun ;
//   P4 PLAFONDS COMPTÉS, TIRAGES STABLES : un émetteur plafonné à 20 (vie courte : refus et naissances alternent) ;
//      chaque particule vivante est, au bit, celle de même indice d'une course sans plafond ; tentatives = nées +
//      refusées ; le plafond du système (25) compte ses refus à part ; CONTRE-ÉPREUVE : vfx-producteur-indice-decale
//      le rougit ;
//   P5 COURBES ET PLANCHE PORTÉES : la taille, la couleur, l'angle et l'image de chaque particule sont ceux des
//      courbes, du dégradé et de la planche à son âge, au bit ; une courbe de vitesse nulle FIGE les particules
//      (NÉGATIF : sans elle, elles bougent) ;
//   P6 LE FORMAT DES SOUS-ÉMETTEURS : cible inconnue, soi-même, cycle a -> b -> a, « sousMort » dans un texte v1 :
//      refusés ; une chaîne a -> b -> c se lit et fait l'aller-retour au bit ; un cycle ne s'écrit pas.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/Text/NkOutput.h"
#include "NKVFXCore/NkVfxCurve.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxFlipbook.h"
#include "NKVFXCore/NkVfxProducer.h"

using namespace nkentseu;

namespace {
	constexpr uint32 CAPACITY = 4096u;
	vfx::NkVfxParticle gA[CAPACITY];
	vfx::NkVfxParticle gB[CAPACITY];
	vfx::NkVfxParticle gC[CAPACITY];
	char gText[16384];

	/// Les bits d'un flottant (pour comparer au bit).
	uint32 Bits(float32 x) {
		union {
				float32 f;
				uint32 u;
		} c;

		c.f = x;
		return c.u;
	}

	/// La longueur d'un texte terminé par un zéro.
	uint32 Length(const char *s) {
		uint32 n = 0u;
		while (s[n] != '\0') {
			++n;
		}
		return n;
	}

	/// Copie un nom d'émetteur et remplit le reste de zéros.
	void SetName(char *dst, const char *name) {
		uint32 i = 0u;
		for (; name[i] != '\0' && i + 1u < vfx::NK_VFX_NAME_MAX; ++i) {
			dst[i] = name[i];
		}
		for (; i < vfx::NK_VFX_NAME_MAX; ++i) {
			dst[i] = '\0';
		}
	}

	/// Champ par champ (jamais memcmp : la structure a du bourrage).
	bool EqualParticles(const vfx::NkVfxParticle &a, const vfx::NkVfxParticle &b) {
		return Bits(a.x) == Bits(b.x) && Bits(a.y) == Bits(b.y) && Bits(a.vx) == Bits(b.vx) &&
			   Bits(a.vy) == Bits(b.vy) && Bits(a.age) == Bits(b.age) && Bits(a.life) == Bits(b.life) &&
			   Bits(a.size) == Bits(b.size) && Bits(a.angle) == Bits(b.angle) && a.color == b.color &&
			   a.frame == b.frame && a.draw == b.draw && a.index == b.index && a.emitter == b.emitter &&
			   a.generation == b.generation;
	}

	/// Vrai si deux producteurs ont les mêmes particules, champ par champ.
	bool SameParticles(const vfx::NkVfxProducer &a, const vfx::NkVfxProducer &b) {
		if (a.Count() != b.Count()) {
			return false;
		}
		for (uint32 i = 0; i < a.Count(); ++i) {
			if (!EqualParticles(a.Particles()[i], b.Particles()[i])) {
				return false;
			}
		}
		return true;
	}

	/// Une courbe présente de deux clés : `v0` à la naissance, `v1` à la mort.
	void MakeCurve(vfx::NkVfxCurve &c, vfx::NkVfxInterpolation mode, float32 v0, float32 v1) {
		c.present = true;
		c.mode = mode;
		c.count = 2u;
		c.keys[0].t = 0.f;
		c.keys[0].v = v0;
		c.keys[1].t = 1.f;
		c.keys[1].v = v1;
	}

	/// Trois émetteurs : des flammes aux courbes, des étincelles à planche qui meurent en éclats.
	vfx::NkVfxSystem MakeRichSystem(uint32 seed) {
		vfx::NkVfxSystem s;
		s.seed = seed;
		s.emitterCount = 3u;
		vfx::NkVfxEmitter &f = s.emitters[0];
		SetName(f.name, "flammes");
		f.spawnRate = 40.f;
		f.zone = vfx::NkVfxZone::NK_VfxZone_Disc;
		f.zoneRadius = 0.2f;
		f.gravity = -1.5f;
		f.drag = 0.8f;
		MakeCurve(f.sizeCurve, vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth, 0.5f, 2.f);
		MakeCurve(f.speedCurve, vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, 1.f, 0.25f);
		MakeCurve(f.rotationCurve, vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear, 0.f, 3.f);
		f.gradient.present = true;
		f.gradient.count = 2u;
		f.gradient.keys[0].t = 0.f;
		f.gradient.keys[0].color = 0xFFF0A0FFu;
		f.gradient.keys[1].t = 1.f;
		f.gradient.keys[1].color = 0x6E140000u;
		vfx::NkVfxEmitter &e = s.emitters[1];
		SetName(e.name, "etincelles");
		e.spawnRate = 12.f;
		e.minLife = 0.3f;
		e.maxLife = 0.7f;
		e.minSpeed = 2.f;
		e.maxSpeed = 4.f;
		e.spread = 0.8f;
		e.gravity = 6.f;
		e.flipbook.present = true;
		e.flipbook.columns = 4u;
		e.flipbook.rows = 4u;
		e.flipbook.frameRate = 12.f;
		e.flipbook.randomStart = true;
		e.subOnDeath.present = true;
		SetName(e.subOnDeath.target, "eclats");
		e.subOnDeath.count = 3u;
		e.subOnDeath.inheritVelocity = 0.5f;
		vfx::NkVfxEmitter &c = s.emitters[2];
		SetName(c.name, "eclats");
		c.spawnRate = 0.f;
		c.minLife = 0.2f;
		c.maxLife = 0.4f;
		c.spread = 3.1415927f;
		return s;
	}

	/// Un parent et un enfant (sous-émetteur de naissance ou de mort selon `death`).
	vfx::NkVfxSystem MakeFamily(bool death, float32 chance, bool withSub) {
		vfx::NkVfxSystem s;
		s.emitterCount = 2u;
		vfx::NkVfxEmitter &p = s.emitters[0];
		SetName(p.name, "parents");
		vfx::NkVfxEmitter &c = s.emitters[1];
		SetName(c.name, "enfants");
		c.spawnRate = 0.f;
		c.minSpeed = 0.f;
		c.maxSpeed = 0.f;
		c.minLife = 5.f;
		c.maxLife = 5.f;
		vfx::NkVfxModuleSubEmitter &sub = death ? p.subOnDeath : p.subOnBirth;
		sub.present = withSub;
		SetName(sub.target, "enfants");
		sub.chance = chance;
		if (death) {
			p.burst = 10u;
			p.spawnRate = 0.f;
			p.loop = false;
			p.minLife = 0.5f;
			p.maxLife = 0.5f;
			p.minSpeed = 1.f;
			p.maxSpeed = 1.f;
			p.spread = 3.1415927f;
			sub.count = 4u;
		} else {
			p.spawnRate = 60.f;
			p.minLife = 5.f;
			p.maxLife = 5.f;
			sub.count = 2u;
		}
		return s;
	}

	/// Le nombre de particules vivantes de l'émetteur `emitter`.
	uint32 Count(const vfx::NkVfxProducer &p, uint8 emitter) {
		uint32 n = 0u;
		for (uint32 i = 0; i < p.Count(); ++i) {
			n += p.Particles()[i].emitter == emitter ? 1u : 0u;
		}
		return n;
	}
} // namespace

TEST_CASE(NKVFXCoreProducer, P1_BitExactDeterminism) {
	const vfx::NkVfxSystem s = MakeRichSystem(20261211u);
	vfx::NkVfxProducer a, b, c;
	a.Start(s, gA, CAPACITY);
	b.Start(s, gB, CAPACITY);
	c.Start(s, gC, CAPACITY);
	for (uint32 i = 0; i < 180u; ++i) {
		a.Step();
	}
	for (uint32 i = 0; i < 90u; ++i) {
		b.Advance(2.f * vfx::NK_VFX_STEP);
	}
	const float32 slices[3] = {vfx::NK_VFX_STEP, 3.f * vfx::NK_VFX_STEP, 2.f * vfx::NK_VFX_STEP};
	for (uint32 i = 0; c.Stats().steps < 180u && i < 1000u; ++i) {
		c.Advance(slices[i % 3u]);
	}
	const bool ab = SameParticles(a, b);
	const bool ac = SameParticles(a, c);
	const vfx::NkVfxSystem other = MakeRichSystem(7u);
	vfx::NkVfxProducer d;
	d.Start(other, gC, CAPACITY);
	for (uint32 i = 0; i < 180u; ++i) {
		d.Step();
	}
	const bool ad = SameParticles(a, d);
	NkPrintfOutput("[P1] pas %u/%u/%u ; %u particules (%u sous-nees, %u morts) ; 1x2 %d ; tranches %d ; autre graine "
				   "identique %d\n",
				   a.Stats().steps, b.Stats().steps, c.Stats().steps, a.Count(), a.Stats().subBirths, a.Stats().deaths,
				   ab ? 1 : 0, ac ? 1 : 0, ad ? 1 : 0);
	ASSERT_TRUE_MSG(a.Count() > 30u && a.Stats().subBirths > 0u, "l'effet vit, ses eclats naissent");
	ASSERT_TRUE_MSG(b.Stats().steps == 180u && c.Stats().steps == 180u, "180 pas par chaque decoupage");
	ASSERT_TRUE_MSG(ab && ac, "memes particules au bit, quel que soit le decoupage");
	ASSERT_TRUE_MSG(!ad, "NEGATIF : une autre graine change au moins une particule");
}

TEST_CASE(NKVFXCoreProducer, P2_SubEmitterOnDeath) {
	const vfx::NkVfxSystem s = MakeFamily(true, 1.f, true);
	vfx::NkVfxProducer p;
	p.Start(s, gA, CAPACITY);
	float32 x[10] = {};
	float32 y[10] = {};
	uint32 step = 0u;
	p.Step(); // la rafale
	while (Count(p, 0u) == 10u && step < 600u) {
		uint32 k = 0u;
		for (uint32 i = 0; i < p.Count() && k < 10u; ++i) {
			if (p.Particles()[i].emitter == 0u) {
				x[k] = p.Particles()[i].x;
				y[k] = p.Particles()[i].y;
				++k;
			}
		}
		p.Step();
		++step;
	}
	const uint32 shards = Count(p, 1u);
	uint32 inPlace = 0u;
	uint32 perPosition[10] = {};
	for (uint32 i = 0; i < p.Count(); ++i) {
		const vfx::NkVfxParticle &e = p.Particles()[i];
		if (e.emitter != 1u) {
			continue;
		}
		for (uint32 k = 0; k < 10u; ++k) {
			if (Bits(e.x) == Bits(x[k]) && Bits(e.y) == Bits(y[k])) {
				++inPlace;
				++perPosition[k];
				break;
			}
		}
	}
	uint32 four = 0u;
	for (uint32 k = 0; k < 10u; ++k) {
		four += perPosition[k] == 4u ? 1u : 0u;
	}
	uint32 noChance = 0u;
	uint32 noSub = 0u;
	{
		const vfx::NkVfxSystem s0 = MakeFamily(true, 0.f, true);
		const vfx::NkVfxSystem s1 = MakeFamily(true, 1.f, false);
		vfx::NkVfxProducer q, r;
		q.Start(s0, gB, CAPACITY);
		r.Start(s1, gC, CAPACITY);
		for (uint32 i = 0; i < 60u; ++i) {
			q.Step();
			r.Step();
		}
		noChance = q.Stats().subBirths;
		noSub = r.Stats().subBirths;
	}
	NkPrintfOutput(
		"[P2] morts au pas %u ; %u eclats (%u sous-nes), %u a la place d'un parent, %u positions x4 ; chance "
		"0 : %u ; sans sous-emetteur : %u\n",
		step, shards, p.Stats().subBirths, inPlace, four, noChance, noSub);
	ASSERT_TRUE_MSG(shards == 40u && p.Stats().subBirths == 40u, "dix morts, quarante eclats");
	ASSERT_TRUE_MSG(inPlace == 40u && four == 10u, "chaque eclat a la derniere position d'un parent, 4 par parent");
	ASSERT_TRUE_MSG(noChance == 0u && noSub == 0u, "NEGATIF : chance 0 ou sans sous-emetteur, aucun eclat");
}

TEST_CASE(NKVFXCoreProducer, P3_SubEmitterOnBirth) {
	uint32 parents[3] = {};
	uint32 children[3] = {};
	uint32 generationOne = 0u;
	const float32 chances[3] = {1.f, 0.5f, 0.f};
	for (uint32 k = 0; k < 3u; ++k) {
		const vfx::NkVfxSystem s = MakeFamily(false, chances[k], true);
		vfx::NkVfxProducer p;
		p.Start(s, gA, CAPACITY);
		for (uint32 i = 0; i < 120u; ++i) {
			p.Step();
		}
		parents[k] = Count(p, 0u);
		children[k] = Count(p, 1u);
		if (k == 1u) {
			for (uint32 i = 0; i < p.Count(); ++i) {
				generationOne += (p.Particles()[i].emitter == 1u && p.Particles()[i].generation == 1u) ? 1u : 0u;
			}
		}
	}
	NkPrintfOutput(
		"[P3] chance 1 : %u parents %u fils ; 0,5 : %u parents %u fils (%u de generation 1) ; 0 : %u parents "
		"%u fils\n",
		parents[0], children[0], parents[1], children[1], generationOne, parents[2], children[2]);
	ASSERT_TRUE_MSG(parents[0] > 100u && children[0] == 2u * parents[0], "chance 1 : deux fils par parent");
	ASSERT_TRUE_MSG(children[1] % 2u == 0u && children[1] * 10u >= parents[1] * 2u * 3u &&
						children[1] * 10u <= parents[1] * 2u * 7u,
					"chance 0,5 : un nombre pair, entre 30 et 70 % du double");
	ASSERT_TRUE_MSG(generationOne == children[1], "les fils sont de generation 1");
	ASSERT_TRUE_MSG(children[2] == 0u, "NEGATIF : chance 0, aucun fils");
}

TEST_CASE(NKVFXCoreProducer, P4_CapsCountedStableDraws) {
	vfx::NkVfxSystem freeText;
	freeText.emitterCount = 1u;
	SetName(freeText.emitters[0].name, "pluie");
	freeText.emitters[0].spawnRate = 120.f;
	freeText.emitters[0].minLife = 0.2f;
	freeText.emitters[0].maxLife = 0.3f;
	freeText.emitters[0].maxParticles = 1000u;
	vfx::NkVfxSystem bound = freeText;
	bound.emitters[0].maxParticles = 20u;
	vfx::NkVfxProducer a, b;
	a.Start(freeText, gA, CAPACITY);
	b.Start(bound, gB, CAPACITY);
	uint32 found = 0u;
	uint32 checked = 0u;
	for (uint32 step = 0; step < 120u; ++step) {
		a.Step();
		b.Step();
		for (uint32 i = 0; i < b.Count(); ++i) {
			++checked;
			for (uint32 j = 0; j < a.Count(); ++j) {
				if (a.Particles()[j].index == b.Particles()[i].index) {
					found += EqualParticles(a.Particles()[j], b.Particles()[i]) ? 1u : 0u;
					break;
				}
			}
		}
	}
	const bool counts = a.Stats().births == b.Stats().births + b.Stats().rejectedByEmitter;
	vfx::NkVfxSystem tight = freeText;
	tight.cap = 25u;
	vfx::NkVfxProducer c;
	c.Start(tight, gC, CAPACITY);
	uint32 maxAlive = 0u;
	for (uint32 step = 0; step < 120u; ++step) {
		c.Step();
		maxAlive = c.Count() > maxAlive ? c.Count() : maxAlive;
	}
	NkPrintfOutput("[P4] borne : %u refusees, %u nees ; libre : %u nees ; %u/%u particules egales a leur jumelle ; "
				   "plafond 25 : max %u vivantes, %u refusees par le systeme, %u par l'emetteur\n",
				   b.Stats().rejectedByEmitter, b.Stats().births, a.Stats().births, found, checked, maxAlive,
				   c.Stats().rejectedByCap, c.Stats().rejectedByEmitter);
	ASSERT_TRUE_MSG(b.Stats().rejectedByEmitter > 20u && b.Stats().births > 40u, "le plafond mord, puis on renait");
	ASSERT_TRUE_MSG(found == checked && checked > 0u, "chaque particule est sa jumelle sans plafond, au bit");
	ASSERT_TRUE_MSG(counts, "tentatives = nees + refusees");
	ASSERT_TRUE_MSG(maxAlive == 25u && c.Stats().rejectedByCap > 0u && c.Stats().rejectedByEmitter == 0u,
					"le plafond du systeme compte ses refus a part");
}

TEST_CASE(NKVFXCoreProducer, P5_CurvesAndFlipbookCarried) {
	const vfx::NkVfxSystem s = MakeRichSystem(99u);
	vfx::NkVfxProducer p;
	p.Start(s, gA, CAPACITY);
	for (uint32 i = 0; i < 90u; ++i) {
		p.Step();
	}
	uint32 exact = 0u;
	uint32 seen = 0u;
	for (uint32 i = 0; i < p.Count(); ++i) {
		const vfx::NkVfxParticle &q = p.Particles()[i];
		const vfx::NkVfxEmitter &em = s.emitters[q.emitter];
		float32 u = q.age / q.life;
		u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
		float32 size = em.startSize + (em.endSize - em.startSize) * u;
		if (em.sizeCurve.present) {
			size *= vfx::NkVfxEvaluate(em.sizeCurve, u);
		}
		const float32 angle = em.rotationCurve.present ? vfx::NkVfxEvaluate(em.rotationCurve, u) : 0.f;
		const uint32 frame = em.flipbook.present ? vfx::NkVfxFrameAtTime(em.flipbook, q.age, q.life, q.draw) : 0u;
		bool good = Bits(q.size) == Bits(size) && Bits(q.angle) == Bits(angle) && q.frame == frame;
		if (em.gradient.present) {
			good = good && q.color == vfx::NkVfxEvaluate(em.gradient, u);
		}
		exact += good ? 1u : 0u;
		++seen;
	}
	// Une courbe de vitesse nulle fige les particules (zone point : elles restent à l'origine).
	vfx::NkVfxSystem frozenSystem;
	frozenSystem.emitterCount = 1u;
	SetName(frozenSystem.emitters[0].name, "fige");
	frozenSystem.emitters[0].gravity = 3.f;
	vfx::NkVfxSystem movingSystem = frozenSystem;
	MakeCurve(frozenSystem.emitters[0].speedCurve, vfx::NkVfxInterpolation::NK_VfxInterpolation_Step, 0.f, 0.f);
	vfx::NkVfxProducer f, g;
	f.Start(frozenSystem, gB, CAPACITY);
	g.Start(movingSystem, gC, CAPACITY);
	for (uint32 i = 0; i < 30u; ++i) {
		f.Step();
		g.Step();
	}
	uint32 frozenCount = 0u;
	uint32 movedCount = 0u;
	for (uint32 i = 0; i < f.Count(); ++i) {
		frozenCount += (f.Particles()[i].x == 0.f && f.Particles()[i].y == 0.f) ? 1u : 0u;
	}
	for (uint32 i = 0; i < g.Count(); ++i) {
		movedCount += (g.Particles()[i].x != 0.f || g.Particles()[i].y != 0.f) ? 1u : 0u;
	}
	NkPrintfOutput("[P5] %u/%u particules a l'allure de leurs courbes ; vitesse nulle : %u/%u figees ; sans courbe : "
				   "%u/%u bougent (les nees de ce pas n'ont pas bouge)\n",
				   exact, seen, frozenCount, f.Count(), movedCount, g.Count());
	ASSERT_TRUE_MSG(seen > 30u && exact == seen, "taille, couleur, angle, image : ceux des courbes et de la planche");
	ASSERT_TRUE_MSG(f.Count() > 5u && frozenCount == f.Count(), "une courbe de vitesse nulle fige les particules");
	ASSERT_TRUE_MSG(movedCount > 0u, "NEGATIF : sans elle, elles bougent");
}

TEST_CASE(NKVFXCoreProducer, P6_SubEmitterFormat) {
	struct Case {
			const char *text;
			bool read;
	};

	const Case cases[5] = {
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=z nombre=2 chance=1 heritage=0\nfin\n", false},
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=a nombre=2 chance=1 heritage=0\nfin\n", false},
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=b\nfin\nemetteur nom=b\nsousNaissance cible=a\nfin\n", false},
		{"nkvfx 1\nemetteur nom=a\nsousMort cible=b\nfin\nemetteur nom=b\nfin\n", false},
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=b nombre=3 chance=0.25 heritage=0.5\nfin\nemetteur nom=b\n"
		 "sousNaissance cible=c nombre=64 chance=1 heritage=0\nfin\nemetteur nom=c\nfin\n",
		 true}};
	uint32 exact = 0u;
	vfx::NkVfxSystem chain;
	for (uint32 i = 0; i < 5u; ++i) {
		vfx::NkVfxSystem s;
		vfx::NkVfxFormatError e;
		const bool read = vfx::NkVfxReadText(cases[i].text, Length(cases[i].text), s, &e);
		exact += read == cases[i].read ? 1u : 0u;
		if (read != cases[i].read) {
			NkPrintfOutput("[P6] cas %u : lu=%d ligne=%u raison=%s\n", i, read ? 1 : 0, e.line,
						   e.reason != nullptr ? e.reason : "-");
		}
		if (read) {
			chain = s;
		}
	}
	const uint32 n = vfx::NkVfxWriteText(chain, gText, sizeof(gText));
	vfx::NkVfxSystem reread;
	const bool outbound = n > 0u && vfx::NkVfxReadText(gText, n, reread);
	const vfx::NkVfxModuleSubEmitter &m0 = reread.emitters[0].subOnDeath;
	const vfx::NkVfxModuleSubEmitter &m1 = reread.emitters[1].subOnBirth;
	const bool bitExact = outbound && m0.present && m0.count == 3u && Bits(m0.chance) == Bits(0.25f) &&
						  Bits(m0.inheritVelocity) == Bits(0.5f) && m0.target[0] == 'b' && m0.target[1] == '\0' &&
						  m1.present && m1.count == 64u && m1.target[0] == 'c' &&
						  !reread.emitters[2].subOnDeath.present;
	vfx::NkVfxSystem cycle = chain;
	SetName(cycle.emitters[2].subOnDeath.target, "a");
	cycle.emitters[2].subOnDeath.present = true;
	const uint32 nCycle = vfx::NkVfxWriteText(cycle, gText, sizeof(gText));
	NkPrintfOutput("[P6] %u cas justes sur 5 ; aller-retour au bit %d ; cycle ecrit : %u octets\n", exact,
				   bitExact ? 1 : 0, nCycle);
	ASSERT_TRUE_MSG(exact == 5u, "cible inconnue, soi-meme, cycle, v1 : refuses ; la chaine passe");
	ASSERT_TRUE_MSG(bitExact, "la chaine fait l'aller-retour au bit");
	ASSERT_TRUE_MSG(nCycle == 0u, "un cycle ne s'ecrit pas");
}
