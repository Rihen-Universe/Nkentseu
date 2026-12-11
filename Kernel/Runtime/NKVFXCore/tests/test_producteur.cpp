// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_producteur.cpp (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, vfx-7, 11/12/2026)
// =============================================================================
// LE BANC DU PRODUCTEUR ET DES SOUS-ÉMETTEURS. Critères ÉCRITS AVANT LA MESURE ; chacun porte son négatif dans ce
// binaire, et deux contre-épreuves du CODE vivent dans NkVfxProducteur.cpp (NK_WS_MUTATION) :
//   P1 DÉTERMINISME AU BIT : trois émetteurs (courbes, planche au hasard, sous-émetteur de mort), 180 pas : Pas() x 180,
//      Avancer(2 pas) x 90 et Avancer par tranches de 1, 3 et 2 pas rendent les mêmes particules, champ par champ ;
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

#include "NKCore/Text/NkSortie.h"
#include "NKVFXCore/NkVfxCourbe.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxPlanche.h"
#include "NKVFXCore/NkVfxProducteur.h"

using namespace nkentseu;

namespace {
	constexpr uint32 CAPACITE = 4096u;
	vfx::NkVfxParticule gA[CAPACITE];
	vfx::NkVfxParticule gB[CAPACITE];
	vfx::NkVfxParticule gC[CAPACITE];
	char gTexte[16384];

	uint32 Bits(float32 x) {
		union {
				float32 f;
				uint32 u;
		} c;
		c.f = x;
		return c.u;
	}

	uint32 Longueur(const char *s) {
		uint32 n = 0u;
		while (s[n] != '\0') {
			++n;
		}
		return n;
	}

	void Nommer(char *dst, const char *nom) {
		uint32 i = 0u;
		for (; nom[i] != '\0' && i + 1u < vfx::NK_VFX_NOM_MAX; ++i) {
			dst[i] = nom[i];
		}
		for (; i < vfx::NK_VFX_NOM_MAX; ++i) {
			dst[i] = '\0';
		}
	}

	/// Champ par champ (jamais memcmp : la structure a du bourrage).
	bool Egales(const vfx::NkVfxParticule &a, const vfx::NkVfxParticule &b) {
		return Bits(a.x) == Bits(b.x) && Bits(a.y) == Bits(b.y) && Bits(a.vx) == Bits(b.vx) &&
			   Bits(a.vy) == Bits(b.vy) && Bits(a.age) == Bits(b.age) && Bits(a.vie) == Bits(b.vie) &&
			   Bits(a.taille) == Bits(b.taille) && Bits(a.angle) == Bits(b.angle) && a.couleur == b.couleur &&
			   a.image == b.image && a.tirage == b.tirage && a.indice == b.indice && a.emetteur == b.emetteur &&
			   a.generation == b.generation;
	}

	bool MemesParticules(const vfx::NkVfxProducteur &a, const vfx::NkVfxProducteur &b) {
		if (a.Nb() != b.Nb()) {
			return false;
		}
		for (uint32 i = 0; i < a.Nb(); ++i) {
			if (!Egales(a.Particules()[i], b.Particules()[i])) {
				return false;
			}
		}
		return true;
	}

	void Courbe(vfx::NkVfxCourbe &c, vfx::NkVfxInterpolation mode, float32 v0, float32 v1) {
		c.present = true;
		c.mode = mode;
		c.nb = 2u;
		c.cles[0].t = 0.f;
		c.cles[0].v = v0;
		c.cles[1].t = 1.f;
		c.cles[1].v = v1;
	}

	/// Trois émetteurs : des flammes aux courbes, des étincelles à planche qui meurent en éclats.
	vfx::NkVfxSysteme Riche(uint32 graine) {
		vfx::NkVfxSysteme s;
		s.graine = graine;
		s.nbEmetteurs = 3u;
		vfx::NkVfxEmetteur &f = s.emetteurs[0];
		Nommer(f.nom, "flammes");
		f.debit = 40.f;
		f.zone = vfx::NkVfxZone::NK_DISQUE;
		f.rayonZone = 0.2f;
		f.gravite = -1.5f;
		f.frein = 0.8f;
		Courbe(f.courbeTaille, vfx::NkVfxInterpolation::NK_LISSE, 0.5f, 2.f);
		Courbe(f.courbeVitesse, vfx::NkVfxInterpolation::NK_LINEAIRE, 1.f, 0.25f);
		Courbe(f.courbeRotation, vfx::NkVfxInterpolation::NK_LINEAIRE, 0.f, 3.f);
		f.degrade.present = true;
		f.degrade.nb = 2u;
		f.degrade.cles[0].t = 0.f;
		f.degrade.cles[0].couleur = 0xFFF0A0FFu;
		f.degrade.cles[1].t = 1.f;
		f.degrade.cles[1].couleur = 0x6E140000u;
		vfx::NkVfxEmetteur &e = s.emetteurs[1];
		Nommer(e.nom, "etincelles");
		e.debit = 12.f;
		e.vieMin = 0.3f;
		e.vieMax = 0.7f;
		e.vitesseMin = 2.f;
		e.vitesseMax = 4.f;
		e.dispersion = 0.8f;
		e.gravite = 6.f;
		e.images.present = true;
		e.images.colonnes = 4u;
		e.images.lignes = 4u;
		e.images.cadence = 12.f;
		e.images.hasard = true;
		e.sousMort.present = true;
		Nommer(e.sousMort.cible, "eclats");
		e.sousMort.nombre = 3u;
		e.sousMort.heritage = 0.5f;
		vfx::NkVfxEmetteur &c = s.emetteurs[2];
		Nommer(c.nom, "eclats");
		c.debit = 0.f;
		c.vieMin = 0.2f;
		c.vieMax = 0.4f;
		c.dispersion = 3.1415927f;
		return s;
	}

	/// Un parent et un enfant (sous-émetteur de naissance ou de mort selon `mort`).
	vfx::NkVfxSysteme Famille(bool mort, float32 chance, bool avecSous) {
		vfx::NkVfxSysteme s;
		s.nbEmetteurs = 2u;
		vfx::NkVfxEmetteur &p = s.emetteurs[0];
		Nommer(p.nom, "parents");
		vfx::NkVfxEmetteur &c = s.emetteurs[1];
		Nommer(c.nom, "enfants");
		c.debit = 0.f;
		c.vitesseMin = 0.f;
		c.vitesseMax = 0.f;
		c.vieMin = 5.f;
		c.vieMax = 5.f;
		vfx::NkVfxModuleSous &sous = mort ? p.sousMort : p.sousNaissance;
		sous.present = avecSous;
		Nommer(sous.cible, "enfants");
		sous.chance = chance;
		if (mort) {
			p.rafale = 10u;
			p.debit = 0.f;
			p.boucle = false;
			p.vieMin = 0.5f;
			p.vieMax = 0.5f;
			p.vitesseMin = 1.f;
			p.vitesseMax = 1.f;
			p.dispersion = 3.1415927f;
			sous.nombre = 4u;
		} else {
			p.debit = 60.f;
			p.vieMin = 5.f;
			p.vieMax = 5.f;
			sous.nombre = 2u;
		}
		return s;
	}

	uint32 Compter(const vfx::NkVfxProducteur &p, uint8 emetteur) {
		uint32 n = 0u;
		for (uint32 i = 0; i < p.Nb(); ++i) {
			n += p.Particules()[i].emetteur == emetteur ? 1u : 0u;
		}
		return n;
	}
} // namespace

TEST_CASE(NKVFXCoreProducteur, P1_DeterminismeAuBit) {
	const vfx::NkVfxSysteme s = Riche(20261211u);
	vfx::NkVfxProducteur a, b, c;
	a.Commencer(s, gA, CAPACITE);
	b.Commencer(s, gB, CAPACITE);
	c.Commencer(s, gC, CAPACITE);
	for (uint32 i = 0; i < 180u; ++i) {
		a.Pas();
	}
	for (uint32 i = 0; i < 90u; ++i) {
		b.Avancer(2.f * vfx::NK_VFX_PAS);
	}
	const float32 tranches[3] = {vfx::NK_VFX_PAS, 3.f * vfx::NK_VFX_PAS, 2.f * vfx::NK_VFX_PAS};
	for (uint32 i = 0; c.Bilan().pas < 180u && i < 1000u; ++i) {
		c.Avancer(tranches[i % 3u]);
	}
	const bool ab = MemesParticules(a, b);
	const bool ac = MemesParticules(a, c);
	const vfx::NkVfxSysteme autre = Riche(7u);
	vfx::NkVfxProducteur d;
	d.Commencer(autre, gC, CAPACITE);
	for (uint32 i = 0; i < 180u; ++i) {
		d.Pas();
	}
	const bool ad = MemesParticules(a, d);
	NkPrintfSortie("[P1] pas %u/%u/%u ; %u particules (%u sous-nees, %u morts) ; 1x2 %d ; tranches %d ; autre graine "
				   "identique %d\n",
				   a.Bilan().pas, b.Bilan().pas, c.Bilan().pas, a.Nb(), a.Bilan().sousNees, a.Bilan().morts, ab ? 1 : 0,
				   ac ? 1 : 0, ad ? 1 : 0);
	ASSERT_TRUE_MSG(a.Nb() > 30u && a.Bilan().sousNees > 0u, "l'effet vit, ses eclats naissent");
	ASSERT_TRUE_MSG(b.Bilan().pas == 180u && c.Bilan().pas == 180u, "180 pas par chaque decoupage");
	ASSERT_TRUE_MSG(ab && ac, "memes particules au bit, quel que soit le decoupage");
	ASSERT_TRUE_MSG(!ad, "NEGATIF : une autre graine change au moins une particule");
}

TEST_CASE(NKVFXCoreProducteur, P2_SousEmetteurALaMort) {
	const vfx::NkVfxSysteme s = Famille(true, 1.f, true);
	vfx::NkVfxProducteur p;
	p.Commencer(s, gA, CAPACITE);
	float32 x[10] = {};
	float32 y[10] = {};
	uint32 pas = 0u;
	p.Pas(); // la rafale
	while (Compter(p, 0u) == 10u && pas < 600u) {
		uint32 k = 0u;
		for (uint32 i = 0; i < p.Nb() && k < 10u; ++i) {
			if (p.Particules()[i].emetteur == 0u) {
				x[k] = p.Particules()[i].x;
				y[k] = p.Particules()[i].y;
				++k;
			}
		}
		p.Pas();
		++pas;
	}
	const uint32 eclats = Compter(p, 1u);
	uint32 aLaPlace = 0u;
	uint32 parPosition[10] = {};
	for (uint32 i = 0; i < p.Nb(); ++i) {
		const vfx::NkVfxParticule &e = p.Particules()[i];
		if (e.emetteur != 1u) {
			continue;
		}
		for (uint32 k = 0; k < 10u; ++k) {
			if (Bits(e.x) == Bits(x[k]) && Bits(e.y) == Bits(y[k])) {
				++aLaPlace;
				++parPosition[k];
				break;
			}
		}
	}
	uint32 quatre = 0u;
	for (uint32 k = 0; k < 10u; ++k) {
		quatre += parPosition[k] == 4u ? 1u : 0u;
	}
	uint32 sansChance = 0u;
	uint32 sansSous = 0u;
	{
		const vfx::NkVfxSysteme s0 = Famille(true, 0.f, true);
		const vfx::NkVfxSysteme s1 = Famille(true, 1.f, false);
		vfx::NkVfxProducteur q, r;
		q.Commencer(s0, gB, CAPACITE);
		r.Commencer(s1, gC, CAPACITE);
		for (uint32 i = 0; i < 60u; ++i) {
			q.Pas();
			r.Pas();
		}
		sansChance = q.Bilan().sousNees;
		sansSous = r.Bilan().sousNees;
	}
	NkPrintfSortie("[P2] morts au pas %u ; %u eclats (%u sous-nes), %u a la place d'un parent, %u positions x4 ; chance "
				   "0 : %u ; sans sous-emetteur : %u\n",
				   pas, eclats, p.Bilan().sousNees, aLaPlace, quatre, sansChance, sansSous);
	ASSERT_TRUE_MSG(eclats == 40u && p.Bilan().sousNees == 40u, "dix morts, quarante eclats");
	ASSERT_TRUE_MSG(aLaPlace == 40u && quatre == 10u, "chaque eclat a la derniere position d'un parent, 4 par parent");
	ASSERT_TRUE_MSG(sansChance == 0u && sansSous == 0u, "NEGATIF : chance 0 ou sans sous-emetteur, aucun eclat");
}

TEST_CASE(NKVFXCoreProducteur, P3_SousEmetteurALaNaissance) {
	uint32 parents[3] = {};
	uint32 fils[3] = {};
	uint32 generationUn = 0u;
	const float32 chances[3] = {1.f, 0.5f, 0.f};
	for (uint32 k = 0; k < 3u; ++k) {
		const vfx::NkVfxSysteme s = Famille(false, chances[k], true);
		vfx::NkVfxProducteur p;
		p.Commencer(s, gA, CAPACITE);
		for (uint32 i = 0; i < 120u; ++i) {
			p.Pas();
		}
		parents[k] = Compter(p, 0u);
		fils[k] = Compter(p, 1u);
		if (k == 1u) {
			for (uint32 i = 0; i < p.Nb(); ++i) {
				generationUn += (p.Particules()[i].emetteur == 1u && p.Particules()[i].generation == 1u) ? 1u : 0u;
			}
		}
	}
	NkPrintfSortie("[P3] chance 1 : %u parents %u fils ; 0,5 : %u parents %u fils (%u de generation 1) ; 0 : %u parents "
				   "%u fils\n",
				   parents[0], fils[0], parents[1], fils[1], generationUn, parents[2], fils[2]);
	ASSERT_TRUE_MSG(parents[0] > 100u && fils[0] == 2u * parents[0], "chance 1 : deux fils par parent");
	ASSERT_TRUE_MSG(fils[1] % 2u == 0u && fils[1] * 10u >= parents[1] * 2u * 3u && fils[1] * 10u <= parents[1] * 2u * 7u,
					"chance 0,5 : un nombre pair, entre 30 et 70 % du double");
	ASSERT_TRUE_MSG(generationUn == fils[1], "les fils sont de generation 1");
	ASSERT_TRUE_MSG(fils[2] == 0u, "NEGATIF : chance 0, aucun fils");
}

TEST_CASE(NKVFXCoreProducteur, P4_PlafondsComptesTiragesStables) {
	vfx::NkVfxSysteme libre;
	libre.nbEmetteurs = 1u;
	Nommer(libre.emetteurs[0].nom, "pluie");
	libre.emetteurs[0].debit = 120.f;
	libre.emetteurs[0].vieMin = 0.2f;
	libre.emetteurs[0].vieMax = 0.3f;
	libre.emetteurs[0].maxParticules = 1000u;
	vfx::NkVfxSysteme borne = libre;
	borne.emetteurs[0].maxParticules = 20u;
	vfx::NkVfxProducteur a, b;
	a.Commencer(libre, gA, CAPACITE);
	b.Commencer(borne, gB, CAPACITE);
	uint32 trouvees = 0u;
	uint32 verifiees = 0u;
	for (uint32 pas = 0; pas < 120u; ++pas) {
		a.Pas();
		b.Pas();
		for (uint32 i = 0; i < b.Nb(); ++i) {
			++verifiees;
			for (uint32 j = 0; j < a.Nb(); ++j) {
				if (a.Particules()[j].indice == b.Particules()[i].indice) {
					trouvees += Egales(a.Particules()[j], b.Particules()[i]) ? 1u : 0u;
					break;
				}
			}
		}
	}
	const bool comptes = a.Bilan().naissances == b.Bilan().naissances + b.Bilan().refuseesEmetteur;
	vfx::NkVfxSysteme serre = libre;
	serre.plafond = 25u;
	vfx::NkVfxProducteur c;
	c.Commencer(serre, gC, CAPACITE);
	uint32 maxVivantes = 0u;
	for (uint32 pas = 0; pas < 120u; ++pas) {
		c.Pas();
		maxVivantes = c.Nb() > maxVivantes ? c.Nb() : maxVivantes;
	}
	NkPrintfSortie("[P4] borne : %u refusees, %u nees ; libre : %u nees ; %u/%u particules egales a leur jumelle ; "
				   "plafond 25 : max %u vivantes, %u refusees par le systeme, %u par l'emetteur\n",
				   b.Bilan().refuseesEmetteur, b.Bilan().naissances, a.Bilan().naissances, trouvees, verifiees,
				   maxVivantes, c.Bilan().refuseesPlafond, c.Bilan().refuseesEmetteur);
	ASSERT_TRUE_MSG(b.Bilan().refuseesEmetteur > 20u && b.Bilan().naissances > 40u, "le plafond mord, puis on renait");
	ASSERT_TRUE_MSG(trouvees == verifiees && verifiees > 0u, "chaque particule est sa jumelle sans plafond, au bit");
	ASSERT_TRUE_MSG(comptes, "tentatives = nees + refusees");
	ASSERT_TRUE_MSG(maxVivantes == 25u && c.Bilan().refuseesPlafond > 0u && c.Bilan().refuseesEmetteur == 0u,
					"le plafond du systeme compte ses refus a part");
}

TEST_CASE(NKVFXCoreProducteur, P5_CourbesEtPlanchePortees) {
	const vfx::NkVfxSysteme s = Riche(99u);
	vfx::NkVfxProducteur p;
	p.Commencer(s, gA, CAPACITE);
	for (uint32 i = 0; i < 90u; ++i) {
		p.Pas();
	}
	uint32 justes = 0u;
	uint32 vues = 0u;
	for (uint32 i = 0; i < p.Nb(); ++i) {
		const vfx::NkVfxParticule &q = p.Particules()[i];
		const vfx::NkVfxEmetteur &em = s.emetteurs[q.emetteur];
		float32 u = q.age / q.vie;
		u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
		float32 taille = em.tailleDebut + (em.tailleFin - em.tailleDebut) * u;
		if (em.courbeTaille.present) {
			taille *= vfx::NkVfxEvaluer(em.courbeTaille, u);
		}
		const float32 angle = em.courbeRotation.present ? vfx::NkVfxEvaluer(em.courbeRotation, u) : 0.f;
		const uint32 image = em.images.present ? vfx::NkVfxImageAuTemps(em.images, q.age, q.vie, q.tirage) : 0u;
		bool bon = Bits(q.taille) == Bits(taille) && Bits(q.angle) == Bits(angle) && q.image == image;
		if (em.degrade.present) {
			bon = bon && q.couleur == vfx::NkVfxEvaluer(em.degrade, u);
		}
		justes += bon ? 1u : 0u;
		++vues;
	}
	// Une courbe de vitesse nulle fige les particules (zone point : elles restent à l'origine).
	vfx::NkVfxSysteme fige;
	fige.nbEmetteurs = 1u;
	Nommer(fige.emetteurs[0].nom, "fige");
	fige.emetteurs[0].gravite = 3.f;
	vfx::NkVfxSysteme bouge = fige;
	Courbe(fige.emetteurs[0].courbeVitesse, vfx::NkVfxInterpolation::NK_PALIER, 0.f, 0.f);
	vfx::NkVfxProducteur f, g;
	f.Commencer(fige, gB, CAPACITE);
	g.Commencer(bouge, gC, CAPACITE);
	for (uint32 i = 0; i < 30u; ++i) {
		f.Pas();
		g.Pas();
	}
	uint32 figees = 0u;
	uint32 bougees = 0u;
	for (uint32 i = 0; i < f.Nb(); ++i) {
		figees += (f.Particules()[i].x == 0.f && f.Particules()[i].y == 0.f) ? 1u : 0u;
	}
	for (uint32 i = 0; i < g.Nb(); ++i) {
		bougees += (g.Particules()[i].x != 0.f || g.Particules()[i].y != 0.f) ? 1u : 0u;
	}
	NkPrintfSortie("[P5] %u/%u particules a l'allure de leurs courbes ; vitesse nulle : %u/%u figees ; sans courbe : "
				   "%u/%u bougent (les nees de ce pas n'ont pas bouge)\n",
				   justes, vues, figees, f.Nb(), bougees, g.Nb());
	ASSERT_TRUE_MSG(vues > 30u && justes == vues, "taille, couleur, angle, image : ceux des courbes et de la planche");
	ASSERT_TRUE_MSG(f.Nb() > 5u && figees == f.Nb(), "une courbe de vitesse nulle fige les particules");
	ASSERT_TRUE_MSG(bougees > 0u, "NEGATIF : sans elle, elles bougent");
}

TEST_CASE(NKVFXCoreProducteur, P6_FormatDesSousEmetteurs) {
	struct Cas {
			const char *texte;
			bool lu;
	};
	const Cas cas[5] = {
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=z nombre=2 chance=1 heritage=0\nfin\n", false},
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=a nombre=2 chance=1 heritage=0\nfin\n", false},
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=b\nfin\nemetteur nom=b\nsousNaissance cible=a\nfin\n", false},
		{"nkvfx 1\nemetteur nom=a\nsousMort cible=b\nfin\nemetteur nom=b\nfin\n", false},
		{"nkvfx 2\nemetteur nom=a\nsousMort cible=b nombre=3 chance=0.25 heritage=0.5\nfin\nemetteur nom=b\n"
		 "sousNaissance cible=c nombre=64 chance=1 heritage=0\nfin\nemetteur nom=c\nfin\n",
		 true}};
	uint32 justes = 0u;
	vfx::NkVfxSysteme chaine;
	for (uint32 i = 0; i < 5u; ++i) {
		vfx::NkVfxSysteme s;
		vfx::NkVfxErreurFormat e;
		const bool lu = vfx::NkVfxLireTexte(cas[i].texte, Longueur(cas[i].texte), s, &e);
		justes += lu == cas[i].lu ? 1u : 0u;
		if (lu != cas[i].lu) {
			NkPrintfSortie("[P6] cas %u : lu=%d ligne=%u raison=%s\n", i, lu ? 1 : 0, e.ligne,
						   e.raison != nullptr ? e.raison : "-");
		}
		if (lu) {
			chaine = s;
		}
	}
	const uint32 n = vfx::NkVfxEcrireTexte(chaine, gTexte, sizeof(gTexte));
	vfx::NkVfxSysteme relu;
	const bool aller = n > 0u && vfx::NkVfxLireTexte(gTexte, n, relu);
	const vfx::NkVfxModuleSous &m0 = relu.emetteurs[0].sousMort;
	const vfx::NkVfxModuleSous &m1 = relu.emetteurs[1].sousNaissance;
	const bool auBit = aller && m0.present && m0.nombre == 3u && Bits(m0.chance) == Bits(0.25f) &&
					   Bits(m0.heritage) == Bits(0.5f) && m0.cible[0] == 'b' && m0.cible[1] == '\0' && m1.present &&
					   m1.nombre == 64u && m1.cible[0] == 'c' && !relu.emetteurs[2].sousMort.present;
	vfx::NkVfxSysteme cycle = chaine;
	Nommer(cycle.emetteurs[2].sousMort.cible, "a");
	cycle.emetteurs[2].sousMort.present = true;
	const uint32 nCycle = vfx::NkVfxEcrireTexte(cycle, gTexte, sizeof(gTexte));
	NkPrintfSortie("[P6] %u cas justes sur 5 ; aller-retour au bit %d ; cycle ecrit : %u octets\n", justes,
				   auBit ? 1 : 0, nCycle);
	ASSERT_TRUE_MSG(justes == 5u, "cible inconnue, soi-meme, cycle, v1 : refuses ; la chaine passe");
	ASSERT_TRUE_MSG(auBit, "la chaine fait l'aller-retour au bit");
	ASSERT_TRUE_MSG(nCycle == 0u, "un cycle ne s'ecrit pas");
}
