// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// test_preview.cpp : le banc de l'aperçu d'un effet, instantané et résumé (critères A1 à A5).
// (NKVFXCore, 11/12/2026 : la carte d'un effet dans le navigateur de contenu)
// =============================================================================
// LE BANC DE L'APERÇU d'un effet (NkVfxPreview.h). Critères ÉCRITS AVANT LA MESURE ; deux contre-épreuves du CODE
// vivent dans NkVfxPreview.cpp (NK_WS_MUTATION) :
//   A1 DÉTERMINISTE : l'effet neuf donne deux fois les mêmes octets ; NÉGATIF : une autre graine du système change
//      au moins une position ;
//   A2 LE MOUVEMENT EXACT : un émetteur ponctuel, sans dispersion, vitesse 1 vers le haut, vie 1 : la particule k est à
//      y = t (t = (k + 0,5)/n) ; avec gravité 2, y = t - t² ; avec frein 1, y = 1 - exp(-t) (1e-5 près) ;
//      CONTRE-ÉPREUVE : vfx-apercu-immobile le rougit ;
//   A3 LA RÉPARTITION : deux émetteurs de débit 10 et 30 (vie 1) donnent 10 et 30 points ; bornés à 20, 5 et 15 ; le
//      plafond du système (8) borne le total ; un émetteur muet (débit 0, rafale 0) n'en a aucun ;
//      CONTRE-ÉPREUVE : vfx-apercu-premier-emetteur le rougit ;
//   A4 LA VIE : la couleur va du début au milieu puis à la fin, la taille du début à la fin ; la boîte contient chaque
//      point, rayon compris, et touche les extrêmes ;
//   A5 LE RÉSUMÉ : « 3 émetteurs · traînée, lumière », « 1 émetteur · distorsion », « aucun émetteur » ; NÉGATIF : un
//      tampon trop petit rend 0 et une chaîne vide ;
//   A6 L'EFFET NEUF : écrit puis relu par le format (un émetteur « etincelles »), son instantané a des points et leur
//      boîte monte (centre au-dessus de l'origine : des étincelles qui montent).
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKVFXCore/NkVfxPreview.h"
#include "NKVFXCore/NkVfxFormat.h"

using namespace nkentseu;

namespace {
	constexpr uint32 POINTS = 256u;

	vfx::NkVfxPreviewPoint gA[POINTS];
	vfx::NkVfxPreviewPoint gB[POINTS];
	constexpr uint32 TEXT = 4096u;
	char gText[TEXT];

	/// La valeur absolue.
	float32 Abs(float32 v) {
		return v < 0.f ? -v : v;
	}

	/// e^x par la série (indépendante de NKMath : le banc ne se juge pas avec l'outil qu'il éprouve).
	float32 Exp(float32 x) {
		float32 term = 1.f, sum = 1.f;
		for (int32 k = 1; k < 30; ++k) {
			term *= x / static_cast<float32>(k);
			sum += term;
		}
		return sum;
	}

	/// Vrai si deux textes terminés par un zéro sont égaux.
	bool Equal(const char *a, const char *b) {
		while (*a != '\0' && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	/// Le canal `k` d'une couleur RGBA (0 : rouge, octet haut).
	uint32 Channel(uint32 c, uint32 k) {
		return (c >> (24u - 8u * k)) & 0xFFu;
	}

	/// La couleur `c` vaut (r, g, b, a) à un octet près par canal (l'arrondi d'un mélange en float32).
	bool ColorNear(uint32 c, uint32 r, uint32 g, uint32 b, uint32 a) {
		const uint32 v[4] = {r, g, b, a};
		for (uint32 k = 0u; k < 4u; ++k) {
			const uint32 x = Channel(c, k);
			if ((x > v[k] ? x - v[k] : v[k] - x) > 1u) {
				return false;
			}
		}
		return true;
	}

	/// Un émetteur ponctuel, vers le haut, sans dispersion, vitesse 1, vie 1, débit `rate`.
	vfx::NkVfxEmitter StraightEmitter(float32 rate) {
		vfx::NkVfxEmitter e;
		e.name[0] = 'e';
		e.spawnRate = rate;
		e.zone = vfx::NkVfxZone::NK_VfxZone_Point;
		e.minLife = e.maxLife = 1.f;
		e.minSpeed = e.maxSpeed = 1.f;
		e.spread = 0.f;
		e.direction = 1.5707963f;
		e.maxParticles = 256u;
		return e;
	}

	/// Le plus grand écart entre y et la loi attendue, pour n points d'un émetteur droit.
	float32 LawGap(const vfx::NkVfxPreviewPoint *p, uint32 n, int32 law) {
		float32 worst = 0.f;
		for (uint32 k = 0u; k < n; ++k) {
			const float32 t = (static_cast<float32>(k) + 0.5f) / static_cast<float32>(n);
			const float32 expected = law == 0 ? t : (law == 1 ? t - t * t : 1.f - Exp(-t));
			const float32 d = Abs(p[k].y - expected) + Abs(p[k].x);
			worst = d > worst ? d : worst;
		}
		return worst;
	}

	/// Le nombre de points de l'instantané venus de l'émetteur `emitter`.
	uint32 CountOfEmitter(const vfx::NkVfxPreviewPoint *p, uint32 n, uint8 emitter) {
		uint32 c = 0u;
		for (uint32 k = 0u; k < n; ++k) {
			c += p[k].emitter == emitter ? 1u : 0u;
		}
		return c;
	}
} // namespace

TEST_CASE(NKVFXCorePreview, A1_Deterministic) {
	vfx::NkVfxSystem s;
	vfx::NkVfxNewEffect(s);
	const uint32 na = vfx::NkVfxSnapshot(s, gA, POINTS);
	const uint32 count = vfx::NkVfxSnapshot(s, gB, POINTS);
	ASSERT_TRUE_MSG(na > 0u && na == count, "deux appels, autant de points");
	bool same = true;
	for (uint32 k = 0u; k < na; ++k) {
		same = same && gA[k].x == gB[k].x && gA[k].y == gB[k].y && gA[k].radius == gB[k].radius &&
			   gA[k].color == gB[k].color;
	}
	ASSERT_TRUE_MSG(same, "les memes valeurs au bit");
	s.seed = 7u;
	const uint32 nc = vfx::NkVfxSnapshot(s, gB, POINTS);
	bool changes = nc != na;
	for (uint32 k = 0u; k < na && k < nc && !changes; ++k) {
		changes = gA[k].x != gB[k].x || gA[k].y != gB[k].y;
	}
	ASSERT_TRUE_MSG(changes, "NEGATIF : une autre graine change au moins une position");
}

TEST_CASE(NKVFXCorePreview, A2_ExactMotion) {
	vfx::NkVfxSystem s;
	s.emitterCount = 1u;
	s.emitters[0] = StraightEmitter(10.f);
	uint32 n = vfx::NkVfxSnapshot(s, gA, POINTS);
	ASSERT_TRUE_MSG(n == 10u, "debit 10 x vie 1 : dix points");
	const float32 e0 = LawGap(gA, n, 0);
	s.emitters[0].gravity = 2.f;
	n = vfx::NkVfxSnapshot(s, gA, POINTS);
	const float32 e1 = LawGap(gA, n, 1);
	s.emitters[0].gravity = 0.f;
	s.emitters[0].drag = 1.f;
	n = vfx::NkVfxSnapshot(s, gA, POINTS);
	const float32 e2 = LawGap(gA, n, 2);
	ASSERT_TRUE_MSG(e0 < 1e-5f, "sans force : y = t");
	ASSERT_TRUE_MSG(e1 < 1e-5f, "gravite 2 : y = t - t^2");
	ASSERT_TRUE_MSG(e2 < 1e-5f, "frein 1 : y = 1 - exp(-t)");
}

TEST_CASE(NKVFXCorePreview, A3_Distribution) {
	vfx::NkVfxSystem s;
	s.emitterCount = 3u;
	s.emitters[0] = StraightEmitter(10.f);
	s.emitters[1] = StraightEmitter(30.f);
	s.emitters[2] = StraightEmitter(0.f); // muet : ni debit ni rafale
	uint32 n = vfx::NkVfxSnapshot(s, gA, POINTS);
	ASSERT_TRUE_MSG(n == 40u && CountOfEmitter(gA, n, 0) == 10u && CountOfEmitter(gA, n, 1) == 30u &&
						CountOfEmitter(gA, n, 2) == 0u,
					"10 et 30 points, aucun pour le muet");
	n = vfx::NkVfxSnapshot(s, gA, 20u);
	ASSERT_TRUE_MSG(n == 20u && CountOfEmitter(gA, n, 0) == 5u && CountOfEmitter(gA, n, 1) == 15u,
					"bornes a 20 : 5 et 15");
	s.cap = 8u;
	n = vfx::NkVfxSnapshot(s, gA, POINTS);
	ASSERT_TRUE_MSG(n <= 8u && CountOfEmitter(gA, n, 0) >= 1u && CountOfEmitter(gA, n, 1) >= 1u,
					"le plafond du systeme borne le total");
}

TEST_CASE(NKVFXCorePreview, A4_Life) {
	vfx::NkVfxSystem s;
	s.emitterCount = 1u;
	s.emitters[0] = StraightEmitter(10.f);
	s.emitters[0].startColor = 0xFF0000FFu;
	s.emitters[0].midColor = 0x00FF00FFu;
	s.emitters[0].endColor = 0x0000FF00u;
	s.emitters[0].startSize = 1.f;
	s.emitters[0].endSize = 0.f;
	vfx::NkVfxPreviewBox b;
	const uint32 n = vfx::NkVfxSnapshot(s, gA, POINTS, &b);
	ASSERT_TRUE_MSG(n == 10u, "dix points");
	// k = 0 : fraction 0,05 (début -> milieu à 0,1) ; k = 9 : fraction 0,95 (milieu -> fin à 0,9).
	const uint32 young = gA[0].color, old = gA[9].color;
	ASSERT_TRUE_MSG(ColorNear(young, 230u, 26u, 0u, 255u), "la plus jeune : rouge vers vert (230, 26, 0, 255)");
	ASSERT_TRUE_MSG(ColorNear(old, 0u, 26u, 230u, 26u),
					"la plus vieille : vert vers bleu transparent (0, 26, 230, 26)");
	ASSERT_TRUE_MSG(!ColorNear(young, 26u, 230u, 0u, 255u),
					"NEGATIF : le sens de la vie compte (230/26 n'est pas 26/230)");
	ASSERT_TRUE_MSG(Abs(gA[0].radius - 0.475f) < 1e-6f && Abs(gA[9].radius - 0.025f) < 1e-6f, "la taille suit la vie");
	bool inside = true;
	float32 top = -1e9f, bottom = 1e9f;
	for (uint32 k = 0u; k < n; ++k) {
		inside = inside && gA[k].x - gA[k].radius >= b.x0 && gA[k].x + gA[k].radius <= b.x1 &&
				 gA[k].y - gA[k].radius >= b.y0 && gA[k].y + gA[k].radius <= b.y1;
		top = gA[k].y + gA[k].radius > top ? gA[k].y + gA[k].radius : top;
		bottom = gA[k].y - gA[k].radius < bottom ? gA[k].y - gA[k].radius : bottom;
	}
	ASSERT_TRUE_MSG(inside && top == b.y1 && bottom == b.y0, "la boite contient chaque point et touche les extremes");
}

TEST_CASE(NKVFXCorePreview, A5_Summary) {
	vfx::NkVfxSystem s;
	ASSERT_TRUE_MSG(vfx::NkVfxDescribe(s, gText, TEXT) > 0u && Equal(gText, "aucun émetteur"), "aucun emetteur");
	s.emitterCount = 3u;
	s.emitters[0].trail.present = true;
	s.emitters[2].light.present = true;
	ASSERT_TRUE_MSG(vfx::NkVfxDescribe(s, gText, TEXT) > 0u && Equal(gText, "3 émetteurs · traînée, lumière"),
					"trois emetteurs, traînee et lumiere");
	const vfx::NkVfxSummary r = vfx::NkVfxSummarize(s);
	ASSERT_TRUE_MSG(r.emitters == 3u && r.trails == 1u && r.lights == 1u && r.distortions == 0u, "le resume compte");
	vfx::NkVfxSystem u;
	u.emitterCount = 1u;
	u.emitters[0].distortion.present = true;
	ASSERT_TRUE_MSG(vfx::NkVfxDescribe(u, gText, TEXT) > 0u && Equal(gText, "1 émetteur · distorsion"), "le singulier");
	char tiny[8] = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x'};
	ASSERT_TRUE_MSG(vfx::NkVfxDescribe(s, tiny, 8u) == 0u && tiny[0] == '\0', "NEGATIF : trop petit, chaine vide");
}

TEST_CASE(NKVFXCorePreview, A6_NewEffect) {
	vfx::NkVfxSystem s;
	vfx::NkVfxNewEffect(s);
	const uint32 n = vfx::NkVfxWriteText(s, gText, TEXT);
	ASSERT_TRUE_MSG(n > 0u, "l'effet neuf s'ecrit");
	vfx::NkVfxSystem reread;
	ASSERT_TRUE_MSG(vfx::NkVfxReadText(gText, n, reread), "et se relit");
	ASSERT_TRUE_MSG(reread.emitterCount == 1u && Equal(reread.emitters[0].name, "etincelles"),
					"un emetteur « etincelles »");
	vfx::NkVfxPreviewBox b;
	const uint32 p = vfx::NkVfxSnapshot(reread, gA, POINTS, &b);
	ASSERT_TRUE_MSG(p > 10u && (b.y0 + b.y1) * 0.5f > 0.f, "des points, qui montent");
}
