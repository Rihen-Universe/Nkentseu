// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_apercu.cpp (NKVFXCore, vfx-6, 11/12/2026 : la carte d'un effet dans le navigateur de contenu)
// =============================================================================
// LE BANC DE L'APERÇU d'un effet (NkVfxApercu.h). Critères ÉCRITS AVANT LA MESURE ; deux contre-épreuves du CODE
// vivent dans NkVfxApercu.cpp (NK_WS_MUTATION) :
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

#include "NKVFXCore/NkVfxApercu.h"
#include "NKVFXCore/NkVfxFormat.h"

using namespace nkentseu;

namespace {
	constexpr uint32 POINTS = 256u;

	vfx::NkVfxPointApercu gA[POINTS];
	vfx::NkVfxPointApercu gB[POINTS];
	constexpr uint32 TEXTE = 4096u;
	char gTexte[TEXTE];

	float32 Abs(float32 v) {
		return v < 0.f ? -v : v;
	}

	/// e^x par la série (indépendante de NKMath : le banc ne se juge pas avec l'outil qu'il éprouve).
	float32 Exp(float32 x) {
		float32 terme = 1.f, somme = 1.f;
		for (int32 k = 1; k < 30; ++k) {
			terme *= x / static_cast<float32>(k);
			somme += terme;
		}
		return somme;
	}

	bool Egal(const char *a, const char *b) {
		while (*a != '\0' && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	uint32 Canal(uint32 c, uint32 k) {
		return (c >> (24u - 8u * k)) & 0xFFu;
	}

	/// La couleur `c` vaut (r, g, b, a) à un octet près par canal (l'arrondi d'un mélange en float32).
	bool Proche(uint32 c, uint32 r, uint32 g, uint32 b, uint32 a) {
		const uint32 v[4] = {r, g, b, a};
		for (uint32 k = 0u; k < 4u; ++k) {
			const uint32 x = Canal(c, k);
			if ((x > v[k] ? x - v[k] : v[k] - x) > 1u) {
				return false;
			}
		}
		return true;
	}

	/// Un émetteur ponctuel, vers le haut, sans dispersion, vitesse 1, vie 1, débit `debit`.
	vfx::NkVfxEmetteur Droit(float32 debit) {
		vfx::NkVfxEmetteur e;
		e.nom[0] = 'e';
		e.debit = debit;
		e.zone = vfx::NkVfxZone::NK_POINT;
		e.vieMin = e.vieMax = 1.f;
		e.vitesseMin = e.vitesseMax = 1.f;
		e.dispersion = 0.f;
		e.direction = 1.5707963f;
		e.maxParticules = 256u;
		return e;
	}

	/// Le plus grand écart entre y et la loi attendue, pour n points d'un émetteur droit.
	float32 EcartLoi(const vfx::NkVfxPointApercu *p, uint32 n, int32 loi) {
		float32 pire = 0.f;
		for (uint32 k = 0u; k < n; ++k) {
			const float32 t = (static_cast<float32>(k) + 0.5f) / static_cast<float32>(n);
			const float32 attendu = loi == 0 ? t : (loi == 1 ? t - t * t : 1.f - Exp(-t));
			const float32 d = Abs(p[k].y - attendu) + Abs(p[k].x);
			pire = d > pire ? d : pire;
		}
		return pire;
	}

	uint32 Compte(const vfx::NkVfxPointApercu *p, uint32 n, uint8 emetteur) {
		uint32 c = 0u;
		for (uint32 k = 0u; k < n; ++k) {
			c += p[k].emetteur == emetteur ? 1u : 0u;
		}
		return c;
	}
} // namespace

TEST_CASE(NKVFXCoreApercu, A1_Deterministe) {
	vfx::NkVfxSysteme s;
	vfx::NkVfxEffetNeuf(s);
	const uint32 na = vfx::NkVfxInstantane(s, gA, POINTS);
	const uint32 nb = vfx::NkVfxInstantane(s, gB, POINTS);
	ASSERT_TRUE_MSG(na > 0u && na == nb, "deux appels, autant de points");
	bool memes = true;
	for (uint32 k = 0u; k < na; ++k) {
		memes = memes && gA[k].x == gB[k].x && gA[k].y == gB[k].y && gA[k].rayon == gB[k].rayon && gA[k].couleur == gB[k].couleur;
	}
	ASSERT_TRUE_MSG(memes, "les memes valeurs au bit");
	s.graine = 7u;
	const uint32 nc = vfx::NkVfxInstantane(s, gB, POINTS);
	bool change = nc != na;
	for (uint32 k = 0u; k < na && k < nc && !change; ++k) {
		change = gA[k].x != gB[k].x || gA[k].y != gB[k].y;
	}
	ASSERT_TRUE_MSG(change, "NEGATIF : une autre graine change au moins une position");
}

TEST_CASE(NKVFXCoreApercu, A2_MouvementExact) {
	vfx::NkVfxSysteme s;
	s.nbEmetteurs = 1u;
	s.emetteurs[0] = Droit(10.f);
	uint32 n = vfx::NkVfxInstantane(s, gA, POINTS);
	ASSERT_TRUE_MSG(n == 10u, "debit 10 x vie 1 : dix points");
	const float32 e0 = EcartLoi(gA, n, 0);
	s.emetteurs[0].gravite = 2.f;
	n = vfx::NkVfxInstantane(s, gA, POINTS);
	const float32 e1 = EcartLoi(gA, n, 1);
	s.emetteurs[0].gravite = 0.f;
	s.emetteurs[0].frein = 1.f;
	n = vfx::NkVfxInstantane(s, gA, POINTS);
	const float32 e2 = EcartLoi(gA, n, 2);
	ASSERT_TRUE_MSG(e0 < 1e-5f, "sans force : y = t");
	ASSERT_TRUE_MSG(e1 < 1e-5f, "gravite 2 : y = t - t^2");
	ASSERT_TRUE_MSG(e2 < 1e-5f, "frein 1 : y = 1 - exp(-t)");
}

TEST_CASE(NKVFXCoreApercu, A3_Repartition) {
	vfx::NkVfxSysteme s;
	s.nbEmetteurs = 3u;
	s.emetteurs[0] = Droit(10.f);
	s.emetteurs[1] = Droit(30.f);
	s.emetteurs[2] = Droit(0.f); // muet : ni debit ni rafale
	uint32 n = vfx::NkVfxInstantane(s, gA, POINTS);
	ASSERT_TRUE_MSG(n == 40u && Compte(gA, n, 0) == 10u && Compte(gA, n, 1) == 30u && Compte(gA, n, 2) == 0u,
					"10 et 30 points, aucun pour le muet");
	n = vfx::NkVfxInstantane(s, gA, 20u);
	ASSERT_TRUE_MSG(n == 20u && Compte(gA, n, 0) == 5u && Compte(gA, n, 1) == 15u, "bornes a 20 : 5 et 15");
	s.plafond = 8u;
	n = vfx::NkVfxInstantane(s, gA, POINTS);
	ASSERT_TRUE_MSG(n <= 8u && Compte(gA, n, 0) >= 1u && Compte(gA, n, 1) >= 1u, "le plafond du systeme borne le total");
}

TEST_CASE(NKVFXCoreApercu, A4_Vie) {
	vfx::NkVfxSysteme s;
	s.nbEmetteurs = 1u;
	s.emetteurs[0] = Droit(10.f);
	s.emetteurs[0].couleurDebut = 0xFF0000FFu;
	s.emetteurs[0].couleurMilieu = 0x00FF00FFu;
	s.emetteurs[0].couleurFin = 0x0000FF00u;
	s.emetteurs[0].tailleDebut = 1.f;
	s.emetteurs[0].tailleFin = 0.f;
	vfx::NkVfxBoiteApercu b;
	const uint32 n = vfx::NkVfxInstantane(s, gA, POINTS, &b);
	ASSERT_TRUE_MSG(n == 10u, "dix points");
	// k = 0 : fraction 0,05 (début -> milieu à 0,1) ; k = 9 : fraction 0,95 (milieu -> fin à 0,9).
	const uint32 jeune = gA[0].couleur, vieux = gA[9].couleur;
	ASSERT_TRUE_MSG(Proche(jeune, 230u, 26u, 0u, 255u), "la plus jeune : rouge vers vert (230, 26, 0, 255)");
	ASSERT_TRUE_MSG(Proche(vieux, 0u, 26u, 230u, 26u), "la plus vieille : vert vers bleu transparent (0, 26, 230, 26)");
	ASSERT_TRUE_MSG(!Proche(jeune, 26u, 230u, 0u, 255u), "NEGATIF : le sens de la vie compte (230/26 n'est pas 26/230)");
	ASSERT_TRUE_MSG(Abs(gA[0].rayon - 0.475f) < 1e-6f && Abs(gA[9].rayon - 0.025f) < 1e-6f, "la taille suit la vie");
	bool dedans = true;
	float32 haut = -1e9f, bas = 1e9f;
	for (uint32 k = 0u; k < n; ++k) {
		dedans = dedans && gA[k].x - gA[k].rayon >= b.x0 && gA[k].x + gA[k].rayon <= b.x1 && gA[k].y - gA[k].rayon >= b.y0 &&
				 gA[k].y + gA[k].rayon <= b.y1;
		haut = gA[k].y + gA[k].rayon > haut ? gA[k].y + gA[k].rayon : haut;
		bas = gA[k].y - gA[k].rayon < bas ? gA[k].y - gA[k].rayon : bas;
	}
	ASSERT_TRUE_MSG(dedans && haut == b.y1 && bas == b.y0, "la boite contient chaque point et touche les extremes");
}

TEST_CASE(NKVFXCoreApercu, A5_Resume) {
	vfx::NkVfxSysteme s;
	ASSERT_TRUE_MSG(vfx::NkVfxDecrire(s, gTexte, TEXTE) > 0u && Egal(gTexte, "aucun émetteur"), "aucun emetteur");
	s.nbEmetteurs = 3u;
	s.emetteurs[0].trainee.present = true;
	s.emetteurs[2].lumiere.present = true;
	ASSERT_TRUE_MSG(vfx::NkVfxDecrire(s, gTexte, TEXTE) > 0u && Egal(gTexte, "3 émetteurs · traînée, lumière"),
					"trois emetteurs, traînee et lumiere");
	const vfx::NkVfxResume r = vfx::NkVfxResumer(s);
	ASSERT_TRUE_MSG(r.emetteurs == 3u && r.trainees == 1u && r.lumieres == 1u && r.distorsions == 0u, "le resume compte");
	vfx::NkVfxSysteme u;
	u.nbEmetteurs = 1u;
	u.emetteurs[0].distorsion.present = true;
	ASSERT_TRUE_MSG(vfx::NkVfxDecrire(u, gTexte, TEXTE) > 0u && Egal(gTexte, "1 émetteur · distorsion"), "le singulier");
	char petit[8] = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x'};
	ASSERT_TRUE_MSG(vfx::NkVfxDecrire(s, petit, 8u) == 0u && petit[0] == '\0', "NEGATIF : trop petit, chaine vide");
}

TEST_CASE(NKVFXCoreApercu, A6_EffetNeuf) {
	vfx::NkVfxSysteme s;
	vfx::NkVfxEffetNeuf(s);
	const uint32 n = vfx::NkVfxEcrireTexte(s, gTexte, TEXTE);
	ASSERT_TRUE_MSG(n > 0u, "l'effet neuf s'ecrit");
	vfx::NkVfxSysteme relu;
	ASSERT_TRUE_MSG(vfx::NkVfxLireTexte(gTexte, n, relu), "et se relit");
	ASSERT_TRUE_MSG(relu.nbEmetteurs == 1u && Egal(relu.emetteurs[0].nom, "etincelles"), "un emetteur « etincelles »");
	vfx::NkVfxBoiteApercu b;
	const uint32 p = vfx::NkVfxInstantane(relu, gA, POINTS, &b);
	ASSERT_TRUE_MSG(p > 10u && (b.y0 + b.y1) * 0.5f > 0.f, "des points, qui montent");
}
