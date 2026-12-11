// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// test_format.cpp (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, vfx-5, 11/12/2026)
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

#include "NKCore/Text/NkSortie.h"
#include "NKVFXCore/NkVfxFormat.h"

using namespace nkentseu;

namespace {
	constexpr uint32 TAMPON = 16384u;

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

	void Nommer(vfx::NkVfxEmetteur &e, const char *nom) {
		uint32 i = 0u;
		for (; nom[i] != '\0' && i + 1u < vfx::NK_VFX_NOM_MAX; ++i) {
			e.nom[i] = nom[i];
		}
		for (; i < vfx::NK_VFX_NOM_MAX; ++i) {
			e.nom[i] = '\0';
		}
	}

	uint32 Longueur(const char *s) {
		uint32 n = 0u;
		while (s[n] != '\0') {
			++n;
		}
		return n;
	}

	bool Contient(const char *texte, const char *motif) {
		const uint32 n = Longueur(motif);
		for (const char *p = texte; *p != '\0'; ++p) {
			uint32 i = 0u;
			while (i < n && p[i] == motif[i]) {
				++i;
			}
			if (i == n) {
				return true;
			}
		}
		return false;
	}

	/// (vfx-7) Un nom dans un tableau de NK_VFX_NOM_MAX octets (la cible d'un sous-émetteur).
	void NommerCible(char *dst, const char *nom) {
		uint32 i = 0u;
		for (; nom[i] != '\0' && i + 1u < vfx::NK_VFX_NOM_MAX; ++i) {
			dst[i] = nom[i];
		}
		for (; i < vfx::NK_VFX_NOM_MAX; ++i) {
			dst[i] = '\0';
		}
	}

	/// Chaque champ de l'émetteur k reçoit une valeur différente du défaut (et des autres émetteurs).
	void Remplir(vfx::NkVfxEmetteur &e, uint32 k) {
		const float32 f = static_cast<float32>(k + 1u);
		e.debit = 12.5f * f;
		e.duree = 1.f / 3.f;
		e.rafale = 7u + k;
		e.boucle = (k % 2u) == 0u;
		e.zone = static_cast<vfx::NkVfxZone>((k + 1u) % 4u);
		e.rayonZone = 0.1f * f;
		e.largeurZone = 1e-7f * f;
		e.vieMin = 0.35f;
		e.vieMax = 2.75f * f;
		e.vitesseMin = -0.f;
		e.vitesseMax = 123456.789f;
		e.direction = 1.5707963f;
		e.dispersion = DeBits(1u + k); // dénormal
		e.gravite = -9.81f;
		e.frein = 3.4e38f;
		e.tailleDebut = 0.2f / f;
		e.tailleFin = 1.17549435e-38f; // plus petit normal
		e.couleurDebut = 0xFF9A48FFu - k;
		e.couleurMilieu = 0x00000000u + k;
		e.couleurFin = 0x12345678u;
		e.forme = static_cast<vfx::NkVfxForme>((k + 2u) % 4u);
		e.additif = (k % 2u) == 1u;
		e.graine = 0xFFFFFFFFu - k;
		e.maxParticules = 64u * (k + 1u);
		e.trainee.present = k != 1u;
		e.trainee.points = 9u + k;
		e.trainee.intervalle = 0.016666668f;
		e.trainee.largeur = 0.7f;
		e.trainee.opacite = DeBits(0x7FC00000u); // NaN
		e.lumiere.present = k != 2u;
		e.lumiere.intensite = 0.06f * f;
		e.lumiere.portee = DeBits(0x7F800000u); // infini
		e.lumiere.attenuation = 2.5f;
		e.lumiere.cellule = 0.65f;
		e.lumiere.groupesMax = 3u + k;
		e.lumiere.couleur = 0xFFC080FFu;
		e.lumiere.chaleur = 0.123456789f;
		e.lumiere.halo = 1e-6f * f;
		e.distorsion.present = k != 0u;
		e.distorsion.force = 0.04f * f;
		e.distorsion.longueur = 0.31f;
		e.distorsion.vitesse = 0.95f;
		e.distorsion.bord = 0.55f;
		e.distorsion.pas = 0.061f;
		e.distorsion.graine = 42u + k;
		e.distorsion.suitEmetteur = (k % 2u) == 1u;
		// (vfx-7, v2) Les courbes, présentes selon l'émetteur, aux instants et valeurs retorses.
		e.courbeTaille.present = k != 2u;
		e.courbeTaille.mode = static_cast<vfx::NkVfxInterpolation>(k % 3u);
		e.courbeTaille.nb = 3u + k;
		for (uint32 i = 0; i < e.courbeTaille.nb; ++i) {
			e.courbeTaille.cles[i].t = static_cast<float32>(i) / static_cast<float32>(e.courbeTaille.nb - 1u);
			e.courbeTaille.cles[i].v = 1.f / 3.f + static_cast<float32>(i) * f;
		}
		e.courbeVitesse.present = k != 0u;
		e.courbeVitesse.mode = vfx::NkVfxInterpolation::NK_LISSE;
		e.courbeVitesse.nb = 1u;
		e.courbeVitesse.cles[0].t = 0.5f;
		e.courbeVitesse.cles[0].v = DeBits(0x7FC00000u); // NaN
		e.courbeRotation.present = true;
		e.courbeRotation.mode = vfx::NkVfxInterpolation::NK_PALIER;
		e.courbeRotation.nb = vfx::NK_VFX_CLES_MAX;
		for (uint32 i = 0; i < vfx::NK_VFX_CLES_MAX; ++i) {
			e.courbeRotation.cles[i].t = DeBits(i * 3u); // 0 puis des dénormaux croissants
			e.courbeRotation.cles[i].v = -1e-7f * static_cast<float32>(i + k);
		}
		e.degrade.present = k != 1u;
		e.degrade.mode = vfx::NkVfxInterpolation::NK_LINEAIRE;
		e.degrade.nb = 2u + k;
		for (uint32 i = 0; i < e.degrade.nb; ++i) {
			e.degrade.cles[i].t = static_cast<float32>(i) / static_cast<float32>(e.degrade.nb - 1u);
			e.degrade.cles[i].couleur = 0x01020304u * (i + 1u) + k;
		}
		// (vfx-7, v2) La planche d'images.
		e.images.present = k != 0u;
		e.images.colonnes = 2u + k;
		e.images.lignes = 64u;
		e.images.nombre = 5u + k;
		e.images.cadence = 1.f / 3.f;
		e.images.hasard = (k % 2u) == 1u;
		e.images.boucle = k == 2u;
		// (vfx-7, v2) Les sous-émetteurs : flammes -> braises à la mort, braises -> fumée à la naissance (une chaîne).
		e.sousMort.present = k == 0u;
		NommerCible(e.sousMort.cible, "braises");
		e.sousMort.nombre = 64u;
		e.sousMort.chance = 1.f / 3.f;
		e.sousMort.heritage = -0.f;
		e.sousNaissance.present = k == 1u;
		NommerCible(e.sousNaissance.cible, "fumée-légère");
		e.sousNaissance.nombre = 1u;
		e.sousNaissance.chance = 0.f;
		e.sousNaissance.heritage = 1e-7f;
		// (vfx-7, v2, point 4) Ce que les presets d'Unkeny règlent en plus.
		e.graviteX = -0.15f * f;
		e.decalageX = 1e-7f;
		e.decalageY = -2.5f * f;
		e.vent.present = k != 1u;
		e.vent.prise = 0.55f;
		e.vent.souffle = 9.f * f;
		e.eclairage.present = k != 0u;
		e.eclairage.couleur = 0xFFB060FFu - k;
		e.eclairage.intensite = 2.5f;
		e.eclairage.portee = 8.f * f;
		e.eclairage.scintillement = 0.3f;
		e.eclairage.ombres = (k % 2u) == 0u;
	}

	vfx::NkVfxSysteme Exemple() {
		vfx::NkVfxSysteme s;
		s.graine = 20261211u;
		s.plafond = 4096u;
		s.espace = vfx::NkVfxEspace::NK_LOCAL;
		s.dimension = vfx::NkVfxDimension::NK_25D;
		s.nbEmetteurs = 3u;
		const char *noms[3] = {"flammes", "braises", "fumée-légère"};
		for (uint32 k = 0; k < 3u; ++k) {
			Remplir(s.emetteurs[k], k);
			Nommer(s.emetteurs[k], noms[k]);
		}
		return s;
	}

#define NK_DIFF_R(x)                                                                                                   \
	if (Bits(a.x) != Bits(b.x)) {                                                                                       \
		return #x;                                                                                                     \
	}
#define NK_DIFF_V(x)                                                                                                   \
	if (a.x != b.x) {                                                                                                  \
		return #x;                                                                                                     \
	}

	/// Le nom du premier champ qui diffère (au bit pour les flottants), nullptr si tout est égal.
	const char *Difference(const vfx::NkVfxEmetteur &a, const vfx::NkVfxEmetteur &b) {
		for (uint32 i = 0; i < vfx::NK_VFX_NOM_MAX; ++i) {
			NK_DIFF_V(nom[i])
		}
		NK_DIFF_R(debit) NK_DIFF_R(duree) NK_DIFF_V(rafale) NK_DIFF_V(boucle) NK_DIFF_V(zone) NK_DIFF_R(rayonZone)
		NK_DIFF_R(largeurZone) NK_DIFF_R(vieMin) NK_DIFF_R(vieMax) NK_DIFF_R(vitesseMin) NK_DIFF_R(vitesseMax)
		NK_DIFF_R(direction) NK_DIFF_R(dispersion) NK_DIFF_R(gravite) NK_DIFF_R(frein) NK_DIFF_R(tailleDebut)
		NK_DIFF_R(tailleFin) NK_DIFF_V(couleurDebut) NK_DIFF_V(couleurMilieu) NK_DIFF_V(couleurFin) NK_DIFF_V(forme)
		NK_DIFF_V(additif) NK_DIFF_V(graine) NK_DIFF_V(maxParticules)
		// Un module ABSENT ne porte rien dans la description (pas de ligne) : seuls ses réglages présents comptent.
		NK_DIFF_V(trainee.present)
		if (a.trainee.present) {
			NK_DIFF_V(trainee.points) NK_DIFF_R(trainee.intervalle) NK_DIFF_R(trainee.largeur) NK_DIFF_R(trainee.opacite)
		}
		NK_DIFF_V(lumiere.present)
		if (a.lumiere.present) {
			NK_DIFF_R(lumiere.intensite) NK_DIFF_R(lumiere.portee) NK_DIFF_R(lumiere.attenuation)
			NK_DIFF_R(lumiere.cellule) NK_DIFF_V(lumiere.groupesMax) NK_DIFF_V(lumiere.couleur)
			NK_DIFF_R(lumiere.chaleur) NK_DIFF_R(lumiere.halo)
		}
		NK_DIFF_V(distorsion.present)
		if (a.distorsion.present) {
			NK_DIFF_R(distorsion.force) NK_DIFF_R(distorsion.longueur) NK_DIFF_R(distorsion.vitesse)
			NK_DIFF_R(distorsion.bord) NK_DIFF_R(distorsion.pas) NK_DIFF_V(distorsion.graine)
			NK_DIFF_V(distorsion.suitEmetteur)
		}
		// (vfx-7, v2) Les courbes : seules les clés portées comptent.
#define NK_DIFF_COURBE(c)                                                                                              \
	NK_DIFF_V(c.present)                                                                                               \
	if (a.c.present) {                                                                                                 \
		NK_DIFF_V(c.mode) NK_DIFF_V(c.nb) for (uint32 i = 0; i < a.c.nb && i < vfx::NK_VFX_CLES_MAX; ++i) {            \
			NK_DIFF_R(c.cles[i].t) NK_DIFF_R(c.cles[i].v)                                                              \
		}                                                                                                              \
	}
		NK_DIFF_COURBE(courbeVitesse) NK_DIFF_COURBE(courbeRotation) NK_DIFF_COURBE(courbeTaille)
#undef NK_DIFF_COURBE
		NK_DIFF_V(degrade.present)
		if (a.degrade.present) {
			NK_DIFF_V(degrade.mode) NK_DIFF_V(degrade.nb) for (uint32 i = 0; i < a.degrade.nb && i < vfx::NK_VFX_CLES_MAX;
															  ++i) {
				NK_DIFF_R(degrade.cles[i].t) NK_DIFF_V(degrade.cles[i].couleur)
			}
		}
		NK_DIFF_V(images.present)
		if (a.images.present) {
			NK_DIFF_V(images.colonnes) NK_DIFF_V(images.lignes) NK_DIFF_V(images.nombre) NK_DIFF_R(images.cadence)
			NK_DIFF_V(images.hasard) NK_DIFF_V(images.boucle)
		}
#define NK_DIFF_SOUS(m)                                                                                                \
	NK_DIFF_V(m.present)                                                                                               \
	if (a.m.present) {                                                                                                 \
		for (uint32 i = 0; i < vfx::NK_VFX_NOM_MAX; ++i) {                                                             \
			NK_DIFF_V(m.cible[i])                                                                                      \
		}                                                                                                              \
		NK_DIFF_V(m.nombre) NK_DIFF_R(m.chance) NK_DIFF_R(m.heritage)                                                  \
	}
		NK_DIFF_SOUS(sousNaissance) NK_DIFF_SOUS(sousMort)
#undef NK_DIFF_SOUS
		NK_DIFF_R(graviteX) NK_DIFF_R(decalageX) NK_DIFF_R(decalageY) NK_DIFF_V(vent.present)
		if (a.vent.present) {
			NK_DIFF_R(vent.prise) NK_DIFF_R(vent.souffle)
		}
		NK_DIFF_V(eclairage.present)
		if (a.eclairage.present) {
			NK_DIFF_V(eclairage.couleur) NK_DIFF_R(eclairage.intensite) NK_DIFF_R(eclairage.portee)
			NK_DIFF_R(eclairage.scintillement) NK_DIFF_V(eclairage.ombres)
		}
		return nullptr;
	}

	const char *Difference(const vfx::NkVfxSysteme &a, const vfx::NkVfxSysteme &b) {
		NK_DIFF_V(graine) NK_DIFF_V(plafond) NK_DIFF_V(espace) NK_DIFF_V(dimension) NK_DIFF_V(nbEmetteurs)
		for (uint32 k = 0; k < a.nbEmetteurs && k < vfx::NK_VFX_EMETTEURS_MAX; ++k) {
			const char *d = Difference(a.emetteurs[k], b.emetteurs[k]);
			if (d != nullptr) {
				return d;
			}
		}
		return nullptr;
	}

#undef NK_DIFF_R
#undef NK_DIFF_V

	bool MemesOctets(const char *a, uint32 na, const char *b, uint32 nb) {
		if (na != nb) {
			return false;
		}
		for (uint32 i = 0; i < na; ++i) {
			if (a[i] != b[i]) {
				return false;
			}
		}
		return true;
	}

	bool EstParDefaut(const vfx::NkVfxSysteme &s) {
		const vfx::NkVfxSysteme d;
		return Difference(s, d) == nullptr && s.nbEmetteurs == 0u;
	}

	char gT1[TAMPON];
	char gT2[TAMPON];
} // namespace

TEST_CASE(NKVFXCoreFormat, F1_AllerRetourAuBit) {
	const vfx::NkVfxSysteme s = Exemple();
	const uint32 n = vfx::NkVfxEcrireTexte(s, gT1, TAMPON);
	ASSERT_TRUE_MSG(n > 0u, "le systeme s'ecrit");
	vfx::NkVfxSysteme relu;
	vfx::NkVfxErreurFormat err;
	ASSERT_TRUE_MSG(vfx::NkVfxLireTexte(gT1, n, relu, &err), "le texte ecrit se relit");
	const char *d = Difference(s, relu);
	if (d != nullptr) {
		NkPrintfSortie("[F1] premier champ different : %s\n", d);
	}
	ASSERT_TRUE_MSG(d == nullptr, "chaque champ revient au bit pres");
	// NÉGATIF 1 : le comparateur voit un seul ulp.
	vfx::NkVfxSysteme abime = relu;
	abime.emetteurs[1].lumiere.chaleur = DeBits(Bits(abime.emetteurs[1].lumiere.chaleur) ^ 1u);
	ASSERT_TRUE_MSG(Difference(s, abime) != nullptr, "NEGATIF : un ulp change est vu");
	// NÉGATIF 2 : six chiffres écrits à la main ne rendent pas 1/3.
	const char *t = "nkvfx 1\nemetteur nom=a\napparition duree=0.333333\nfin\n";
	vfx::NkVfxSysteme six;
	ASSERT_TRUE_MSG(vfx::NkVfxLireTexte(t, Longueur(t), six), "le texte a six chiffres se lit");
	ASSERT_TRUE_MSG(Bits(six.emetteurs[0].duree) != Bits(1.f / 3.f), "NEGATIF : 0.333333 n'est pas 1/3 au bit");
}

TEST_CASE(NKVFXCoreFormat, F2_AllerRetourALOctet) {
	const vfx::NkVfxSysteme s = Exemple();
	const uint32 n1 = vfx::NkVfxEcrireTexte(s, gT1, TAMPON);
	vfx::NkVfxSysteme relu;
	ASSERT_TRUE_MSG(n1 > 0u && vfx::NkVfxLireTexte(gT1, n1, relu), "ecrit puis relu");
	const uint32 n2 = vfx::NkVfxEcrireTexte(relu, gT2, TAMPON);
	ASSERT_TRUE_MSG(MemesOctets(gT1, n1, gT2, n2), "ecrire(lire(ecrire(s))) = ecrire(s), memes octets");
	// Un texte non canonique : il se lit, et sa réécriture est la forme canonique des mêmes valeurs.
	const char *libre = "# un feu ecrit a la main\r\n"
						"nkvfx   1\r\n"
						"\r\n"
						"emetteur   nom=feu    # le nom\r\n"
						"\tvie max=1 min=0.60\r\n"
						"apparition debit=+20 duree=1e0 rafale=0\r\n"
						"lumiere halo=0 intensite=0.06  groupes=6\r\n"
						"mouvement dispersion=0.30 direction=1.5707963\r\n"
						"taille debut=2e-1 fin=0.05\r\n"
						"fin\r\n";
	vfx::NkVfxSysteme lu;
	vfx::NkVfxErreurFormat err;
	const bool ok = vfx::NkVfxLireTexte(libre, Longueur(libre), lu, &err);
	if (!ok) {
		NkPrintfSortie("[F2] refus ligne %u : %s\n", err.ligne, err.raison != nullptr ? err.raison : "?");
	}
	ASSERT_TRUE_MSG(ok, "le texte non canonique se lit");
	vfx::NkVfxSysteme attendu;
	attendu.nbEmetteurs = 1u;
	Nommer(attendu.emetteurs[0], "feu");
	attendu.emetteurs[0].lumiere.present = true;
	ASSERT_TRUE_MSG(Difference(lu, attendu) == nullptr, "le texte libre donne les valeurs attendues");
	const uint32 nl = vfx::NkVfxEcrireTexte(lu, gT1, TAMPON);
	const uint32 na = vfx::NkVfxEcrireTexte(attendu, gT2, TAMPON);
	ASSERT_TRUE_MSG(nl > 0u && MemesOctets(gT1, nl, gT2, na), "sa reecriture est la forme canonique");
	ASSERT_TRUE_MSG(!MemesOctets(gT1, nl, libre, Longueur(libre)), "NEGATIF : l'entree libre n'est pas deja canonique");
}

TEST_CASE(NKVFXCoreFormat, F3_FlottantsAuHasard) {
	uint32 x = 0x9E3779B9u;
	uint32 ecarts = 0u;
	uint32 replisUtiles = 0u;
	uint32 tires = 0u;
	vfx::NkVfxSysteme s;
	s.nbEmetteurs = 1u;
	Nommer(s.emetteurs[0], "h");
	while (tires < 20000u) {
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		if ((x & 0x7F800000u) == 0x7F800000u) {
			continue; // NaN et infinis : couverts par F1
		}
		++tires;
		const float32 v = DeBits(x);
		s.emetteurs[0].debit = v;
		const uint32 n = vfx::NkVfxEcrireTexte(s, gT1, TAMPON);
		vfx::NkVfxSysteme relu;
		if (n == 0u || !vfx::NkVfxLireTexte(gT1, n, relu) || Bits(relu.emetteurs[0].debit) != x) {
			++ecarts;
			continue;
		}
		const float32 a = v < 0.f ? -v : v;
		if (a >= 1e-6f && a <= 1e6f && Contient(gT1, "debit=b")) {
			++replisUtiles;
		}
	}
	NkPrintfSortie("[F3] %u tires, %u ecarts au bit, %u replis sur les bits dans [1e-6, 1e6]\n", tires, ecarts,
				   replisUtiles);
	ASSERT_TRUE_MSG(ecarts == 0u, "aucun flottant ne change au bit");
	ASSERT_TRUE_MSG(replisUtiles == 0u, "le decimal suffit dans [1e-6, 1e6]");
}

TEST_CASE(NKVFXCoreFormat, F4_Lisible) {
	vfx::NkVfxSysteme s;
	s.nbEmetteurs = 1u;
	Nommer(s.emetteurs[0], "feu");
	const uint32 n = vfx::NkVfxEcrireTexte(s, gT1, TAMPON);
	ASSERT_TRUE_MSG(n > 0u, "le systeme par defaut s'ecrit");
	ASSERT_TRUE_MSG(Contient(gT1, "nkvfx 2\nsysteme graine=1 plafond=1024 espace=monde dimension=2d\n"), "en-tete");
	ASSERT_TRUE_MSG(!Contient(gT1, "courbe") && !Contient(gT1, "degrade"), "(v2) aucune ligne de courbe absente");
	ASSERT_TRUE_MSG(Contient(gT1, "\nvie min=0.6 max=1\n"), "vie min=0.6 max=1");
	ASSERT_TRUE_MSG(Contient(gT1, " direction=1.5707963 dispersion=0.3 "), "le decimal le plus court");
	ASSERT_TRUE_MSG(!Contient(gT1, "trainee") && !Contient(gT1, "lumiere") && !Contient(gT1, "distorsion"),
					"aucune ligne de module absent");
	ASSERT_TRUE_MSG(Contient(gT1, "\nfin\n"), "l'emetteur se clot");
}

TEST_CASE(NKVFXCoreFormat, F5_Strict) {
	struct Cas {
			const char *faux;
			const char *juste;
			uint32 ligne;
	};
	static char neuf[1024];
	{
		uint32 k = 0u;
		const char *tete = "nkvfx 1\n";
		for (uint32 i = 0; tete[i] != '\0'; ++i) {
			neuf[k++] = tete[i];
		}
		for (uint32 e = 0; e < 9u; ++e) {
			const char *l = "emetteur nom=e";
			for (uint32 i = 0; l[i] != '\0'; ++i) {
				neuf[k++] = l[i];
			}
			neuf[k++] = static_cast<char>('0' + e);
			const char *f = "\nfin\n";
			for (uint32 i = 0; f[i] != '\0'; ++i) {
				neuf[k++] = f[i];
			}
		}
		neuf[k] = '\0';
	}
	const Cas cas[11] = {
		{"", "nkvfx 1\n", 0u},
		{"nkvfx 3\n", "nkvfx 2\n", 1u}, // (vfx-7) la v2 se lit désormais : la version inconnue est la 3
		{"nkvfx 1\nemetteur nom=a\napparition debi=3\nfin\n", "nkvfx 1\nemetteur nom=a\napparition debit=3\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\nvie min=0,6\nfin\n", "nkvfx 1\nemetteur nom=a\nvie min=0.6\nfin\n", 3u},
		{"nkvfx 1\nvie min=0.6\n", "nkvfx 1\nemetteur nom=a\nvie min=0.6\nfin\n", 2u},
		{"nkvfx 1\nemetteur nom=a\n", "nkvfx 1\nemetteur nom=a\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\ncouleur debut=FFFFFFF\nfin\n", "nkvfx 1\nemetteur nom=a\ncouleur debut=FFFFFFFF\nfin\n",
		 3u},
		{"nkvfx 1\nemetteur nom=a\napparition boucle=peut-etre\nfin\n",
		 "nkvfx 1\nemetteur nom=a\napparition boucle=non\nfin\n", 3u},
		{neuf, "nkvfx 1\nemetteur nom=a\nfin\nemetteur nom=b\nfin\n", 18u},
		{"nkvfx 1\nemetteur\nfin\n", "nkvfx 1\nemetteur nom=x\nfin\n", 2u},
		{"nkvfx 1\nemetteur nom=a\ndebit=3\nfin\n", "nkvfx 1\nemetteur nom=a\napparition debit=3\nfin\n", 3u}};
	uint32 refusJustes = 0u;
	uint32 corrigesLus = 0u;
	for (uint32 i = 0; i < 11u; ++i) {
		vfx::NkVfxSysteme s = Exemple(); // une sortie déjà remplie : elle doit revenir au défaut
		vfx::NkVfxErreurFormat err;
		const bool lu = vfx::NkVfxLireTexte(cas[i].faux, Longueur(cas[i].faux), s, &err);
		const bool bon = !lu && err.ligne == cas[i].ligne && err.raison != nullptr && EstParDefaut(s);
		if (bon) {
			++refusJustes;
		} else {
			NkPrintfSortie("[F5] cas %u : lu=%d ligne=%u (attendu %u) raison=%s defaut=%d\n", i, lu ? 1 : 0, err.ligne,
						   cas[i].ligne, err.raison != nullptr ? err.raison : "-", EstParDefaut(s) ? 1 : 0);
		}
		vfx::NkVfxSysteme c;
		if (vfx::NkVfxLireTexte(cas[i].juste, Longueur(cas[i].juste), c)) {
			++corrigesLus;
		} else {
			NkPrintfSortie("[F5] cas %u corrige refuse\n", i);
		}
	}
	NkPrintfSortie("[F5] %u refus a la bonne ligne sur 11, %u corriges lus sur 11\n", refusJustes, corrigesLus);
	ASSERT_TRUE_MSG(refusJustes == 11u, "chaque faute est refusee a sa ligne, sortie remise au defaut");
	ASSERT_TRUE_MSG(corrigesLus == 11u, "NEGATIF : les memes textes corriges passent");
}

TEST_CASE(NKVFXCoreFormat, F6_Tampon) {
	const vfx::NkVfxSysteme s = Exemple();
	const uint32 n = vfx::NkVfxEcrireTexte(s, gT1, TAMPON);
	ASSERT_TRUE_MSG(n > 0u && n + 16u < TAMPON, "reference");
	for (uint32 i = 0; i < TAMPON; ++i) {
		gT2[i] = 0x5A;
	}
	ASSERT_TRUE_MSG(vfx::NkVfxEcrireTexte(s, gT2, n + 1u) == n && MemesOctets(gT1, n, gT2, n) && gT2[n] == '\0',
					"capacite juste : le texte entier");
	for (uint32 i = 0; i < TAMPON; ++i) {
		gT2[i] = 0x5A;
	}
	const uint32 court = vfx::NkVfxEcrireTexte(s, gT2, n);
	bool intact = true;
	for (uint32 i = n; i < n + 16u; ++i) {
		intact = intact && gT2[i] == 0x5A;
	}
	ASSERT_TRUE_MSG(court == 0u && gT2[0] == '\0' && intact, "un octet de moins : 0, chaine vide, rien au-dela");
	vfx::NkVfxSysteme mauvais = s;
	Nommer(mauvais.emetteurs[1], "deux mots");
	ASSERT_TRUE_MSG(vfx::NkVfxEcrireTexte(mauvais, gT2, TAMPON) == 0u, "nom avec espace refuse");
	mauvais = s;
	mauvais.nbEmetteurs = vfx::NK_VFX_EMETTEURS_MAX + 1u;
	ASSERT_TRUE_MSG(vfx::NkVfxEcrireTexte(mauvais, gT2, TAMPON) == 0u, "trop d'emetteurs refuse");
}

// F7 (vfx-7, 11/12/2026) LA VERSION 1 SE LIT TOUJOURS, LA VERSION 2 S'ÉCRIT :
//   - un texte v1 CANONIQUE (tel que l'écrivain v1 le rendait, gelé ici) se lit, au bit sur les champs posés ; aucun
//     module de la v2 n'en sort présent ; réécrit, il rend « nkvfx 2 » puis EXACTEMENT le même corps (sans module v2,
//     la v2 n'ajoute aucune ligne) ;
//   - une section ou une clé de la v2 dans un texte « nkvfx 1 » est refusée à sa ligne ; NÉGATIF : le même texte
//     sous « nkvfx 2 » se lit ; CONTRE-ÉPREUVE du code : vfx-format-version-ignoree le rougit ;
//   - six courbes fautives sont refusées à leur ligne (aucune clé, instants décroissants, égaux, > 1, neuf clés, mode
//     inconnu) ; NÉGATIF : corrigées, elles passent ; une courbe invalide ne s'écrit pas (0).
TEST_CASE(NKVFXCoreFormat, F7_VersionUnEtDeux) {
	const char *corps = "systeme graine=7 plafond=512 espace=local dimension=2.5d\n"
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
	// (point 4) Réécrit en v2 : les clés v2 des sections v1 (decalageX, decalageY, graviteX) apparaissent à 0, aucune
	// ligne de plus (aucun module v2 n'est présent).
	const char *corps2 = "systeme graine=7 plafond=512 espace=local dimension=2.5d\n"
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
	for (uint32 i = 0; corps[i] != '\0'; ++i) {
		v1[n1++] = corps[i];
	}
	for (uint32 i = 0; corps2[i] != '\0'; ++i) {
		v2[n2++] = corps2[i];
	}
	v1[n1] = '\0';
	v2[n2] = '\0';
	vfx::NkVfxSysteme s;
	vfx::NkVfxErreurFormat err;
	const bool lu = vfx::NkVfxLireTexte(v1, n1, s, &err);
	if (!lu) {
		NkPrintfSortie("[F7] v1 refuse ligne %u : %s\n", err.ligne, err.raison != nullptr ? err.raison : "-");
	}
	ASSERT_TRUE_MSG(lu, "le texte v1 se lit");
	const vfx::NkVfxEmetteur &e = s.emetteurs[0];
	ASSERT_TRUE_MSG(s.nbEmetteurs == 1u && s.graine == 7u && s.dimension == vfx::NkVfxDimension::NK_25D, "systeme v1");
	ASSERT_TRUE_MSG(Bits(e.duree) == Bits(0.33333334f) && Bits(e.gravite) == Bits(-1.6f) && e.rafale == 4u &&
						!e.boucle && e.couleurMilieu == 0xFF7A1EC8u && e.lumiere.present && !e.trainee.present,
					"champs v1 au bit");
	ASSERT_TRUE_MSG(!e.courbeVitesse.present && !e.courbeRotation.present && !e.courbeTaille.present &&
						!e.degrade.present && !e.images.present && !e.sousNaissance.present && !e.sousMort.present &&
						!e.vent.present && !e.eclairage.present && e.graviteX == 0.f && e.decalageY == 0.f,
					"aucun module v2 ne sort d'un texte v1");
	const uint32 n = vfx::NkVfxEcrireTexte(s, gT1, TAMPON);
	const bool memes = MemesOctets(gT1, n, v2, n2);
	if (!memes) {
		NkPrintfSortie("[F7] reecrit (%u octets, attendu %u) :\n%s\n", n, n2, gT1);
	}
	ASSERT_TRUE_MSG(memes, "reecrit : nkvfx 2 puis le meme corps (cles v2 a 0), octet pour octet");
	ASSERT_TRUE_MSG(!MemesOctets(gT1, n, v1, n1), "NEGATIF : l'en-tete, lui, a change");

	// Les sections et clés v2 dans un texte v1.
	struct Cas {
			const char *faux;
			const char *juste;
			uint32 ligne;
	};
	const Cas cas[9] = {
		// (point 4) une CLÉ v2 dans une section v1, sous un en-tête v1
		{"nkvfx 1\nemetteur nom=a\nmouvement frein=1 graviteX=0.5\nfin\n",
		 "nkvfx 2\nemetteur nom=a\nmouvement frein=1 graviteX=0.5\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\ncourbeTaille mode=lisse cles=0:1,1:0\nfin\n",
		 "nkvfx 2\nemetteur nom=a\ncourbeTaille mode=lisse cles=0:1,1:0\nfin\n", 3u},
		{"nkvfx 1\nemetteur nom=a\ndegrade cles=0:FFFFFFFF\nfin\n", "nkvfx 2\nemetteur nom=a\ndegrade cles=0:FFFFFFFF\nfin\n",
		 3u},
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
	uint32 refusJustes = 0u;
	uint32 corrigesLus = 0u;
	for (uint32 i = 0; i < 9u; ++i) {
		vfx::NkVfxSysteme r = Exemple();
		vfx::NkVfxErreurFormat er;
		const bool l = vfx::NkVfxLireTexte(cas[i].faux, Longueur(cas[i].faux), r, &er);
		if (!l && er.ligne == cas[i].ligne && EstParDefaut(r)) {
			++refusJustes;
		} else {
			NkPrintfSortie("[F7] cas %u : lu=%d ligne=%u (attendu %u) raison=%s\n", i, l ? 1 : 0, er.ligne, cas[i].ligne,
						   er.raison != nullptr ? er.raison : "-");
		}
		vfx::NkVfxSysteme c;
		if (vfx::NkVfxLireTexte(cas[i].juste, Longueur(cas[i].juste), c)) {
			++corrigesLus;
		} else {
			NkPrintfSortie("[F7] cas %u corrige refuse\n", i);
		}
	}
	NkPrintfSortie("[F7] %u refus a la bonne ligne sur 9, %u corriges lus sur 9\n", refusJustes, corrigesLus);
	ASSERT_TRUE_MSG(refusJustes == 9u, "v2 dans un texte v1, courbes fautives : refuses a leur ligne");
	ASSERT_TRUE_MSG(corrigesLus == 9u, "NEGATIF : corriges, ils passent");
	vfx::NkVfxSysteme invalide = Exemple();
	invalide.emetteurs[0].courbeTaille.present = true;
	invalide.emetteurs[0].courbeTaille.nb = 0u;
	ASSERT_TRUE_MSG(vfx::NkVfxEcrireTexte(invalide, gT2, TAMPON) == 0u, "une courbe sans cle ne s'ecrit pas");
}
