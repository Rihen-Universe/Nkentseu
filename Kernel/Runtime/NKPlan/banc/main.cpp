// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanBanc — le banc du cœur de NKPlan (étape 1 : le format, les surfaces nettes, le contrôle « pieces »).
//
//   NKPlanBanc                      les bancs sur une maison INVENTÉE (jamais un plan réel) ; code 0 si tout passe
//   NKPlanBanc --fichier <f.nkplan> [--ecrire <sortie.nkplan>]
//                                   relit un plan, prouve son aller-retour, écrit ses surfaces nettes pièce par pièce
//                                   et les écarts aux règles (pour comparer un plan à son dossier d'origine)
// Les contre-épreuves : NK_PLAN_MUTATION=<nom> (voir NkPlanMutation) doit rendre ce banc ROUGE (banc/contre_epreuves.sh).
// =============================================================================
#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRegles.h"
#include "NKPlan/NkPlanDessin.h"
#include "NKPlan/NkPlanMaquette.h"
#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanFormes.h" // (FORMES-2) les côtés d'une salle polygonale
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

#if defined(_WIN32)
	#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif
	#include <windows.h>
#else
	#include <unistd.h>
#endif

using namespace nkentseu;
using namespace nkentseu::plan;

namespace {
	void Dire(const NkString &s) {
		const NkString t = s + "\n";
#if defined(_WIN32)
		HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
		if (h == nullptr || h == INVALID_HANDLE_VALUE)
			return;
		DWORD ecrits = 0;
		WriteFile(h, t.CStr(), static_cast<DWORD>(t.Length()), &ecrits, nullptr);
#else
		const char *p = t.CStr();
		nk_size reste = t.Length();
		while (reste > 0) {
			const ssize_t n = write(1, p, reste);
			if (n <= 0)
				return;
			p += n;
			reste -= static_cast<nk_size>(n);
		}
#endif
	}

	int gOk = 0, gRouge = 0;
	void Verdict(bool ok, const char *nom, const NkString &detail) {
		if (ok)
			++gOk;
		else
			++gRouge;
		Dire(NkString(ok ? "OK     " : "ROUGE  ") + nom + (detail.Empty() ? NkString() : NkString(" : ") + detail));
	}

	bool Contient(const NkString &s, const char *f) {
		const char *p = s.CStr();
		nk_size n = 0;
		while (f[n])
			++n;
		if (n == 0)
			return true;
		for (nk_size i = 0; i + n <= s.Length(); ++i) {
			nk_size k = 0;
			while (k < n && p[i + k] == f[k])
				++k;
			if (k == n)
				return true;
		}
		return false;
	}

	nk_size Longueur(const char *s) {
		nk_size n = 0;
		while (s[n])
			++n;
		return n;
	}

	NkString Entier(nk_int64 v) {
		return NkPlanNombreTexte(v * NK_PLAN_PAR_METRE);
	}
	/// Un entier écrit chiffre par chiffre, pour les grands nombres (les volumes en 6 × demi-unités cubes) : Entier
	/// les multiplie par 10 000 et déborde au-delà de 9,2e14 (vu le 23/12 : « murs -840514407370955.1616 »).
	NkString Brut(nk_int64 v) {
		char t[24];
		int i = 23;
		t[i] = 0;
		const bool neg = v < 0;
		nk_uint64 u = neg ? static_cast<nk_uint64>(-(v + 1)) + 1u : static_cast<nk_uint64>(v);
		do {
			t[--i] = static_cast<char>('0' + static_cast<int>(u % 10u));
			u /= 10u;
		} while (u && i > 1);
		if (neg)
			t[--i] = '-';
		return NkString(t + i);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// La maison INVENTÉE des bancs (terrain de 20 x 30 m, maison de 10 x 10 m). Rien d'un plan réel.
	// ---------------------------------------------------------------------------------------------------------------
	const char *kMaison =
		"nkplan 1\n"
		"# une maison inventée pour les bancs\n"
		"titre \"Maison d'exemple (inventée)\"\n"
		"etat \"ESQUISSE\"\n"
		"date \"23/12/2026\"\n"
		"terrain largeur 20 profondeur 30 rue 8 nord 12.5\n"
		"murs ext 0.2 int 0.12\n"
		"ouverts porche loggia terrasse vide galerie\n"
		"besoin chambres 1\n"
		"besoin surface_habitable 150\n"
		"regle chambre_min 10\n"
		"regle douche_min 3\n"
		"regle wc_min 1.5\n"
		"regle couloir 1.2\n"
		"regle blondel 0.6 0.64\n"
		"batiment maison \"La maison\" emprise 5 5 15 15\n"
		"  niveau rdc \"Rez-de-chaussée\" court \"Rez\" z 0 h 3\n"
		"    piece sejour sejour \"Séjour\" rect 5 5 11 13\n"
		"    piece ch chambre \"Chambre\" rect 11 5 15 9\n"
		"    piece sdb eau \"Salle\\nd'eau\" rect 11 9 13 13 chambre ch\n"
		"    piece wc eau \"WC\" rect 13 9 15 11 wc\n"
		"    piece deg circ \"Dégagement\" rect 13 11 15 13\n"
		"    piece ter terrasse \"Terrasse\" rect 5 13 15 15 etiquette 10 14 matiere pierre\n"
		"    porte battant entre sejour ch mur v pos 11 centre 7 largeur 0.9 vers ch charniere min\n"
		"    porte battant entre sejour dehors mur h pos 5 centre 8 largeur 1 vers sejour charniere max nom \"entrée \\\"famille\\\"\" cle\n"
		"    porte coulissante entre deg sdb mur v pos 13 centre 12 largeur 0.8\n"
		"    porte battant entre deg wc mur h pos 11 centre 14 largeur 0.7 vers wc charniere min\n"
		"    porte baie entre sejour ter mur h pos 13 centre 8 largeur 2.4 public\n"
		"    fenetre ch mur v pos 15 centre 7 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors nom \"fenêtre de la chambre\"\n"
		"    fenetre sejour mur v pos 5 centre 9 largeur 2 allege 0.4 hauteur 1.8 vers dehors\n"
		// (23/12) des fenêtres au sud et aux étages : une maison de trois niveaux sans fenêtres n'était pas crédible (vu sur
		// le rendu de la maquette dans NKCraft)
		"    fenetre sejour mur h pos 5 centre 6.2 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre ch mur h pos 5 centre 13 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    cote 5 5 15 5 decalage -1\n"
		"    cote 5 5 5 15 decalage -1.25 \"10,00\"\n"
		"  niveau r1 \"Étage\" court \"Étage\" z 3 h 2.8\n"
		"    piece bur bureau \"Bureau\" rect 5 5 10 13\n"
		"    piece salon sejour \"Salon\" rect 10 5 15 13\n"
		"    piece bal1 terrasse \"Balcon ouest\" rect 5 13 10 14 courbe balcon\n"
		"    piece bal2 terrasse \"Balcon est\" rect 10 13 15 14 muet\n"
		"    sans_mur bur salon\n"
		"    muret bal1 bal2\n"
		"    plein bal1 v 5\n"
		"    porte baie entre bur bal1 mur h pos 13 centre 7.5 largeur 2\n"
		"    porte baie entre salon bal2 mur h pos 13 centre 12.5 largeur 2\n"
		"    fenetre bur mur h pos 5 centre 7.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre bur mur v pos 5 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre salon mur h pos 5 centre 12.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre salon mur v pos 15 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"  niveau r2 \"Appartements\" court \"Appart.\" z 5.8 h 2.8\n"
		"    piece a_sej sejour \"Logement A\" rect 5 5 10 13 logement A\n"
		"    piece b_sej sejour \"Logement B\" rect 10 5 15 13 logement B\n"
		"    piece gal galerie \"Galerie\" rect 5 13 15 14 logement commun\n"
		"    porte battant entre a_sej gal mur h pos 13 centre 7.5 largeur 0.9 vers a_sej charniere min\n"
		"    porte battant entre b_sej gal mur h pos 13 centre 12.5 largeur 0.9 vers b_sej charniere max\n"
		"    fenetre a_sej mur h pos 5 centre 7.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre a_sej mur v pos 5 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre b_sej mur h pos 5 centre 12.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre b_sej mur v pos 15 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n";

	/// Une surface attendue, CALCULÉE À LA MAIN (voir le détail de chaque ligne), en dix-millièmes de mètre par côté.
	struct Attendu {
		const char *niveau, *piece;
		nk_int64 largeur, profondeur; ///< le rectangle net, en dix-millièmes de mètre
	};
	// Murs 0,20 (demi 0,10) et cloisons 0,12 (demi 0,06) :
	//  sejour [5,11]x[5,13] : mur à gauche, en bas, en haut (terrasse ouverte) ; cloison à droite -> 5,84 x 7,80
	//  ch     [11,15]x[5,9] : cloison à gauche et en haut, murs à droite et en bas           -> 3,84 x 3,84
	//  sdb    [11,13]x[9,13]: cloisons à gauche, à droite, en bas ; mur en haut (terrasse)   -> 1,88 x 3,84
	//  wc     [13,15]x[9,11]: cloisons à gauche, en bas, en haut ; mur à droite             -> 1,84 x 1,88
	//  deg    [13,15]x[11,13]: cloison à gauche et en bas ; murs à droite et en haut        -> 1,84 x 1,84
	//  ter    [5,15]x[13,15]: ouverte ; seul le mur côté maison (0,10) la mord              -> 10,00 x 1,90
	//  bur et salon (sans_mur entre eux) : murs à gauche ou à droite, en bas, en haut      -> 4,90 x 7,80 chacun
	//  bal1 [5,10]x[13,14] : plein à gauche (0,10), muret à droite (0,10), mur en bas      -> 4,80 x 0,90
	//  bal2 [10,15]x[13,14]: muret à gauche (0,10), mur en bas, ouvert ailleurs              -> 4,90 x 0,90
	//  a_sej et b_sej (logements A et B) : entre eux un MUR (0,10 de chaque côté), pas une cloison -> 4,80 x 7,80
	//  gal [5,15]x[13,14] : « galerie » déclarée ouverte ; seul le mur côté logements la mord      -> 10,00 x 0,90
	const Attendu kAttendus[] = {
		{"rdc", "sejour", 58400, 78000}, {"rdc", "ch", 38400, 38400}, {"rdc", "sdb", 18800, 38400},
		{"rdc", "wc", 18400, 18800},	 {"rdc", "deg", 18400, 18400}, {"rdc", "ter", 100000, 19000},
		{"r1", "bur", 49000, 78000},	 {"r1", "salon", 49000, 78000}, {"r1", "bal1", 48000, 9000},
		{"r1", "bal2", 49000, 9000},
		{"r2", "a_sej", 48000, 78000},	 {"r2", "b_sej", 48000, 78000}, {"r2", "gal", 100000, 9000},
	};

	bool LireTexte(const char *texte, NkPlanDocument &doc, NkPlanErreur &err) {
		return NkPlanLire(texte, Longueur(texte), doc, err);
	}

	const NkPlanNiveau *Niveau(const NkPlanDocument &doc, const char *id) {
		for (nk_size b = 0; b < doc.batiments.Size(); ++b)
			for (nk_size n = 0; n < doc.batiments[b].niveaux.Size(); ++n)
				if (doc.batiments[b].niveaux[n].id == id)
					return &doc.batiments[b].niveaux[n];
		return nullptr;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 1. Le format : l'aller-retour est exact
	// ---------------------------------------------------------------------------------------------------------------
	void BancAllerRetour() {
		NkPlanDocument d1, d2, d3;
		NkPlanErreur e;
		if (!LireTexte(kMaison, d1, e)) {
			Verdict(false, "format_lecture", e.message);
			return;
		}
		// ce qu'on vient de lire est bien ce qui est écrit (quelques témoins, dont le sens d'une porte)
		const NkPlanNiveau *rdc = Niveau(d1, "rdc");
		const bool temoins = rdc && rdc->pieces.Size() == 6 && rdc->portes.Size() == 5 && rdc->portes[0].vers == "ch" &&
							 rdc->portes[1].cle && rdc->portes[1].nom == "entrée \"famille\"" &&
							 rdc->pieces[2].nom == "Salle\nd'eau" && rdc->pieces[3].wc && rdc->cotes.Size() == 2 &&
							 rdc->cotes[1].decalage == -12500 && d1.terrain.nord == 125000 && d1.regles.Size() == 5 &&
							 d1.regles[4].nombres.Size() == 2 && d1.regles[4].nombres[1] == 6400 && d1.aOuverts &&
							 d1.ouverts.Size() == 5 && rdc->pieces[5].matiere == "pierre";
		Verdict(temoins, "format_lecture", temoins ? NkString("6 pièces au rez, 5 portes, le sens « vers ch » lu") : NkString("un champ lu ne vaut pas ce qui est écrit"));
		const NkString t1 = NkPlanEcrire(d1);
		if (!LireTexte(t1.CStr(), d2, e)) {
			Verdict(false, "format_aller_retour", NkString("le texte écrit est refusé : ") + e.message);
			return;
		}
		NkString ou;
		const bool egaux = NkPlanEgaux(d1, d2, ou);
		Verdict(egaux, "format_aller_retour", egaux ? NkString("écrire puis relire rend le même document") : NkString("diffère : ") + ou);
		const NkString t2 = NkPlanEcrire(d2);
		Verdict(t1 == t2, "format_ecriture_stable", t1 == t2 ? NkString("le texte réécrit est identique, octet pour octet")
																: NkString("le texte réécrit change"));
		// le témoin négatif de l'égalité : un document modifié n'est PAS égal
		d3 = d2;
		NkPlanNiveau *r = const_cast<NkPlanNiveau *>(Niveau(d3, "rdc"));
		if (r)
			r->portes[0].vers = "sejour";
		const bool distingue = !NkPlanEgaux(d1, d3, ou);
		Verdict(distingue, "format_egalite_distingue", distingue ? NkString("un sens de porte changé est vu (") + ou + ")"
																 : NkString("l'égalité ne voit pas un sens changé"));
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 2. Les fichiers abîmés sont refusés, avec une phrase claire et la bonne ligne
	// ---------------------------------------------------------------------------------------------------------------
	struct Abime {
		const char *nom, *texte;
		nk_int32 ligne;
		const char *phrase;
	};
	const char *kDebut = "nkplan 1\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\n";
	void BancRefus() {
		const Abime cas[] = {
			{"vide", "", 0, "le fichier est vide"},
			{"sans_entete", "plan 1\n", 1, "l'en-tête « nkplan 1 » manque"},
			// (lot 4) la version 2 existe désormais : le cas d'avant, « nkplan 2 », est devenu « nkplan 3 »
			// (23/12, formes) la version 3 existe désormais : la version inconnue devient la 4. Avant :
			// {"version_inconnue", "nkplan 3\n", 1, "version « 3 » inconnue"},
			{"version_inconnue", "nkplan 5\n", 1, "version « 5 » inconnue"}, // (26/12) la 4 est lue ; avant : « nkplan 4 »
			{"mot_inconnu", "nkplan 1\n\nmaison x\n", 3, "mot inconnu « maison »"},
			{"piece_hors_niveau", "nkplan 1\npiece a chambre \"A\" rect 0 0 1 1\n", 2, "« piece » hors d'un niveau"},
			{"murs_incomplets", "nkplan 1\nmurs ext 0.2\n", 2, "il manque « int »"},
			{"guillemet_ouvert", "nkplan 1\ntitre \"abc\n", 2, "guillemet non fermé"},
			{"rect_retourne", "@piece a chambre \"A\" rect 0 0 0 1\n", 4, "vide ou retourné"},
			{"virgule_decimale", "@piece a chambre \"A\" rect 0 0 1,5 1\n", 4, "« 1,5 » n'est pas un nombre"},
			{"cinq_decimales", "@piece a chambre \"A\" rect 0 0 1.23456 1\n", 4, "quatre décimales au plus"},
			{"attribut_inconnu", "@piece a chambre \"A\" rect 0 0 1 1 balcon\n", 4, "mot inconnu « balcon » dans la pièce"},
			{"piece_double", "@piece a chambre \"A\" rect 0 0 1 1\npiece a eau \"B\" rect 1 0 2 1\n", 5, "« a » existe déjà"},
			{"piece_dehors", "@piece dehors chambre \"A\" rect 0 0 1 1\n", 4, "« dehors » est réservé"},
			{"porte_piece_inconnue", "@piece a chambre \"A\" rect 0 0 1 1\nporte battant entre a zz mur v pos 1 centre 0.5 largeur 0.9\n", 5, "pièce inconnue « zz »"},
			{"porte_sens_faux", "@piece a chambre \"A\" rect 0 0 1 1\npiece b chambre \"B\" rect 1 0 2 1\npiece c chambre \"C\" rect 2 0 3 1\nporte battant entre a b mur v pos 1 centre 0.5 largeur 0.9 vers c\n", 7, "s'ouvre vers « c », qui n'est ni « a » ni « b »"},
			{"sans_mur_inconnu", "@piece a chambre \"A\" rect 0 0 1 1\nsans_mur a b\n", 5, "« sans_mur » cite une pièce inconnue"},
			// (23/12, version 3) les formes : refusées avant la version 3, une salle non convexe, une ouverture hors de son arc
			{"forme_en_version_2", "nkplan 2\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme c colonne 1 1 0.2\n", 4, "demande la version 3"},
			{"salle_non_convexe", "nkplan 3\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle sejour \"K\" poly 0 0 4 0 1 1 0 4\n", 4,
			 "doit être CONVEXE"},
			{"ouverture_hors_arc",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme a mur arc 0 0 4 0 90\n"
			 "ouverture fenetre sur a angle 100 largeur 1 allege 1 hauteur 1\n",
			 6, "sort du mur en arc"},
			// (FORMES-2) un côté de salle polygonale : l'ouverture déborde dans l'onglet de l'angle (côté de 4 m, demi-mur
			// 0,1 m : la zone percable va de 0,1 à 3,9 m) ; un côté qui n'existe pas ; deux ouvertures qui se chevauchent
			{"ouverture_hors_cote",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle sejour \"K\" poly 0 0 4 0 4 4 0 4\n"
			 "ouverture fenetre sur k cote 1 centre 0.55 largeur 1 allege 1 hauteur 1\n",
			 6, "sort du côté"},
			{"ouverture_cote_inconnu",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle sejour \"K\" poly 0 0 4 0 4 4 0 4\n"
			 "ouverture fenetre sur k cote 5 centre 2 largeur 1 allege 1 hauteur 1\n",
			 6, "n'a pas de côté"},
			{"ouverture_cote_chevauche",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle sejour \"K\" poly 0 0 4 0 4 4 0 4\n"
			 "ouverture fenetre sur k cote 2 centre 1 largeur 1 allege 1 hauteur 1\nouverture porte battant sur k cote 2 centre 1.9 largeur 0.9\n",
			 7, "chevauche une autre ouverture du même côté"},
			// (FORMES-3) le côté de la rue et la hauteur des acrotères : version 3, valeurs connues, segment dans sa limite
			{"cote_rue_en_version_2", "nkplan 2\nterrain largeur 20 profondeur 20 rue 5 nord 0 cote_rue est\n", 2, "demande la version 3"},
			{"cote_rue_inconnu", "nkplan 3\nterrain largeur 20 profondeur 20 rue 5 nord 0 cote_rue haut\n", 2, "le côté de la rue est"},
			{"rue_hors_limite", "nkplan 3\nterrain largeur 20 profondeur 30 rue 5 nord 0 cote_rue sud de 4 a 25\n", 2, "le segment de la rue"},
			{"acrotere_en_version_2", "nkplan 2\nacrotere 1\n", 2, "demande la version 3"},
			{"acrotere_negatif", "nkplan 3\nacrotere -1\n", 2, "ne peut pas être négative"},
			{"acrotere_double", "nkplan 3\nacrotere 1\nacrotere 0.5\n", 3, "est écrit deux fois"},
		};
		for (const Abime &c : cas) {
			NkString texte;
			if (c.texte[0] == '@') {
				texte = NkString(kDebut);
				texte.Append(c.texte + 1);
			} else
				texte = NkString(c.texte);
			NkPlanDocument d;
			NkPlanErreur e;
			const bool lu = NkPlanLire(texte.CStr(), texte.Length(), d, e);
			NkString nom("refus_");
			nom.Append(c.nom);
			if (lu) {
				Verdict(false, nom.CStr(), "ACCEPTÉ alors qu'il est abîmé");
				continue;
			}
			const bool ok = e.ligne == c.ligne && Contient(e.message, c.phrase);
			Verdict(ok, nom.CStr(), ok ? NkString("« ") + e.message + " »"
									   : NkString("phrase ou ligne inattendue : « ") + e.message + " » (attendu ligne " +
											 Entier(c.ligne) + ", « " + c.phrase + " »)");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 3. Les surfaces nettes, contre le calcul à la main
	// ---------------------------------------------------------------------------------------------------------------
	void BancSurfaces() {
		NkPlanDocument d;
		NkPlanErreur e;
		if (!LireTexte(kMaison, d, e)) {
			Verdict(false, "surfaces", e.message);
			return;
		}
		int justes = 0, total = 0;
		NkString faux;
		for (const Attendu &a : kAttendus) {
			++total;
			const NkPlanNiveau *n = Niveau(d, a.niveau);
			if (!n)
				continue;
			NkVector<nk_int64> S;
			NkPlanSurfaces(d, *n, S);
			const nk_int32 i = NkPlanPieceIndex(*n, NkString(a.piece));
			if (i < 0)
				continue;
			const nk_int64 attendu = 4 * a.largeur * a.profondeur; // en quarts, EXACT (tolérance : zéro)
			if (S[static_cast<nk_size>(i)] == attendu)
				++justes;
			else
				faux += NkString(" ") + a.niveau + "/" + a.piece + " " + NkPlanQuartsTexte(S[static_cast<nk_size>(i)]) +
						" au lieu de " + NkPlanQuartsTexte(attendu);
		}
		Verdict(justes == total, "surfaces_a_la_main",
				justes == total ? Entier(total) + " pièces, surfaces nettes égales au calcul à la main (au quart d'unité près)"
								: Entier(total - justes) + " fausses :" + faux);
		// les murs déduits du rez : 4 murs extérieurs côté rue, etc. Témoin simple : le genre du mur entre ch et sejour
		const NkPlanNiveau *rdc = Niveau(d, "rdc");
		NkVector<NkPlanMurDeduit> M;
		NkPlanMurs(d, *rdc, M);
		int cloisons = 0, murs = 0;
		for (nk_size i = 0; i < M.Size(); ++i)
			(M[i].genre == NkPlanGenreMur::NK_INT ? cloisons : murs) += 1;
		Verdict(cloisons > 0 && murs > 0, "murs_deduits", Entier(static_cast<nk_int64>(M.Size())) + " murs au rez (" + Entier(murs) +
															   " extérieurs, " + Entier(cloisons) + " cloisons)");
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 4. Le contrôle « pieces » : vert sur la maison, ROUGE sur chaque violation volontaire
	// ---------------------------------------------------------------------------------------------------------------
	void ChangerRegle(NkPlanDocument &d, const char *cle, nk_int64 v) {
		for (nk_size i = 0; i < d.regles.Size(); ++i)
			if (d.regles[i].cle == cle)
				d.regles[i].nombres[0] = v;
	}
	NkPlanPiece *Piece(NkPlanDocument &d, const char *niv, const char *id) {
		NkPlanNiveau *n = const_cast<NkPlanNiveau *>(Niveau(d, niv));
		if (!n)
			return nullptr;
		const nk_int32 i = NkPlanPieceIndex(*n, NkString(id));
		return i < 0 ? nullptr : &n->pieces[static_cast<nk_size>(i)];
	}
	bool Ecarts(const NkPlanDocument &d, const char *fragment, NkString &vu) {
		NkVector<NkPlanEcart> E;
		NkString resume;
		NkPlanVerifierPieces(d, E, resume);
		vu = NkString();
		bool trouve = false;
		for (nk_size i = 0; i < E.Size(); ++i) {
			vu += (vu.Empty() ? NkString() : NkString(" | ")) + E[i].phrase;
			if (fragment && Contient(E[i].phrase, fragment))
				trouve = true;
		}
		return fragment ? trouve : E.Empty();
	}
	void BancRegles() {
		NkPlanDocument base;
		NkPlanErreur e;
		if (!LireTexte(kMaison, base, e)) {
			Verdict(false, "regles", e.message);
			return;
		}
		NkString vu;
		const bool vert = Ecarts(base, nullptr, vu);
		Verdict(vert, "regles_maison_verte", vert ? NkString("aucun écart sur la maison d'exemple") : NkString("écarts : ") + vu);
		struct Violation {
			const char *nom, *attendu;
		};
		const Violation V[] = {
			{"chambre_trop_petite", "ch : 14,75 m² < 15,00 m² (chambre_min)"},
			{"douche_trop_petite", "sdb : 7,22 m² < 8,00 m² (douche_min)"},
			{"wc_trop_petit", "wc : 3,46 m² < 4,00 m² (wc_min)"},
			{"couloir_etroit", "deg : 1,84 m nets < 2,00 m (couloir)"},
			{"recouvrement", "sejour et sdb se recouvrent"},
			{"trou", "un trou de 1,00 m² entre les pièces"},
		};
		for (int k = 0; k < 6; ++k) {
			NkPlanDocument d = base;
			switch (k) {
				case 0: ChangerRegle(d, "chambre_min", 150000); break;
				case 1: ChangerRegle(d, "douche_min", 80000); break;
				case 2: ChangerRegle(d, "wc_min", 40000); break;
				case 3: ChangerRegle(d, "couloir", 20000); break;
				case 4: Piece(d, "rdc", "sdb")->rects[0].x0 = 105000; break;
				default: Piece(d, "rdc", "deg")->rects[0].y1 = 125000; break;
			}
			const bool rouge = Ecarts(d, V[k].attendu, vu);
			NkString nom("regle_voit_");
			nom.Append(V[k].nom);
			Verdict(rouge, nom.CStr(), rouge ? NkString("rouge comme attendu : « ") + V[k].attendu + " »"
											 : NkString("la violation n'est pas vue (écarts : ") + vu + ")");
		}
		// (24/12, nkplan-2) LE TROU SE MESURE PAR BLOC : un abri posé à 5 m de la maison, au même niveau, n'est pas un
		// trou entre les pièces (avant : la boîte unique du niveau comptait l'espace entre les deux). L'encoche de
		// « regle_voit_trou » ci-dessus, elle, reste dans le bloc de la maison et reste vue. Contre-épreuve :
		// NK_PLAN_MUTATION=trou_boite_unique (la boîte unique) doit rougir ce contrôle.
		{
			NkPlanDocument d = base;
			NkPlanNiveau *n = const_cast<NkPlanNiveau *>(Niveau(d, "rdc"));
			if (n) {
				NkPlanPiece abri;
				abri.id = "abri";
				abri.type = "magasin";
				abri.nom = "Abri";
				abri.rects.PushBack(NkPlanRect{200000, 50000, 230000, 80000});
				n->pieces.PushBack(abri);
			}
			const bool sansTrou = n != nullptr && Ecarts(d, nullptr, vu);
			Verdict(sansTrou, "regle_trou_par_bloc",
					sansTrou ? NkString("un abri séparé au même niveau : aucun écart") : NkString("faux trou entre deux bâtisses (écarts : ") + vu + ")");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 5. Le dessin 2D : la feuille RELUE dit-elle les surfaces calculées ? (et tous les murs, portes, fenêtres)
	// ---------------------------------------------------------------------------------------------------------------
	nk_size Chercher(const NkString &s, const char *f, nk_size depuis) {
		const nk_size n = Longueur(f);
		const char *p = s.CStr();
		for (nk_size i = depuis; i + n <= s.Length(); ++i) {
			nk_size k = 0;
			while (k < n && p[i + k] == f[k])
				++k;
			if (k == n)
				return i;
		}
		return s.Length();
	}
	/// La valeur entre guillemets (ou jusqu'à « fin ») qui suit « cle » à partir de « i ».
	NkString Apres(const NkString &s, nk_size i, const char *cle, const char *fin, nk_size &suite) {
		const nk_size a = Chercher(s, cle, i);
		if (a >= s.Length()) {
			suite = s.Length();
			return NkString();
		}
		const nk_size d = a + Longueur(cle);
		const nk_size z = Chercher(s, fin, d);
		suite = z;
		return NkString(s.CStr() + d, z - d);
	}
	nk_size Compter(const NkString &s, const char *f) {
		nk_size n = 0;
		for (nk_size i = Chercher(s, f, 0); i < s.Length(); i = Chercher(s, f, i + 1))
			++n;
		return n;
	}
	double SurfaceSalleBanc(const NkPlanDocument &doc, const NkPlanForme &f); // plus bas, avec les outils réels
	NkString AttributDe(const NkString &s, nk_size i, const char *nom);
	NkString Dec(double v, int n);
	bool PointsDe(const NkString &pts, NkVector<double> &xy);
	/// Relit chaque feuille du plan ; faux (et le détail) si une surface écrite diffère de la surface calculée.
	/// (FORMES-4) les formes aussi : chaque forme a son groupe, chaque ouverture d'un mur courbe ou d'un côté de salle
	/// son trait (portes et fenêtres comptées à part de celles des pièces), chaque salle nommée sa surface nette, égale à
	/// celle que le banc recalcule. Premier essai (gardé) : les portes comptées par « data-porte=" » (les ouvertures
	/// courbes, qui portent aussi data-porte, s'y ajoutaient) et les surfaces des seules pièces : un plan à formes rougissait.
	bool VerifierDessin(const NkPlanDocument &d, NkString &detail, nk_size &surfacesLues) {
		surfacesLues = 0;
		bool ok = true;
		detail = NkString();
		nk_int32 total = 0;
		for (nk_size b = 0; b < d.batiments.Size(); ++b)
			total += static_cast<nk_int32>(d.batiments[b].niveaux.Size());
		nk_int32 numero = 0;
		for (nk_size b = 0; b < d.batiments.Size(); ++b)
			for (nk_size in = 0; in < d.batiments[b].niveaux.Size(); ++in) {
				const NkPlanNiveau &n = d.batiments[b].niveaux[in];
				const NkString svg = NkPlanSvgNiveau(d, b, in, ++numero, total);
				NkVector<nk_int64> S;
				NkPlanSurfaces(d, n, S);
				NkVector<NkPlanMurDeduit> M;
				NkPlanMurs(d, n, M);
				nk_size attendues = 0;
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					if (!n.pieces[i].muet && !n.pieces[i].nom.Empty() && !(n.pieces[i].type == "escalier"))
						++attendues;
				// (FORMES-4) les salles nommées ont leur surface ; les ouvertures courbes, leur trait
				nk_size courbesPortes = 0;
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanForme &fo = n.formes[i];
					if ((fo.genre == NkPlanGenreForme::NK_SALLE_CERCLE || fo.genre == NkPlanGenreForme::NK_SALLE_POLY) && !fo.muet && !fo.nom.Empty())
						++attendues;
				}
				for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i)
					courbesPortes += n.ouverturesCourbes[i].porte ? 1 : 0;
				// (premier essai : portes = Compter(svg, "data-porte=\""), comparé à n.portes.Size())
				const nk_size murs = Compter(svg, "data-mur=\""), portes = Compter(svg, "<g data-porte=\""),
							  fenetres = Compter(svg, "data-fenetre=\""), ecrites = Compter(svg, "data-surface=\"");
				const nk_size formes = Compter(svg, "<g data-forme=\""), courbes = Compter(svg, "data-ouverture-courbe=\""),
							  courbesP = Compter(svg, "data-porte=\"1\"");
				if (murs != M.Size() || portes != n.portes.Size() || fenetres != n.fenetres.Size() || ecrites != attendues) {
					ok = false;
					detail += NkString(" ") + n.id + " : " + Entier(static_cast<nk_int64>(murs)) + "/" + Entier(static_cast<nk_int64>(M.Size())) +
							  " murs, " + Entier(static_cast<nk_int64>(portes)) + "/" + Entier(static_cast<nk_int64>(n.portes.Size())) +
							  " portes, " + Entier(static_cast<nk_int64>(fenetres)) + "/" + Entier(static_cast<nk_int64>(n.fenetres.Size())) +
							  " fenêtres, " + Entier(static_cast<nk_int64>(ecrites)) + "/" + Entier(static_cast<nk_int64>(attendues)) + " surfaces ;";
				}
				if (formes != n.formes.Size() || courbes != n.ouverturesCourbes.Size() || courbesP != courbesPortes) {
					ok = false;
					detail += NkString(" ") + n.id + " : " + Entier(static_cast<nk_int64>(formes)) + "/" + Entier(static_cast<nk_int64>(n.formes.Size())) +
							  " formes, " + Entier(static_cast<nk_int64>(courbes)) + "/" + Entier(static_cast<nk_int64>(n.ouverturesCourbes.Size())) +
							  " ouvertures courbes dont " + Entier(static_cast<nk_int64>(courbesP)) + "/" + Entier(static_cast<nk_int64>(courbesPortes)) + " portes ;";
				}
				// la surface nette de chaque salle écrite = celle du banc (0,002 m² : les sommets arrondis à la demi-unité)
				for (nk_size j = Chercher(svg, "<g data-salle=\"", 0); j < svg.Length(); j = Chercher(svg, "<g data-salle=\"", j + 1)) {
					const NkString id = AttributDe(svg, j + 1, "data-salle");
					const NkPlanForme *fo = nullptr;
					for (nk_size i = 0; i < n.formes.Size() && !fo; ++i)
						if (n.formes[i].id == id)
							fo = &n.formes[i];
					nk_int64 lu = -1;
					const bool lisible = NkPlanNombreLire(AttributDe(svg, j + 1, "data-surface").CStr(), lu);
					const double attendu = fo ? SurfaceSalleBanc(d, *fo) : -1.0, ecrit = static_cast<double>(lu) / 10000.0;
					++surfacesLues;
					if (!fo || !lisible || attendu < 0.0 || (ecrit > attendu ? ecrit - attendu : attendu - ecrit) > 0.002) {
						ok = false;
						detail += NkString(" ") + n.id + "/" + id + " : salle écrite " + Dec(ecrit, 4) + " m² au lieu de " + Dec(attendu, 4) + " ;";
					}
				}
				nk_size i = Chercher(svg, "<g data-piece=\"", 0);
				while (i < svg.Length()) {
					nk_size suite = 0;
					const NkString id = Apres(svg, i, "data-piece=\"", "\"", suite);
					const nk_size finGroupe = Chercher(svg, "</g>", i);
					const nk_size s = Chercher(svg, "data-surface=\"", i);
					if (s < finGroupe) {
						++surfacesLues;
						const NkString val = Apres(svg, i, "data-surface=\"", "\"", suite);
						const NkString vu = Apres(svg, i, "data-texte-surface=\"1\">", "</text>", suite);
						const nk_int32 k = NkPlanPieceIndex(n, id);
						nk_int64 lu = -1;
						const bool lisible = NkPlanNombreLire(val.CStr(), lu); // en dix-millièmes de m²
						const nk_int64 q = k >= 0 ? S[static_cast<nk_size>(k)] : -1;
						const nk_int64 attendu = (q + 20000) / 40000;
						const NkString texteAttendu = NkPlanQuartsFr(q) + " m²";
						if (k < 0 || !lisible || lu != attendu || !(vu == texteAttendu)) {
							ok = false;
							detail += NkString(" ") + n.id + "/" + id + " écrit " + val + " (« " + vu + " ») au lieu de " +
									  NkPlanQuartsTexte(q) + " ;";
						}
					}
					i = Chercher(svg, "<g data-piece=\"", i + 1);
				}
				// les chaînes de cotes : aucun segment sous 5,5 mm SUR LA FEUILLE (son texte chevaucherait le voisin) ;
				// 545 et non 550 : les deux bouts sont arrondis chacun au centième de mm
				nk_size c = Chercher(svg, "data-cote-feuille=\"", 0);
				while (c < svg.Length()) {
					nk_size suite = 0;
					const NkString val = Apres(svg, c, "data-cote-feuille=\"", "\"", suite);
					nk_int64 l = -1;
					const bool lisible = NkPlanNombreLire(val.CStr(), l); // en dix-millièmes de centième de mm
					if (!lisible || l < 545 * 10000) {
						ok = false;
						detail += NkString(" ") + n.id + " : une cote de " + val + " centièmes de mm sur la feuille (moins de 5,5 mm) ;";
					}
					c = Chercher(svg, "data-cote-feuille=\"", c + 1);
				}
				// les escaliers et les meubles : aucune boîte sur un mur, ni dans la zone d'une porte (sa largeur de
				// part et d'autre du mur) ; les boîtes sont relues dans le SVG
				static const char *const kSymboles[2] = {"data-meuble=\"", "data-escalier=\""};
				for (int gk = 0; gk < 2; ++gk) {
					nk_size c2 = Chercher(svg, kSymboles[gk], 0);
					while (c2 < svg.Length()) {
						nk_size suite = 0;
						const NkString quoi = Apres(svg, c2, kSymboles[gk], "\"", suite);
						const NkString bt = Apres(svg, c2, "data-boite=\"", "\"", suite);
						nk_int64 v4[4] = {0, 0, 0, 0};
						const char *p = bt.CStr();
						int lus = 0;
						for (; lus < 4 && *p; ++lus) {
							while (*p == ' ')
								++p;
							const bool neg = *p == '-';
							if (neg)
								++p;
							if (!(*p >= '0' && *p <= '9'))
								break;
							while (*p >= '0' && *p <= '9')
								v4[lus] = v4[lus] * 10 + (*p++ - '0');
							if (neg)
								v4[lus] = -v4[lus];
						}
						if (lus != 4) {
							ok = false;
							detail += NkString(" ") + n.id + " : boîte illisible pour " + quoi + " ;";
						}
						for (nk_size w = 0; w < M.Size(); ++w)
							if (2 * v4[0] < M[w].r2.x1 && M[w].r2.x0 < 2 * v4[2] && 2 * v4[1] < M[w].r2.y1 && M[w].r2.y0 < 2 * v4[3]) {
								ok = false;
								detail += NkString(" ") + n.id + " : " + quoi + " sur un mur ;";
								break;
							}
						for (nk_size k = 0; k < n.portes.Size(); ++k) {
							const NkPlanPorte &po = n.portes[k];
							const nk_int64 a = po.centre - po.largeur / 2, z = po.centre + po.largeur / 2;
							const NkPlanRect Z = po.sens == NkPlanSens::NK_V ? NkPlanRect{po.pos - po.largeur, a, po.pos + po.largeur, z}
																			: NkPlanRect{a, po.pos - po.largeur, z, po.pos + po.largeur};
							if (v4[0] < Z.x1 && Z.x0 < v4[2] && v4[1] < Z.y1 && Z.y0 < v4[3]) {
								ok = false;
								detail += NkString(" ") + n.id + " : " + quoi + " dans la zone d'une porte ;";
								break;
							}
						}
						c2 = Chercher(svg, kSymboles[gk], c2 + 1);
					}
				}
			}
		return ok;
	}
	bool EcrireTexte(const char *chemin, const NkString &t); // plus bas, avec la maquette
	void BancDessin() {
		NkPlanDocument d;
		NkPlanErreur e;
		if (!LireTexte(kMaison, d, e)) {
			Verdict(false, "dessin", e.message);
			return;
		}
		NkString detail;
		nk_size lues = 0;
		const bool ok = VerifierDessin(d, detail, lues);
		Verdict(ok && lues > 0, "dessin_surfaces_ecrites",
				ok ? Entier(static_cast<nk_int64>(lues)) + " surfaces écrites sur les feuilles, égales aux surfaces calculées ; murs, portes et fenêtres tous dessinés"
				   : NkString("écarts :") + detail);
		// un grand plateau inventé (30 × 20 m : dessiné à 1:125 au moins) : une gaine de 0,40 m entre deux logements.
		// À cette échelle, la gaine ferait 3,2 mm sur la feuille : sa cote ne doit pas entrer dans la chaîne ; le
		// tableau dit le logement de chaque pièce (deux logements), jamais « commun »
		const char *kGrand =
			"nkplan 1\n"
			"titre \"Plateau d'exemple (inventé)\"\n"
			"etat \"ESQUISSE\"\n"
			"date \"23/12/2026\"\n"
			"terrain largeur 40 profondeur 30 rue 10 nord 0\n"
			"murs ext 0.2 int 0.12\n"
			"batiment b \"Le plateau\"\n"
			"  niveau n0 \"Plateau\" court \"Plateau\" z 0 h 3\n"
			"    piece ouest bureau \"Ouest\" rect 0 0 14.6 20 logement A\n"
			"    piece gaine technique \"Gaine\" rect 14.6 0 15 20 logement commun\n"
			"    piece est bureau \"Est\" rect 15 0 30 20 logement B\n";
		NkPlanDocument g;
		if (!LireTexte(kGrand, g, e)) {
			Verdict(false, "dessin_grand_plateau", e.message);
			return;
		}
		NkString dg;
		nk_size lg = 0;
		const bool cotesOk = VerifierDessin(g, dg, lg);
		const NkString svg = NkPlanSvgNiveau(g, 0, 0, 1, 1);
		const nk_size echelle = Chercher(svg, "data-echelle=\"125\"", 0) < svg.Length() ? 125 : (Chercher(svg, "data-echelle=\"150\"", 0) < svg.Length() ? 150 : 0);
		Verdict(cotesOk && lg == 3 && echelle > 0, "dessin_cotes_lisibles",
				cotesOk ? NkString("plateau à 1:") + Entier(static_cast<nk_int64>(echelle)) + " : chaque cote de la chaîne fait 5,5 mm au moins sur la feuille"
						: NkString("écarts :") + dg);
		const bool parLogement = Chercher(svg, "Ouest · A</text>", 0) < svg.Length() && Chercher(svg, "Est · B</text>", 0) < svg.Length() &&
								 Chercher(svg, "Gaine · ", 0) >= svg.Length();
		Verdict(parLogement, "dessin_tableau_par_logement",
				parLogement ? NkString("le tableau écrit « Ouest · A », « Est · B », et « Gaine » sans « commun »")
							: NkString("le tableau ne dit pas le logement de chaque pièce"));
		// un appartement inventé, meublé : chaque usage reçoit ses symboles, l'escalier ses marches ; rien sur un mur
		// ni dans la zone d'une porte. Attendus, écrits avant la mesure : lit, douche, lavabo, wc, plan de travail,
		// canapé (6 meubles) et 1 escalier.
		const char *kMeubles =
			"nkplan 1\n"
			"titre \"Appartement meublé (inventé)\"\n"
			"etat \"ESQUISSE\"\n"
			"date \"23/12/2026\"\n"
			"terrain largeur 30 profondeur 30 rue 10 nord 0\n"
			"murs ext 0.2 int 0.12\n"
			"batiment b \"L'appartement\"\n"
			"  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n"
			"    piece sej sejour \"Séjour\" rect 0 0 6 5\n"
			"    piece cui cuisine \"Cuisine\" rect 6 0 9 5\n"
			"    piece ch chambre \"Chambre\" rect 0 5 4 9\n"
			"    piece sdb eau \"Salle d'eau\" rect 4 5 6 7.5\n"
			"    piece wc eau \"WC\" rect 4 7.5 6 9 wc\n"
			"    piece esc escalier \"Escalier\" rect 6 5 9 9\n"
			"    porte battant entre sej dehors mur h pos 0 centre 3 largeur 0.9 vers sej charniere min\n"
			"    porte battant entre sej ch mur h pos 5 centre 2 largeur 0.8 vers ch charniere min\n"
			"    porte battant entre sej sdb mur h pos 5 centre 5 largeur 0.7 vers sdb charniere min\n"
			"    porte battant entre ch wc mur v pos 4 centre 8.2 largeur 0.7 vers wc charniere max\n"
			"    porte baie entre sej cui mur v pos 6 centre 2.5 largeur 1.4\n"
			"    porte battant entre cui esc mur h pos 5 centre 7.5 largeur 0.9 vers esc charniere min\n";
		NkPlanDocument am;
		if (!LireTexte(kMeubles, am, e)) {
			Verdict(false, "dessin_meubles_et_escaliers", e.message);
			return;
		}
		NkString dm;
		nk_size lm = 0;
		const bool sansChevauchement = VerifierDessin(am, dm, lm);
		const NkString svgM = NkPlanSvgNiveau(am, 0, 0, 1, 1);
		const nk_size meubles = Compter(svgM, "data-meuble=\""), escaliers = Compter(svgM, "data-escalier=\"");
		const bool tous = Compter(svgM, "data-meuble=\"lit\"") == 1 && Compter(svgM, "data-meuble=\"douche\"") == 1 &&
						  Compter(svgM, "data-meuble=\"lavabo\"") == 1 && Compter(svgM, "data-meuble=\"wc\"") == 1 &&
						  Compter(svgM, "data-meuble=\"plan_de_travail\"") == 1 && Compter(svgM, "data-meuble=\"canape\"") == 1;
		Verdict(sansChevauchement && tous && meubles == 6 && escaliers == 1, "dessin_meubles_et_escaliers",
				sansChevauchement && tous ? NkString("6 meubles et 1 escalier posés ; aucun sur un mur ni dans la zone d'une porte")
										  : NkString("meubles ") + Entier(static_cast<nk_int64>(meubles)) + ", escaliers " +
												Entier(static_cast<nk_int64>(escaliers)) + " ; écarts :" + dm);
		const char *sortieM = env::GetEnvVar("NK_PLAN_MEUBLES_EXEMPLE");
		if (sortieM && sortieM[0])
			Verdict(EcrireTexte(sortieM, NkPlanHtmlDossier(am)), "dessin_meubles_exemple_ecrit", NkString(sortieM));
		// la feuille d'exemple, pour la regarder (une maison inventée : rien de privé)
		const char *sortie = env::GetEnvVar("NK_PLAN_DESSIN_EXEMPLE");
		if (sortie && sortie[0]) {
			const NkString h = NkPlanHtmlDossier(d);
			NkVector<nk_uint8> o;
			o.Resize(h.Length());
			for (nk_size i = 0; i < h.Length(); ++i)
				o[i] = static_cast<nk_uint8>(h.CStr()[i]);
			Verdict(NkFile::WriteAllBytes(sortie, o), "dessin_exemple_ecrit", NkString(sortie));
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// La maquette 3D : l'OBJ écrit est RELU ici (pas la structure en mémoire), puis mesuré
	// ---------------------------------------------------------------------------------------------------------------
	struct ObjLu {
		NkVector<NkString> noms;	   ///< les objets « o »
		NkVector<nk_int64> v;		   ///< x, y, z de chaque sommet, en demi-unités (0,05 mm)
		NkVector<nk_int64> f;		   ///< a, b, c de chaque triangle (indices à partir de 0)
		NkVector<nk_int32> objetFace; ///< l'objet de chaque triangle
		NkVector<nk_int64> vn;		   ///< les normales (demi-unités : seul leur sens compte)
		NkVector<nk_int64> fn;		   ///< la normale de chaque coin (-1 : aucune)
	};
	/// Les triangles dont la normale « main droite » ne suit pas leurs `vn` (ou sans `vn`) : le lecteur de NKCraft
	/// lit l'ordre sur `vn` (NkRenduRealiste::LireObj) ; un triangle sans `vn` ou à contresens y serait vu de dos.
	nk_size MalTournes(const ObjLu &o) {
		nk_size n = 0;
		for (nk_size t = 0; t * 3 < o.f.Size(); ++t) {
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3], *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0], by = p2[1] - p0[1], bz = p2[2] - p0[2];
			const nk_int64 rh[3] = {ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
			nk_int64 d = 0;
			bool sans = false;
			for (int k = 0; k < 3; ++k) {
				const nk_int64 j = o.fn[3 * t + static_cast<nk_size>(k)];
				if (j < 0 || static_cast<nk_size>(j) * 3 >= o.vn.Size()) {
					sans = true;
					break;
				}
				// vn en demi-unités : 1 = 20000. (23/12, soir, version 3) le produit avec la composante entière : une
				// normale oblique (0,7071 = 14142) ne se réduit plus à 0. Avant : « rh[a] * (vn / 20000) », juste pour
				// les normales des boîtes (0 ou ±1 seulement).
				for (int a = 0; a < 3; ++a)
					d += rh[a] * o.vn[static_cast<nk_size>(j) * 3 + static_cast<nk_size>(a)];
			}
			if (sans || d <= 0)
				++n;
		}
		return n;
	}
	/// Un nombre décimal (5 décimales au plus) en demi-unités ; faux s'il ne tombe pas sur une demi-unité.
	bool LireDemi(const char *&c, nk_int64 &sortie) {
		while (*c == ' ')
			++c;
		bool neg = false;
		if (*c == '-') {
			neg = true;
			++c;
		}
		nk_int64 ent = 0, frac = 0;
		int dec = 0;
		bool chiffre = false;
		while (*c >= '0' && *c <= '9') {
			ent = ent * 10 + (*c++ - '0');
			chiffre = true;
		}
		if (*c == '.') {
			++c;
			while (*c >= '0' && *c <= '9') {
				if (dec >= 5)
					return false;
				frac = frac * 10 + (*c++ - '0');
				++dec;
				chiffre = true;
			}
		}
		while (dec < 5) {
			frac *= 10;
			++dec;
		}
		const nk_int64 u = ent * 100000 + frac; // en 1e-5 m
		if (!chiffre || u % 5 != 0)
			return false;
		sortie = neg ? -(u / 5) : u / 5;
		return true;
	}
	bool LireObjTexte(const NkString &t, ObjLu &o, NkString &err) {
		const char *c = t.CStr();
		nk_int64 ligne = 0;
		while (*c) {
			++ligne;
			const char *fin = c;
			while (*fin && *fin != '\n')
				++fin;
			if (c[0] == 'o' && c[1] == ' ')
				o.noms.PushBack(NkString(c + 2, static_cast<nk_size>(fin - c - 2)));
			else if (c[0] == 'v' && c[1] == ' ') {
				const char *p = c + 2;
				for (int k = 0; k < 3; ++k) {
					nk_int64 x = 0;
					if (!LireDemi(p, x)) {
						err = NkString("ligne ") + Entier(ligne) + " : coordonnée illisible";
						return false;
					}
					o.v.PushBack(x);
				}
			} else if (c[0] == 'v' && c[1] == 'n' && c[2] == ' ') {
				const char *p = c + 3;
				for (int k = 0; k < 3; ++k) {
					nk_int64 x = 0;
					if (!LireDemi(p, x)) {
						err = NkString("ligne ") + Entier(ligne) + " : normale illisible";
						return false;
					}
					o.vn.PushBack(x);
				}
			} else if (c[0] == 'f' && c[1] == ' ') {
				const char *p = c + 2;
				for (int k = 0; k < 3; ++k) {
					while (*p == ' ')
						++p;
					nk_int64 i = 0, nrm = 0;
					bool chiffre = false;
					while (*p >= '0' && *p <= '9') {
						i = i * 10 + (*p++ - '0');
						chiffre = true;
					}
					if (p[0] == '/' && p[1] == '/') { // « a//n » : la normale du coin
						p += 2;
						while (*p >= '0' && *p <= '9')
							nrm = nrm * 10 + (*p++ - '0');
					}
					if (!chiffre || i < 1) {
						err = NkString("ligne ") + Entier(ligne) + " : face illisible";
						return false;
					}
					o.f.PushBack(i - 1);
					o.fn.PushBack(nrm - 1);
				}
				o.objetFace.PushBack(static_cast<nk_int32>(o.noms.Size()) - 1);
			}
			c = *fin ? fin + 1 : fin;
		}
		for (nk_size i = 0; i < o.f.Size(); ++i)
			if (o.f[i] < 0 || static_cast<nk_size>(o.f[i]) * 3 >= o.v.Size()) {
				err = "une face désigne un sommet absent";
				return false;
			}
		return true;
	}
	/// Six fois le volume (demi-unités cubes) des triangles des objets dont le nom commence par `prefixe` et dont la
	/// suite commence par l'un des `genres` (flux de la hauteur Y à travers chaque face : exact sur un maillage fermé).
	nk_int64 Volume6(const ObjLu &o, const NkString &prefixe, const char *const *genres, int nGenres) {
		nk_int64 s = 0;
		for (nk_size t = 0; t < o.objetFace.Size(); ++t) {
			const nk_int32 ob = o.objetFace[t];
			if (ob < 0)
				continue;
			const NkString &nom = o.noms[static_cast<nk_size>(ob)];
			bool garde = nGenres == 0;
			for (int g = 0; g < nGenres && !garde; ++g) {
				const NkString attendu = prefixe + genres[g];
				garde = nom.Length() >= attendu.Length();
				for (nk_size k = 0; garde && k < attendu.Length(); ++k)
					garde = nom.CStr()[k] == attendu.CStr()[k];
			}
			if (!garde)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3], *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], az = p1[2] - p0[2], bx = p2[0] - p0[0], bz = p2[2] - p0[2];
			const nk_int64 cy = az * bx - ax * bz;
			s += (p0[1] + p1[1] + p2[1]) * cy;
		}
		return s;
	}
	void TrierU64(NkVector<nk_uint64> &a) { // tas : quelques centaines de milliers d'arêtes
		const nk_size n = a.Size();
		auto descendre = [&a](nk_size i, nk_size fin) {
			for (;;) {
				nk_size g = 2 * i + 1;
				if (g >= fin)
					return;
				if (g + 1 < fin && a[g + 1] > a[g])
					++g;
				if (a[i] >= a[g])
					return;
				const nk_uint64 x = a[i];
				a[i] = a[g];
				a[g] = x;
				i = g;
			}
		};
		for (nk_size i = n / 2; i > 0; --i)
			descendre(i - 1, n);
		for (nk_size fin = n; fin > 1; --fin) {
			const nk_uint64 x = a[0];
			a[0] = a[fin - 1];
			a[fin - 1] = x;
			descendre(0, fin - 1);
		}
	}
	/// Arêtes sans leur arête inverse (bords), arêtes doublées, triangles dégénérés.
	void Fermeture(const ObjLu &o, nk_size &bords, nk_size &doubles, nk_size &degeneres) {
		bords = doubles = degeneres = 0;
		NkVector<nk_uint64> A;
		for (nk_size t = 0; t * 3 < o.f.Size(); ++t) {
			const nk_int64 i[3] = {o.f[3 * t], o.f[3 * t + 1], o.f[3 * t + 2]};
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(i[0]) * 3], *p1 = &o.v[static_cast<nk_size>(i[1]) * 3], *p2 = &o.v[static_cast<nk_size>(i[2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0], by = p2[1] - p0[1], bz = p2[2] - p0[2];
			if (i[0] == i[1] || i[1] == i[2] || i[0] == i[2] || (ay * bz - az * by == 0 && az * bx - ax * bz == 0 && ax * by - ay * bx == 0))
				++degeneres;
			for (int k = 0; k < 3; ++k)
				A.PushBack((static_cast<nk_uint64>(i[k]) << 32) | static_cast<nk_uint64>(i[(k + 1) % 3]));
		}
		TrierU64(A);
		for (nk_size k = 0; k < A.Size(); ++k) {
			if (k > 0 && A[k] == A[k - 1])
				++doubles;
			const nk_uint64 inv = (A[k] << 32) | (A[k] >> 32);
			nk_size lo = 0, hi = A.Size();
			while (lo < hi) {
				const nk_size mi = (lo + hi) / 2;
				if (A[mi] < inv)
					lo = mi + 1;
				else
					hi = mi;
			}
			if (lo >= A.Size() || A[lo] != inv)
				++bords;
		}
	}
	/// Six fois le volume des murs d'un niveau, CALCULÉ sans la maquette : l'aire de l'union des murs pleins (même
	/// fonction que les surfaces nettes) × leur hauteur, plus les murets, moins chaque ouverture (largeur × hauteur ×
	/// épaisseur du mur percé).
	/// « vitrees » (23/12) : celles qui doivent recevoir un verre (les fenêtres, les portes baie et coulissante) sur un mur.
	nk_int64 VolumeMursCalcule6(const NkPlanDocument &d, const NkPlanNiveau &n, nk_int32 &surMur, nk_int32 *vitrees = nullptr) {
		NkVector<NkPlanMurDeduit> M;
		NkPlanMurs(d, n, M);
		// (23/12) la règle : les murs extérieurs sur toute la hauteur d'étage (2h), les cloisons, les ouvertures et
		// les murets sous la dalle. Première version : « pleins × (2h - 2 dalle) » pour tous les murs.
		NkVector<NkPlanRect> ext, pleins, murets, rien;
		for (nk_size i = 0; i < M.Size(); ++i) {
			(M[i].genre == NkPlanGenreMur::NK_MURET ? murets : pleins).PushBack(M[i].r2);
			if (M[i].genre == NkPlanGenreMur::NK_EXT)
				ext.PushBack(M[i].r2);
		}
		nk_int64 hm = 2 * n.h - 2 * NK_PLAN_DALLE;
		if (hm <= 0)
			hm = 2 * n.h;
		const nk_int64 hMuret = 2 * NK_PLAN_MURET_HAUTEUR < hm ? 2 * NK_PLAN_MURET_HAUTEUR : hm;
		nk_int64 v = NkPlanAireMoins(ext, rien) * (2 * n.h) + NkPlanAireMoins(pleins, ext) * hm + NkPlanAireMoins(murets, pleins) * hMuret;
		auto ouverture = [&](NkPlanSens s, nk_int64 pos, nk_int64 centre, nk_int64 largeur, nk_int64 bas, nk_int64 haut, bool verre) {
			nk_int64 e = 0;
			for (nk_size i = 0; i < M.Size(); ++i)
				if (M[i].genre != NkPlanGenreMur::NK_MURET && M[i].sens == s && M[i].pos == pos && M[i].a < centre + largeur / 2 &&
					centre - largeur / 2 < M[i].b && M[i].epaisseur > e)
					e = M[i].epaisseur;
			if (haut > hm)
				haut = hm;
			if (e > 0 && haut > bas) {
				v -= (2 * largeur) * (haut - bas) * (2 * e);
				++surMur; // une ouverture du plan qui tombe sur un mur plein : la maquette doit la percer
				if (verre && vitrees)
					++*vitrees;
			}
		};
		for (nk_size k = 0; k < n.portes.Size(); ++k)
			ouverture(n.portes[k].sens, n.portes[k].pos, n.portes[k].centre, n.portes[k].largeur, 0, 2 * NK_PLAN_PORTE_HAUTEUR,
					  n.portes[k].type == "baie" || n.portes[k].type == "coulissante");
		for (nk_size k = 0; k < n.fenetres.Size(); ++k)
			ouverture(n.fenetres[k].sens, n.fenetres[k].pos, n.fenetres[k].centre, n.fenetres[k].largeur, 2 * n.fenetres[k].allege,
					  2 * (n.fenetres[k].allege + n.fenetres[k].hauteur), true);
		return 6 * v;
	}
	/// Les boîtes de la maquette qui contiennent STRICTEMENT le point (px, py) (demi-unités) couvrent-elles [z0, z1] ?
	bool Couvre(const NkPlanMaquette &m, nk_int64 px, nk_int64 py, nk_int64 z0, nk_int64 z1) {
		NkVector<nk_int64> a, b; // les intervalles, triés par leur bas
		for (nk_size i = 0; i < m.boites.Size(); ++i) {
			const NkPlanBoite &x = m.boites[i];
			if (x.x0 < px && px < x.x1 && x.y0 < py && py < x.y1) {
				nk_size j = a.Size();
				a.PushBack(x.z0);
				b.PushBack(x.z1);
				while (j > 0 && a[j - 1] > a[j]) {
					const nk_int64 ta = a[j], tb = b[j];
					a[j] = a[j - 1];
					b[j] = b[j - 1];
					a[j - 1] = ta;
					b[j - 1] = tb;
					--j;
				}
			}
		}
		nk_int64 atteint = z0;
		for (nk_size i = 0; i < a.Size() && atteint < z1; ++i)
			if (a[i] <= atteint && b[i] > atteint)
				atteint = b[i];
		return atteint >= z1;
	}
	/// (23/12) L'ENVELOPPE, sondée dans les boîtes, sans refaire le calcul de la maquette :
	///   - aucune RAINURE : sur chaque mur extérieur qui donne dehors, ses deux faces sont pleines sur toute la hauteur
	///     d'étage (hors ouvertures), sur jusqu'à 7 points de sa longueur ;
	///   - aucun TOIT OUVERT : sous chaque pièce (sauf le vide), la tranche de sa dalle de sol est pleine ; au-dessus de
	///     chaque pièce fermée, la tranche de la dalle du dessus (toit ou plancher), sauf sous un « vide » ; 25 points
	///     par rectangle (coordonnées impaires : jamais sur un bord).
	bool Enveloppe(const NkPlanDocument &d, const NkPlanMaquette &m, nk_int32 &rainures, nk_int32 &toits, NkString &detail) {
		rainures = toits = 0;
		const nk_int64 D2 = 2 * NK_PLAN_DALLE;
		for (nk_size ib = 0; ib < d.batiments.Size(); ++ib) {
			const NkPlanBatiment &bat = d.batiments[ib];
			for (nk_size in = 0; in < bat.niveaux.Size(); ++in) {
				const NkPlanNiveau &n = bat.niveaux[in];
				const nk_int64 zb = 2 * n.z, zh = 2 * n.z + 2 * n.h;
				NkVector<NkPlanMurDeduit> M;
				NkPlanMurs(d, n, M);
				for (nk_size i = 0; i < M.Size(); ++i) {
					const NkPlanMurDeduit &w = M[i];
					if (w.genre != NkPlanGenreMur::NK_EXT || (w.pieceA >= 0 && w.pieceB >= 0))
						continue;
					for (int k = 1; k <= 7; ++k) {
						const nk_int64 t2 = (2 * w.a + (2 * w.b - 2 * w.a) * k / 8) | 1;
						bool dansOuverture = false;
						for (nk_size p = 0; p < n.portes.Size(); ++p)
							if (n.portes[p].sens == w.sens && n.portes[p].pos == w.pos && t2 > 2 * n.portes[p].centre - n.portes[p].largeur - 2 &&
								t2 < 2 * n.portes[p].centre + n.portes[p].largeur + 2)
								dansOuverture = true;
						for (nk_size p = 0; p < n.fenetres.Size(); ++p)
							if (n.fenetres[p].sens == w.sens && n.fenetres[p].pos == w.pos &&
								t2 > 2 * n.fenetres[p].centre - n.fenetres[p].largeur - 2 && t2 < 2 * n.fenetres[p].centre + n.fenetres[p].largeur + 2)
								dansOuverture = true;
						if (dansOuverture)
							continue;
						for (int face = -1; face <= 1; face += 2) {
							const nk_int64 q = 2 * w.pos + face * (w.epaisseur - 1);
							const nk_int64 px = w.sens == NkPlanSens::NK_V ? q : t2, py = w.sens == NkPlanSens::NK_V ? t2 : q;
							if (!Couvre(m, px, py, zb, zh)) {
								if (++rainures <= 3)
									detail += NkString(" rainure ") + n.id + " (" + Entier(px) + ", " + Entier(py) + ") ;";
							}
						}
						break; // un point par mur suffit à voir la rainure ; les autres ne servent qu'à fuir les ouvertures
					}
				}
				// les niveaux du dessus (leur « vide » laisse la double hauteur ouverte)
				for (nk_size k = 0; k < n.pieces.Size(); ++k) {
					const NkPlanPiece &q = n.pieces[k];
					if (q.type == "vide")
						continue;
					const bool fermee = !NkPlanTypeOuvert(d, q.type);
					for (nk_size r = 0; r < q.rects.Size(); ++r) {
						const NkPlanRect &R = q.rects[r];
						for (int i = 0; i < 5; ++i)
							for (int j = 0; j < 5; ++j) {
								const nk_int64 px = (2 * R.x0 + (2 * R.x1 - 2 * R.x0) * (2 * i + 1) / 10) | 1;
								const nk_int64 py = (2 * R.y0 + (2 * R.y1 - 2 * R.y0) * (2 * j + 1) / 10) | 1;
								bool sousVide = false;
								for (nk_size jv = 0; jv < bat.niveaux.Size() && !sousVide; ++jv)
									if (bat.niveaux[jv].z == n.z + n.h)
										for (nk_size kv = 0; kv < bat.niveaux[jv].pieces.Size(); ++kv)
											if (bat.niveaux[jv].pieces[kv].type == "vide")
												for (nk_size rv = 0; rv < bat.niveaux[jv].pieces[kv].rects.Size(); ++rv) {
													const NkPlanRect &V = bat.niveaux[jv].pieces[kv].rects[rv];
													if (2 * V.x0 < px && px < 2 * V.x1 && 2 * V.y0 < py && py < 2 * V.y1)
														sousVide = true;
												}
								// (23/12, soir, version 3) une TRÉMIE d'escalier droit est voulue : au-dessus d'un escalier du
								// niveau du dessous, le sol peut être ouvert ; le plafond d'un escalier aussi. Sa place exacte est
								// mesurée par « formes_escalier_droit » (ouverte au-dessus des hautes marches, fermée ailleurs).
								// Avant : « const bool sol = Couvre(...) » et « toit = !fermee || sousVide || Couvre(...) ».
								bool surEscalier = false;
								for (nk_size jv = 0; jv < bat.niveaux.Size() && !surEscalier; ++jv)
									if (bat.niveaux[jv].z + bat.niveaux[jv].h == n.z)
										for (nk_size kv = 0; kv < bat.niveaux[jv].pieces.Size(); ++kv) {
											const NkPlanPiece &E = bat.niveaux[jv].pieces[kv];
											if (!(E.type == "escalier") && !(E.type == "escalier_ext"))
												continue;
											for (nk_size rv = 0; rv < E.rects.Size(); ++rv) {
												const NkPlanRect &V = E.rects[rv];
												if (2 * V.x0 < px && px < 2 * V.x1 && 2 * V.y0 < py && py < 2 * V.y1)
													surEscalier = true;
											}
										}
								const bool escalier = q.type == "escalier" || q.type == "escalier_ext";
								const bool sol = surEscalier || Couvre(m, px, py, zb - D2, zb);
								const bool toit = !fermee || sousVide || escalier || Couvre(m, px, py, zh - D2, zh);
								if (!sol || !toit) {
									if (++toits <= 3)
										detail += NkString(" ") + (sol ? "toit" : "sol") + " ouvert " + n.id + "/" + q.id + " ;";
								}
							}
					}
				}
			}
		}
		return rainures == 0 && toits == 0;
	}
	/// (23/12) Les matières : les murs, les sols et les toits n'en partagent aucune, et chacune est décrite (Kd) dans le .mtl,
	/// avec une couleur à elle.
	bool MatieresDistinctes(const NkPlanMaquette &m, NkString &detail) {
		const NkString mtl = NkPlanMaquetteMtl(m);
		NkVector<NkString> murs, sols, toits;
		auto ajouter = [](NkVector<NkString> &v, const NkString &s) {
			for (nk_size i = 0; i < v.Size(); ++i)
				if (v[i] == s)
					return;
			v.PushBack(s);
		};
		// par le GENRE des boîtes, pas par le nom des objets (première version : « _toit_ » dans le nom ; un niveau
		// nommé « i_toit » rangeait ses murs parmi les toits)
		for (nk_size i = 0; i < m.boites.Size(); ++i) {
			const NkString &mat = m.matieres[static_cast<nk_size>(m.boites[i].objet)];
			const NkPlanGenreBoite g = m.boites[i].genre;
			if (g == NkPlanGenreBoite::NK_MUR || g == NkPlanGenreBoite::NK_AUTOUR_OUVERTURE)
				ajouter(murs, mat);
			else if (g == NkPlanGenreBoite::NK_SOL)
				ajouter(sols, mat);
			else if (g == NkPlanGenreBoite::NK_PLAFOND)
				ajouter(toits, mat);
		}
		bool ok = !murs.Empty() && !sols.Empty() && !toits.Empty();
		NkVector<NkString> kd;
		auto controler = [&](const NkVector<NkString> &v, const NkVector<NkString> &a, const NkVector<NkString> &b, const char *quoi) {
			for (nk_size i = 0; i < v.Size(); ++i) {
				for (nk_size j = 0; j < a.Size(); ++j)
					if (a[j] == v[i]) {
						ok = false;
						detail += NkString(" ") + quoi + " partage « " + v[i] + " » ;";
					}
				for (nk_size j = 0; j < b.Size(); ++j)
					if (b[j] == v[i]) {
						ok = false;
						detail += NkString(" ") + quoi + " partage « " + v[i] + " » ;";
					}
				const nk_size p = Chercher(mtl, (NkString("newmtl ") + v[i] + "\nKd ").CStr(), 0);
				if (p >= mtl.Length()) {
					ok = false;
					detail += NkString(" « ") + v[i] + " » absente du .mtl ;";
					continue;
				}
				nk_size suite = 0;
				const NkString c = Apres(mtl, p, "Kd ", "\n", suite);
				for (nk_size j = 0; j < kd.Size(); ++j)
					if (kd[j] == c) {
						ok = false;
						detail += NkString(" couleur « ") + c + " » en double ;";
					}
				kd.PushBack(c);
			}
		};
		controler(murs, sols, toits, "les murs");
		controler(sols, murs, toits, "les sols");
		controler(toits, murs, sols, "les toits");
		if (ok)
			detail = Entier(static_cast<nk_int64>(murs.Size() + sols.Size() + toits.Size())) + " matières : murs « " + murs[0] + " », sols « " +
					 sols[0] + " »" + (sols.Size() > 1 ? NkString(" (et ") + Entier(static_cast<nk_int64>(sols.Size() - 1)) + ")" : NkString()) +
					 ", toits « " + toits[0] + " »";
		return ok;
	}
	/// Le nombre d'objets de l'OBJ dont le nom commence par `prefixe` et qui ont au moins une face.
	nk_int32 ObjetsAvecPrefixe(const ObjLu &o, const NkString &prefixe) {
		NkVector<nk_int32> vu;
		vu.Resize(o.noms.Size());
		for (nk_size i = 0; i < vu.Size(); ++i)
			vu[i] = 0;
		for (nk_size t = 0; t < o.objetFace.Size(); ++t)
			if (o.objetFace[t] >= 0)
				vu[static_cast<nk_size>(o.objetFace[t])] = 1;
		nk_int32 n = 0;
		for (nk_size i = 0; i < o.noms.Size(); ++i)
			if (vu[i] && Chercher(o.noms[i], prefixe.CStr(), 0) == 0)
				++n;
		return n;
	}
	NkString ouverturesParNiveau; ///< le relevé « niveau : ouvertures (vitrées) » du dernier VerifierMaquette, pour les verdicts
	/// Vérifie la maquette d'un document : faux (et le détail) au premier écart.
	bool VerifierMaquette(const NkPlanDocument &d, const NkPlanMaquette &m, const NkString &obj, NkString &detail, nk_int64 &total6) {
		ObjLu o;
		NkString err;
		detail = NkString();
		total6 = 0;
		if (!LireObjTexte(obj, o, err)) {
			detail = NkString("OBJ illisible : ") + err;
			return false;
		}
		bool ok = true;
		nk_size bords = 0, doubles = 0, degeneres = 0;
		Fermeture(o, bords, doubles, degeneres);
		const nk_size mal = MalTournes(o);
		if (bords || doubles || degeneres || mal) {
			ok = false;
			detail += NkString(" maillage : ") + Entier(static_cast<nk_int64>(bords)) + " arêtes de bord, " +
					  Entier(static_cast<nk_int64>(doubles)) + " doublées, " + Entier(static_cast<nk_int64>(degeneres)) + " triangles dégénérés, " +
					  Entier(static_cast<nk_int64>(mal)) + " sans normale sortante ;";
		}
		static const char *const kMurs[3] = {"murs", "murets", "ouverture_"};
		// plan : toutes les ouvertures écrites ; surMur : celles qui tombent sur un mur plein (calculé sans la
		// maquette). Une baie entre deux espaces sans mur n'a rien à percer : elle est dite, pas comptée (vu sur un
		// immeuble : 2 baies entre parties communes ouvertes ; première version : percées == plan, rouge à tort)
		nk_int32 plan = 0, surMur = 0;
		ouverturesParNiveau = NkString();
		for (nk_size b = 0; b < d.batiments.Size(); ++b)
			for (nk_size in = 0; in < d.batiments[b].niveaux.Size(); ++in) {
				const NkPlanNiveau &n = d.batiments[b].niveaux[in];
				plan += static_cast<nk_int32>(n.portes.Size() + n.fenetres.Size());
				const NkString pre = d.batiments[b].id + "_" + n.id + "_";
				const nk_int64 lu = Volume6(o, pre, kMurs, 3);
				const nk_int32 avant = surMur;
				nk_int32 vitrees = 0;
				const nk_int64 calc = VolumeMursCalcule6(d, n, surMur, &vitrees);
				if (lu != calc) {
					ok = false;
					detail += NkString(" ") + n.id + " : murs " + Brut(lu) + " au lieu de " + Brut(calc) + " (6 × demi-unités cubes) ;";
				}
				// (23/12) NIVEAU PAR NIVEAU, lu dans l'OBJ : une ouverture percée = un objet « ouverture_ » (son allège ou
				// son linteau), une vitrée = un objet « vitrage_ ». Attendus : ceux du plan qui tombent sur un mur.
				const nk_int32 trousObj = ObjetsAvecPrefixe(o, pre + "ouverture_"), verresObj = ObjetsAvecPrefixe(o, pre + "vitrage_");
				if (trousObj != surMur - avant || verresObj != vitrees) {
					ok = false;
					detail += NkString(" ") + n.id + " : OBJ " + Entier(trousObj) + " ouvertures et " + Entier(verresObj) + " vitrages, plan " +
							  Entier(surMur - avant) + " et " + Entier(vitrees) + " ;";
				}
				ouverturesParNiveau += NkString(n.id) + " " + Entier(trousObj) + (verresObj ? NkString(" (") + Entier(verresObj) + " vitrées)" : NkString()) + ", ";
			}
		total6 = Volume6(o, NkString(), nullptr, 0);
		if (m.ouvertures != surMur || m.ouvertures + static_cast<nk_int32>(m.sansMur.Size()) != plan) {
			ok = false;
			detail += NkString(" ") + Entier(m.ouvertures) + " ouvertures percées pour " + Entier(surMur) + " sur un mur (" + Entier(plan) +
					  " au plan) ;";
			for (nk_size i = 0; i < m.sansMur.Size(); ++i)
				detail += NkString(" [") + m.sansMur[i] + "]";
		}
		// (23/12) l'enveloppe (aucune rainure, aucun toit ouvert) et les matières
		nk_int32 rainures = 0, toits = 0;
		NkString sonde;
		if (!Enveloppe(d, m, rainures, toits, sonde)) {
			ok = false;
			detail += NkString(" enveloppe : ") + Entier(rainures) + " rainure(s), " + Entier(toits) + " sol(s) ou toit(s) ouvert(s) :" + sonde;
		}
		NkString mat;
		if (!MatieresDistinctes(m, mat)) {
			ok = false;
			detail += NkString(" matières :") + mat;
		}
		return ok;
	}
	/// Le nom d'un chemin sans son dossier (« E:/x/maison » -> « maison »).
	NkString NomDeBase(const char *chemin) {
		const char *p = chemin;
		for (const char *c = chemin; *c; ++c)
			if (*c == '/' || *c == '\\')
				p = c + 1;
		return NkString(p);
	}
	bool EcrireTexte(const char *chemin, const NkString &t) {
		NkVector<nk_uint8> b;
		b.Resize(t.Length());
		for (nk_size i = 0; i < t.Length(); ++i)
			b[i] = static_cast<nk_uint8>(t.CStr()[i]);
		return NkFile::WriteAllBytes(chemin, b);
	}
	// ---------------------------------------------------------------------------------------------------------------
	// La version 2 du format (« monte ») et le sens de montée dessiné ; la table des usages
	// ---------------------------------------------------------------------------------------------------------------
	void BancVersion2() {
		// deux escaliers inventés : esc1 monte vers -y (le long de son grand côté), esc2 vers -x. Attendu, écrit avant :
		// la flèche de esc1 a sa tête plus bas (y) que son pied, celle de esc2 plus à gauche (x) ; le texte réécrit
		// commence par « nkplan 2 » et garde « monte -y » ; relu, il est égal.
		const char *kV2 = "nkplan 2\n"
						  "titre \"Deux escaliers (inventés)\"\n"
						  "etat \"ESQUISSE\"\n"
						  "date \"23/12/2026\"\n"
						  "terrain largeur 20 profondeur 20 rue 5 nord 0\n"
						  "murs ext 0.2 int 0.12\n"
						  "batiment b \"La cage\"\n"
						  "  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n"
						  "    piece esc1 escalier \"Escalier 1\" rect 0 0 3 5 monte -y\n"
						  "    piece esc2 escalier \"Escalier 2\" rect 3 0 9 3 monte -x\n";
		NkPlanDocument d, d2;
		NkPlanErreur e;
		if (!LireTexte(kV2, d, e)) {
			Verdict(false, "format_version_2", e.message);
			return;
		}
		const NkString t = NkPlanEcrire(d);
		NkString ou;
		const bool relu = NkPlanLire(t.CStr(), t.Length(), d2, e) && NkPlanEgaux(d, d2, ou) && NkPlanEcrire(d2) == t;
		const bool v2 = Chercher(t, "nkplan 2\n", 0) == 0 && Chercher(t, " monte -y\n", 0) < t.Length() && d.version == 2;
		Verdict(relu && v2, "format_version_2",
				relu && v2 ? NkString("« nkplan 2 » et « monte » lus, réécrits, relus égaux") : NkString("diffère : ") + ou + " / " + t);
		// l'ancien format : « nkplan 1 » se réécrit « nkplan 1 » ; « monte » y est refusé ; une version 4 est refusée (la 3 est lue depuis les formes)
		NkPlanDocument m;
		const bool v1 = LireTexte(kMaison, m, e) && Chercher(NkPlanEcrire(m), "nkplan 1\n", 0) == 0;
		NkString t1(kV2);
		t1 = NkString("nkplan 1") + NkString(t1.CStr() + 8);
		NkPlanDocument x;
		NkPlanErreur e1, e3;
		const bool refus1 = !LireTexte(t1.CStr(), x, e1) && Chercher(e1.message, "demande la version 2", 0) < e1.message.Length();
		// (23/12, formes) la version 3 est lue désormais : la version refusée devient la 4. Avant :
		// const NkString t3 = NkString("nkplan 3") + NkString(kV2 + 8);
		// (26/12) la version 4 est lue (les hauteurs de mur) : la version refusée devient la 5. Avant : « nkplan 4 »
		const NkString t3 = NkString("nkplan 5") + NkString(kV2 + 8);
		const bool refus3 = !LireTexte(t3.CStr(), x, e3) && Chercher(e3.message, "inconnue", 0) < e3.message.Length();
		Verdict(v1 && refus1 && refus3, "format_version_1_telle_quelle",
				v1 && refus1 && refus3 ? NkString("« nkplan 1 » réécrit tel quel ; « ") + e1.message + " » ; « " + e3.message + " »"
									   : NkString("version 1 : ") + (v1 ? "ok" : "réécrite autrement") + " ; refus : « " + e1.message + " » « " + e3.message + " »");
		// le sens dessiné : relu dans `data-fleche` (pied puis tête, unités réelles)
		const NkString svg = NkPlanSvgNiveau(d, 0, 0, 1, 1);
		auto fleche = [&svg](const char *id, nk_int64 *v4) {
			const nk_size i = Chercher(svg, (NkString("data-escalier=\"") + id + "\"").CStr(), 0);
			if (i >= svg.Length())
				return false;
			nk_size suite = 0;
			const NkString f = Apres(svg, i, "data-fleche=\"", "\"", suite);
			const char *p = f.CStr();
			for (int k = 0; k < 4; ++k) {
				while (*p == ' ')
					++p;
				const bool neg = *p == '-';
				if (neg)
					++p;
				if (!(*p >= '0' && *p <= '9'))
					return false;
				v4[k] = 0;
				while (*p >= '0' && *p <= '9')
					v4[k] = v4[k] * 10 + (*p++ - '0');
				if (neg)
					v4[k] = -v4[k];
			}
			return true;
		};
		nk_int64 a[4] = {0, 0, 0, 0}, b[4] = {0, 0, 0, 0};
		const bool lus = fleche("esc1", a) && fleche("esc2", b);
		const bool sens = lus && a[0] == a[2] && a[3] < a[1] && b[1] == b[3] && b[2] < b[0];
		Verdict(sens, "escalier_sens_de_montee",
				sens ? NkString("esc1 monte vers -y, esc2 vers -x : les flèches dessinées vont dans le sens écrit")
					 : NkString("flèches : esc1 ") + Entier(a[0]) + " " + Entier(a[1]) + " -> " + Entier(a[2]) + " " + Entier(a[3]) + ", esc2 " +
						   Entier(b[0]) + " " + Entier(b[1]) + " -> " + Entier(b[2]) + " " + Entier(b[3]));
	}
	// (version 4) LA HAUTEUR PARTICULIÈRE D'UN MUR : un plan d'avant se relit et se réécrit à l'octet près, sans « hauteur_mur » ;
	// avec la ligne, le plan passe à « nkplan 4 », se relit égal ; en version 3 la ligne est refusée ; dans le volume, le
	// mur sud d'une pièce de 4 × 3 m monte à 1,00 m et les autres gardent l'étage.
	void BancHauteurMur() {
		static const char *const kSalle = "nkplan 1\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\n    piece p chambre \"P\" rect 0 0 4 3\n";
		NkPlanDocument d, d2, x;
		NkPlanErreur e, e3;
		if (!LireTexte(kSalle, d, e)) {
			Verdict(false, "format_hauteur_mur", e.message);
			return;
		}
		const NkString avant = NkPlanEcrire(d);
		NkPlanMaquette m0, m1;
		NkPlanMaquetteConstruire(d, m0);
		NkPlanHauteurMur h;
		h.sens = NkPlanSens::NK_H;
		h.pos = 0;
		h.de = 0;
		h.a = 40000;
		h.h = 10000;
		d.batiments[0].niveaux[0].hauteursMurs.PushBack(h);
		const NkString t = NkPlanEcrire(d);
		NkString ou;
		const bool relu = NkPlanLire(t.CStr(), t.Length(), d2, e) && NkPlanEgaux(d, d2, ou) && NkPlanEcrire(d2) == t;
		const bool v4 = Chercher(t, "nkplan 4\n", 0) == 0 && Chercher(t, "hauteur_mur h 0 0 4 1\n", 0) < t.Length();
		NkString t3 = NkString("nkplan 3") + NkString(t.CStr() + 8);
		const bool refus = !LireTexte(t3.CStr(), x, e3) && Chercher(e3.message, "demande la version 4", 0) < e3.message.Length();
		Verdict(Chercher(avant, "nkplan 1\n", 0) == 0 && Chercher(avant, "hauteur_mur", 0) >= avant.Length() && relu && v4 && refus,
				"format_hauteur_mur", NkString("relu=") + (relu ? "1" : "0") + " v4=" + (v4 ? "1" : "0") + " refus3=" + (refus ? "1" : "0") + " " + t);
		// le volume : le haut du mur au milieu du côté sud (y = 0) et du côté nord (y = 3 m), en demi-unités
		NkPlanMaquetteConstruire(d, m1);
		auto haut = [](const NkPlanMaquette &m, nk_int64 y) {
			nk_int64 z = 0;
			for (nk_size i = 0; i < m.boites.Size(); ++i) {
				const NkPlanBoite &b = m.boites[i];
				if (b.genre == NkPlanGenreBoite::NK_MUR && b.z0 < 60000 && b.x0 <= 40000 && 40000 <= b.x1 && b.y0 <= y && y <= b.y1 && b.z1 > z) // sans l'acrotère
					z = b.z1;
			}
			return z;
		};
		const bool volume = haut(m0, 0) == 60000 && haut(m1, 0) == 20000 && haut(m1, 60000) == 60000;
		Verdict(volume, "maquette_hauteur_mur",
				NkString::Format("sud %lld puis %lld, nord %lld (demi-unités)", static_cast<long long>(haut(m0, 0)), static_cast<long long>(haut(m1, 0)),
								 static_cast<long long>(haut(m1, 60000))));
	}

	void BancUsages() {
		// la table des usages, attendus écrits avant : la buanderie et la laverie n'ont JAMAIS de douche
		struct Cas {
			const char *type, *nom;
			bool wc;
			const char *attendu;
		};
		static const Cas kCas[] = {
			{"eau", "Buanderie", false, "lave_linge,evier,"}, {"eau", "Laverie", false, "lave_linge,evier,"},
			{"eau", "Douche des\nparents", false, "douche,lavabo,"}, {"eau", "WC", true, "wc,"},
			{"eau", "Vestiaire,\nWC", false, "wc,lave_mains,"}, {"eau", "Salle de bain", false, "baignoire,lavabo,"},
			{"eau", "Salle\nd'eau", false, "douche,lavabo,"}, {"garage", "Garage", false, "voiture,"},
			{"dressing", "Dressing", false, "penderie,"}, {"chambre", "Chambre", false, "lit,"},
			{"circ", "Couloir", false, ""}};
		NkString faux;
		for (const Cas &c : kCas) {
			NkPlanPiece q;
			q.type = c.type;
			q.nom = c.nom;
			q.wc = c.wc;
			NkPlanMeuble t[4];
			const int n = NkPlanMeublesDe(q, t, 4);
			NkString s;
			for (int k = 0; k < n; ++k)
				s += NkString(t[k].nom) + ",";
			if (!(s == c.attendu))
				faux += NkString(" ") + c.nom + " : « " + s + " » au lieu de « " + c.attendu + " » ;";
		}
		Verdict(faux.Empty(), "dessin_table_des_usages",
				faux.Empty() ? NkString("11 pièces : buanderie et laverie sans douche (lave-linge, évier), WC, bain, garage, dressing...")
							 : NkString("écarts :") + faux);
	}
	void BancMaquette() {
		// 1. une pièce seule de 4 × 5 m, murs extérieurs de 0,20 m, étage de 3 m, une porte de 0,90 m (2,10 m de haut)
		// et une fenêtre de 1,20 × 1,00 m. CALCULÉ À LA MAIN, avant la mesure (règle du 23/12 : murs extérieurs sur
		// toute la hauteur d'étage, le toit entre les murs) :
		//   union des murs = 4,20 × 5,20 - 3,80 × 4,80 = 3,60 m² ; × 3,00 = 10,80 m³ ;
		//   moins la porte 0,90 × 2,10 × 0,20 = 0,378 et la fenêtre 1,20 × 1,00 × 0,20 = 0,24 : MURS = 10,182 m³ ;
		//   dalle de sol 4 × 5 × 0,20 = 4 m³, toit entre les murs 3,80 × 4,80 × 0,20 = 3,648 m³ : TOUT = 17,83 m³.
		//   1 m³ = 8e12 demi-unités cubes : 6 × 10,182 × 8e12 = 488 736 000 000 000 ; 6 × 17,83 × 8e12 = 855 840 000 000 000.
		// (Première règle, murs sous la dalle et plafond sur toute la pièce : 9,462 et 17,462 m³.)
		//   (23/12) LES MENUISERIES, dans le trou, cadre 0,05 de face sur 0,07 de profondeur :
		//   porte : 2 montants 0,05 × 0,07 × 2,10 = 0,0147, la traverse haute 0,80 × 0,05 × 0,07 = 0,0028, le vantail
		//   plein (porte vers dehors) 0,80 × 0,04 × 2,05 = 0,0656 ;
		//   fenêtre : 2 montants 0,05 × 0,07 × 1,00 = 0,007, 2 traverses 1,10 × 0,05 × 0,07 = 0,0077, le verre
		//   1,10 × 0,90 × 0,02 = 0,0198. MENUISERIES = 0,1176 m³ : 6 × 0,1176 × 8e12 = 5 644 800 000 000 ;
		//   TOUT = 17,83 + 0,1176 = 17,9476 m³ : 861 484 800 000 000.
		//   (FORMES-2) L'ACROTÈRE du toit plat, sur l'axe des quatre murs : 2 × (4 + 5) = 18 m × 0,20 × 0,50 = 1,80 m³ ;
		//   TOUT = 17,9476 + 1,80 = 19,7476 m³ : 6 × 19,7476 × 8e12 = 947 884 800 000 000.
		const char *kPiece = "nkplan 1\n"
							 "titre \"Pièce seule (inventée)\"\n"
							 "etat \"ESQUISSE\"\n"
							 "date \"23/12/2026\"\n"
							 "terrain largeur 20 profondeur 20 rue 5 nord 0\n"
							 "murs ext 0.2 int 0.12\n"
							 "batiment b \"Le cube\"\n"
							 "  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n"
							 "    piece p sejour \"Pièce\" rect 0 0 4 5\n"
							 "    porte battant entre p dehors mur h pos 0 centre 2 largeur 0.9 vers p charniere min\n"
							 "    fenetre p mur v pos 4 centre 2.5 largeur 1.2 allege 1 hauteur 1\n";
		NkPlanDocument p;
		NkPlanErreur e;
		if (!LireTexte(kPiece, p, e)) {
			Verdict(false, "maquette_piece_a_la_main", e.message);
			return;
		}
		NkPlanMaquette mp;
		NkPlanMaquetteConstruire(p, mp);
		const NkString objP = NkPlanMaquetteObj(p, mp);
		ObjLu op;
		NkString err;
		const bool lu = LireObjTexte(objP, op, err);
		static const char *const kMurs[3] = {"murs", "murets", "ouverture_"};
		const nk_int64 murs = lu ? Volume6(op, NkString("b_n0_"), kMurs, 3) : -1, tout = lu ? Volume6(op, NkString(), nullptr, 0) : -1;
		static const char *const kMenuiseries[3] = {"menuiserie_", "vitrage_", "vantail_"};
		const nk_int64 menu = lu ? Volume6(op, NkString("b_n0_"), kMenuiseries, 3) : -1;
		// (avant les menuiseries : tout == 855840000000000LL ; avant l'acrotère : 861484800000000LL ; gardés pour mémoire)
		const bool aLaMain = murs == 488736000000000LL && menu == 5644800000000LL && tout == 947884800000000LL && mp.ouvertures == 2 &&
							 mp.vitrages == 1;
		Verdict(aLaMain, "maquette_piece_a_la_main",
				aLaMain ? NkString("murs 10,182 m³, menuiseries 0,1176 m³ (1 vitrage), acrotère 1,80 m³, tout 19,7476 m³, 2 ouvertures percées : égaux au calcul à la main")
					 : NkString("murs ") + Brut(murs) + ", menuiseries " + Brut(menu) + ", tout " + Brut(tout) + ", " +
						   Entier(mp.ouvertures) + " ouvertures, " + Entier(mp.vitrages) + " vitrages (" + err + ")");
		// 2. la maison inventée : chaque niveau, ouvertures, fermeture
		NkPlanDocument d;
		if (!LireTexte(kMaison, d, e)) {
			Verdict(false, "maquette_maison", e.message);
			return;
		}
		NkPlanMaquette m;
		NkPlanMaquetteConstruire(d, m);
		const char *sortie = env::GetEnvVar("NK_PLAN_MAQUETTE_EXEMPLE"); // base des fichiers : <base>.obj, .mtl, _vues.html
		const NkString mtllib = sortie && sortie[0] ? NomDeBase(sortie) + ".mtl" : NkString();
		const NkString obj = NkPlanMaquetteObj(d, m, mtllib.CStr());
		NkString detail, matieres;
		nk_int64 total6 = 0;
		const bool ok = VerifierMaquette(d, m, obj, detail, total6);
		MatieresDistinctes(m, matieres);
		// (avant le 23/12 : m.ouvertures == 7, 5 portes et 2 fenêtres au rez, les étages sans fenêtre.) Aujourd'hui :
		// rez 9 (5 portes, 4 fenêtres), r1 6 (2 baies, 4 fenêtres), r2 6 (2 portes, 4 fenêtres) = 21, toutes sur un mur ;
		// vitrées : rez 4 fenêtres + la coulissante + la baie = 6, r1 6, r2 4 = 16.
		Verdict(ok && total6 > 0 && m.ouvertures == 21 && m.vitrages == 16 && m.sansMur.Empty(), "maquette_maison",
				ok ? NkString("murs de chaque niveau = calcul ; ") + Entier(m.ouvertures) + " ouvertures percées = plan, par niveau dans l'OBJ (" +
						 ouverturesParNiveau + Entier(m.vitrages) + " vitrages) ; " +
						 Entier(static_cast<nk_int64>(m.boites.Size())) + " boîtes fermées ; façades sans rainure, aucun toit ouvert ; " + matieres
				   : NkString("écarts :") + detail);
		if (sortie && sortie[0]) {
			const bool e1 = EcrireTexte((NkString(sortie) + ".obj").CStr(), obj);
			const bool e2 = EcrireTexte((NkString(sortie) + "_vues.html").CStr(), NkPlanMaquetteVues(d, m));
			const bool e3 = EcrireTexte((NkString(sortie) + ".mtl").CStr(), NkPlanMaquetteMtl(m));
			Verdict(e1 && e2 && e3, "maquette_exemple_ecrite", NkString(sortie) + ".obj, .mtl et _vues.html");
		}
		// 3. (23/12) un niveau EN RETRAIT, inventé : le rez de 8 × 6 m, l'étage sur sa moitié ouest. Attendu : la moitié
		// est du rez a son toit (première version : plafond au dernier niveau seulement, le rez restait ouvert au ciel)
		const char *kGradins = "nkplan 1\n"
							   "titre \"Gradins (inventés)\"\n"
							   "etat \"ESQUISSE\"\n"
							   "date \"23/12/2026\"\n"
							   "terrain largeur 20 profondeur 20 rue 5 nord 0\n"
							   "murs ext 0.2 int 0.12\n"
							   "batiment b \"Les gradins\"\n"
							   "  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n"
							   "    piece bas sejour \"Bas\" rect 0 0 8 6\n"
							   "  niveau n1 \"Haut\" court \"Haut\" z 3 h 3\n"
							   "    piece haut chambre \"Haut\" rect 0 0 4 6\n";
		NkPlanDocument g;
		if (!LireTexte(kGradins, g, e)) {
			Verdict(false, "maquette_niveau_en_retrait", e.message);
			return;
		}
		NkPlanMaquette mg;
		NkPlanMaquetteConstruire(g, mg);
		NkString dg;
		nk_int64 tg = 0;
		const bool okG = VerifierMaquette(g, mg, NkPlanMaquetteObj(g, mg), dg, tg);
		Verdict(okG, "maquette_niveau_en_retrait",
				okG ? NkString("le rez en retrait a son toit là où l'étage ne pose rien ; murs = calcul ; maillage fermé") : NkString("écarts :") + dg);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 7. (23/12, lot 5) Les façades et les coupes, RELUES : les hauteurs écrites et dessinées = le plan et l'OBJ ;
	// les ouvertures d'une façade = celles du plan de ce côté, à leur place ; les pièces coupées = celles que le plan
	// de coupe traverse ; l'escalier dessiné marche par marche. Le banc ne lit pas le code des vues : il recalcule
	// le côté d'une ouverture en sondant les pièces de part et d'autre du mur, l'étendue du bâtiment dans l'OBJ, et
	// l'occultation par la règle du prototype (une pièce fermée du même niveau, devant, sur toute la largeur).
	// ---------------------------------------------------------------------------------------------------------------
	/// La valeur de l'attribut « nom » de l'élément qui contient la position « i » (de son « < » à son « > »).
	NkString AttributDe(const NkString &s, nk_size i, const char *nom) {
		nk_size a = i;
		while (a > 0 && s.CStr()[a] != '<')
			--a;
		const nk_size z = Chercher(s, ">", i);
		const NkString cle = NkString(" ") + nom + "=\"";
		const nk_size p = Chercher(s, cle.CStr(), a);
		if (p >= z)
			return NkString();
		const nk_size d = p + cle.Length();
		return NkString(s.CStr() + d, Chercher(s, "\"", d) - d);
	}
	/// Un nombre écrit (« 12.5 », « -3 ») en dix-millièmes ; une coordonnée de feuille (mm) en centièmes de mm.
	nk_int64 Lu4(const NkString &t) {
		nk_int64 v = 0;
		return NkPlanNombreLire(t.CStr(), v) ? v : -999999999;
	}
	nk_int64 LuCentiemes(const NkString &t) {
		return Lu4(t) / 100;
	}
	nk_int64 LuEntier(const NkString &t) {
		return Lu4(t) / 10000;
	}
	nk_int64 Ecart(nk_int64 a, nk_int64 b) {
		return a > b ? a - b : b - a;
	}
	/// L'arrondi au plus proche de la feuille (son contrat écrit : une longueur réelle x 10 / échelle, arrondie).
	nk_int64 DivArrBanc(nk_int64 a, nk_int64 b) {
		return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b);
	}
	/// L'étendue des sommets de l'OBJ dont l'objet commence par « prefixe » : x, y du plan et hauteur (demi-unités).
	struct EtendueObj {
		nk_int64 x0 = 0, x1 = 0, y0 = 0, y1 = 0, z0 = 0, z1 = 0;
		bool vide = true;
	};
	EtendueObj EtendueDansObj(const ObjLu &o, const NkString &prefixe) {
		EtendueObj e;
		for (nk_size t = 0; t < o.objetFace.Size(); ++t) {
			if (o.objetFace[t] < 0 || Chercher(o.noms[static_cast<nk_size>(o.objetFace[t])], prefixe.CStr(), 0) != 0)
				continue;
			for (nk_size c = 0; c < 3; ++c) {
				const nk_size v = static_cast<nk_size>(o.f[3 * t + c]);
				const nk_int64 x = o.v[3 * v], z = o.v[3 * v + 1], y = -o.v[3 * v + 2]; // OBJ : x, hauteur, -y
				if (e.vide) {
					e.x0 = e.x1 = x, e.y0 = e.y1 = y, e.z0 = e.z1 = z;
					e.vide = false;
				}
				e.x0 = x < e.x0 ? x : e.x0, e.x1 = x > e.x1 ? x : e.x1;
				e.y0 = y < e.y0 ? y : e.y0, e.y1 = y > e.y1 ? y : e.y1;
				e.z0 = z < e.z0 ? z : e.z0, e.z1 = z > e.z1 ? z : e.z1;
			}
		}
		return e;
	}
	/// La pièce qui contient (x, y) strictement, -1 sinon (le banc a la sienne : il ne lit pas celle du dessin).
	nk_int32 PieceEn(const NkPlanNiveau &n, nk_int64 x, nk_int64 y) {
		for (nk_size i = 0; i < n.pieces.Size(); ++i)
			for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
				const NkPlanRect &r = n.pieces[i].rects[k];
				if (r.x0 < x && x < r.x1 && r.y0 < y && y < r.y1)
					return static_cast<nk_int32>(i);
			}
		return -1;
	}
	/// Vrai si un triangle de l'OBJ posé tout entier devant « seuil » (la profondeur de la vue depuis « face ») couvre
	/// le point (pu, pz) de la vue. Les triangles vus par la tranche (aire projetée nulle) ne couvrent rien.
	bool CouvertDansObj(const ObjLu &o, const EtendueObj &e, const NkString &face, nk_int64 seuil, nk_int64 pu, nk_int64 pz) {
		const int f = face == "-y" ? 0 : face == "+y" ? 1 : face == "+x" ? 2 : 3;
		for (nk_size t = 0; t < o.objetFace.Size(); ++t) {
			nk_int64 u[3], z[3];
			bool devant = true;
			for (nk_size c = 0; c < 3 && devant; ++c) {
				const nk_size v = static_cast<nk_size>(o.f[3 * t + c]);
				const nk_int64 x = o.v[3 * v], y = -o.v[3 * v + 2];
				z[c] = o.v[3 * v + 1];
				const nk_int64 p = f == 0 ? y : f == 1 ? -y : f == 2 ? -x : x;
				u[c] = f == 0 ? x - e.x0 : f == 1 ? e.x1 - x : f == 2 ? y - e.y0 : e.y1 - y;
				devant = p <= seuil;
			}
			if (!devant)
				continue;
			const nk_int64 aire = (u[1] - u[0]) * (z[2] - z[0]) - (z[1] - z[0]) * (u[2] - u[0]);
			if (aire == 0)
				continue;
			nk_int64 s[3];
			for (int c = 0; c < 3; ++c) {
				const int d2 = (c + 1) % 3;
				s[c] = (u[d2] - u[c]) * (pz - z[c]) - (z[d2] - z[c]) * (pu - u[c]);
			}
			if ((s[0] >= 0 && s[1] >= 0 && s[2] >= 0) || (s[0] <= 0 && s[1] <= 0 && s[2] <= 0))
				return true;
		}
		return false;
	}
	/// Une ouverture attendue sur une façade, d'après le plan seul.
	struct OuvertureAttendue {
		NkString id, face;
		nk_int64 u0 = 0, u1 = 0, z0 = 0, z1 = 0;
		bool cachee = false;	  ///< aucun de ses 9 points n'est vu : chacun tombe sur un triangle de l'OBJ posé devant son mur
		bool cacheeProto = false; ///< la règle du prototype : une pièce fermée du même niveau devant, sur toute la largeur
		bool vue = false;		  ///< retrouvée sur la feuille
	};
	void OuverturesAttendues(const NkPlanDocument &d, const NkPlanBatiment &b, const ObjLu &obj, const EtendueObj &e,
							 NkVector<OuvertureAttendue> &A) {
		A.Clear();
		for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
			const NkPlanNiveau &n = b.niveaux[in];
			auto exterieur = [&](nk_int32 p) {
				return p < 0 || NkPlanTypeOuvert(d, n.pieces[static_cast<nk_size>(p)].type);
			};
			auto poser = [&](const NkString &nom, NkPlanSens s, nk_int64 pos, nk_int64 centre, nk_int64 largeur, nk_int64 bas, nk_int64 haut) {
				// sonder 0,30 m de part et d'autre du mur, au milieu de l'ouverture
				const nk_int32 avant = s == NkPlanSens::NK_H ? PieceEn(n, centre, pos - 3000) : PieceEn(n, pos - 3000, centre);
				const nk_int32 apres = s == NkPlanSens::NK_H ? PieceEn(n, centre, pos + 3000) : PieceEn(n, pos + 3000, centre);
				if (exterieur(avant) == exterieur(apres))
					return;
				const bool dehorsAvant = exterieur(avant); // on regarde depuis le côté extérieur
				OuvertureAttendue a;
				a.id = n.id + "/" + nom;
				a.face = s == NkPlanSens::NK_H ? (dehorsAvant ? "-y" : "+y") : (dehorsAvant ? "-x" : "+x");
				const nk_int64 g = 2 * centre - largeur, h = 2 * centre + largeur; // demi-unités le long du mur
				if (a.face == "-y")
					a.u0 = g - e.x0, a.u1 = h - e.x0;
				else if (a.face == "+y")
					a.u0 = e.x1 - h, a.u1 = e.x1 - g;
				else if (a.face == "+x")
					a.u0 = g - e.y0, a.u1 = h - e.y0;
				else
					a.u0 = e.y1 - h, a.u1 = e.y1 - g;
				const nk_int64 plafond = n.h - NK_PLAN_DALLE;
				a.z0 = 2 * (n.z + bas);
				a.z1 = 2 * (n.z + (haut < plafond ? haut : plafond));
				// la règle du prototype : une pièce fermée du même niveau, devant le mur, sur toute la largeur
				for (nk_size i = 0; i < n.pieces.Size() && !a.cacheeProto; ++i) {
					if (exterieur(static_cast<nk_int32>(i)))
						continue;
					for (nk_size k = 0; k < n.pieces[i].rects.Size() && !a.cacheeProto; ++k) {
						const NkPlanRect &r = n.pieces[i].rects[k];
						const nk_int64 c0 = centre - largeur / 2, c1 = centre + largeur / 2;
						if (s == NkPlanSens::NK_H)
							a.cacheeProto = r.x0 <= c0 && c1 <= r.x1 && (dehorsAvant ? r.y1 < pos : r.y0 > pos);
						else
							a.cacheeProto = r.y0 <= c0 && c1 <= r.y1 && (dehorsAvant ? r.x1 < pos : r.x0 > pos);
					}
				}
				// la vérité géométrique : les triangles de l'OBJ posés devant le nu extérieur du mur (la ligne du mur
				// moins la demi-épaisseur ext, en demi-unités), aux 9 points de l'ouverture
				const nk_int64 ligne = a.face == "-y" || a.face == "-x" ? 2 * pos : -2 * pos;
				a.cachee = true;
				for (int i = 0; i < 3 && a.cachee; ++i)
					for (int j = 0; j < 3 && a.cachee; ++j)
						a.cachee = CouvertDansObj(obj, e, a.face, ligne - d.murExt, a.u0 + (a.u1 - a.u0) * (2 * i + 1) / 6,
												  a.z0 + (a.z1 - a.z0) * (2 * j + 1) / 6);
				A.PushBack(a);
			};
			for (nk_size k = 0; k < n.portes.Size(); ++k) {
				const NkPlanPorte &p = n.portes[k];
				poser(NkString("porte_") + p.type + "_" + Entier(static_cast<nk_int64>(k + 1)), p.sens, p.pos, p.centre, p.largeur, 0,
					  NK_PLAN_PORTE_HAUTEUR);
			}
			for (nk_size k = 0; k < n.fenetres.Size(); ++k) {
				const NkPlanFenetre &w = n.fenetres[k];
				poser(NkString("fenetre_") + Entier(static_cast<nk_int64>(k + 1)), w.sens, w.pos, w.centre, w.largeur, w.allege,
					  w.allege + w.hauteur);
			}
		}
	}
	/// Les cotes de niveau d'une vue (entre « deb » et « fin ») : chaque altitude écrite = le plan, à sa place.
	void VerifierCotes(const NkString &s, nk_size deb, nk_size fin, const NkPlanBatiment &b, const EtendueObj &e, nk_int64 ech,
					   nk_int64 oy, const NkString &vue, NkString &detail, bool &ok) {
		nk_size vues = 0;
		for (nk_size i = Chercher(s, "data-hauteur=\"", deb); i < fin; i = Chercher(s, "data-hauteur=\"", i + 1)) {
			const NkString id = AttributDe(s, i, "data-niveau");
			const nk_int64 z = Lu4(AttributDe(s, i, "data-hauteur")), y = LuCentiemes(AttributDe(s, i, "y1"));
			bool connu = false;
			for (nk_size in = 0; in < b.niveaux.Size(); ++in)
				if (b.niveaux[in].id == id) {
					connu = true;
					const nk_int64 attendu = oy - DivArrBanc(2 * b.niveaux[in].z * 10, 2 * ech);
					if (z != b.niveaux[in].z || Ecart(y, attendu) > 1) {
						ok = false;
						detail += NkString(" ") + vue + " : niveau " + id + " écrit " + NkPlanNombreTexte(z) + " m au lieu de " +
								  NkPlanNombreTexte(b.niveaux[in].z) + " (trait à " + Entier(y) + " au lieu de " + Entier(attendu) + ") ;";
					}
				}
			ok = ok && connu;
			++vues;
		}
		if (vues != b.niveaux.Size()) {
			ok = false;
			detail += NkString(" ") + vue + " : " + Entier(static_cast<nk_int64>(vues)) + " cotes de niveau pour " +
					  Entier(static_cast<nk_int64>(b.niveaux.Size())) + " niveaux ;";
		}
		const nk_size j = Chercher(s, "data-sommet=\"", deb);
		const nk_int64 sommet = j < fin ? Lu4(AttributDe(s, j, "data-sommet")) : -1;
		if (sommet != e.z1 / 2 || Ecart(LuCentiemes(AttributDe(s, j, "y1")), oy - DivArrBanc(e.z1 * 10, 2 * ech)) > 1) {
			ok = false;
			detail += NkString(" ") + vue + " : sommet " + NkPlanNombreTexte(sommet) + " m, l'OBJ dit " + NkPlanNombreTexte(e.z1 / 2) + " ;";
		}
	}
	/// Relit les façades et les coupes de chaque bâtiment ; « releve » : ce qui a été vu.
	bool VerifierVues(const NkPlanDocument &d, const NkPlanMaquette &m, const NkString &obj, NkString &detail, NkString &releve) {
		ObjLu o;
		NkString err;
		detail = releve = NkString();
		if (!LireObjTexte(obj, o, err)) {
			detail = NkString(" OBJ illisible : ") + err;
			return false;
		}
		bool ok = true;
		nk_int64 vues = 0, cachees = 0, pieces = 0, escaliers = 0, horsProto = 0;
		for (nk_size ib = 0; ib < d.batiments.Size(); ++ib) {
			const NkPlanBatiment &b = d.batiments[ib];
			const EtendueObj e = EtendueDansObj(o, b.id + "_");
			// --- les façades
			const NkString f = NkPlanSvgFacades(d, m, ib, 1, 1);
			const nk_int64 ech = LuEntier(AttributDe(f, Chercher(f, "data-echelle=\"", 0), "data-echelle"));
			NkVector<OuvertureAttendue> A;
			OuverturesAttendues(d, b, o, e, A);
			nk_int32 faces = 0;
			for (nk_size g = Chercher(f, "<g data-face=\"", 0); g < f.Length(); g = Chercher(f, "<g data-face=\"", g + 1)) {
				++faces;
				const nk_size fin = Chercher(f, "<g data-face=\"", g + 1);
				const NkString face = AttributDe(f, g, "data-face"), vue = NkString("façade ") + face;
				const nk_int64 ox = LuCentiemes(AttributDe(f, g, "data-ox")), oy = LuCentiemes(AttributDe(f, g, "data-oy"));
				const nk_int64 longueur = face == "-y" || face == "+y" ? e.x1 - e.x0 : e.y1 - e.y0;
				// la silhouette : ses bords = l'étendue du bâtiment dans l'OBJ, à l'échelle
				const nk_size s0 = Chercher(f, "data-silhouette=\"", g), s1 = Chercher(f, "</g>", s0);
				nk_int64 xa = 0, xb = 0, ya = 0, yb = 0;
				bool premier = true;
				for (nk_size i = Chercher(f, "<rect ", s0); i < s1; i = Chercher(f, "<rect ", i + 1)) {
					const nk_int64 x = LuCentiemes(AttributDe(f, i, "x")), y = LuCentiemes(AttributDe(f, i, "y"));
					const nk_int64 w = LuCentiemes(AttributDe(f, i, "width")), h = LuCentiemes(AttributDe(f, i, "height"));
					xa = premier || x < xa ? x : xa, xb = premier || x + w > xb ? x + w : xb;
					ya = premier || y < ya ? y : ya, yb = premier || y + h > yb ? y + h : yb;
					premier = false;
				}
				// (FORMES-4) les solides (coques, voûtes, sphères, coupoles, tours) entrent dans la silhouette en polygones :
				// le premier essai ne lisait que les rectangles des boîtes, et un plan à formes rougissait à tort
				for (nk_size i = Chercher(f, "<polygon ", s0); i < s1; i = Chercher(f, "<polygon ", i + 1)) {
					NkVector<double> pts;
					if (!PointsDe(AttributDe(f, i + 1, "points"), pts))
						continue;
					for (nk_size k = 0; k + 1 < pts.Size(); k += 2) {
						const nk_int64 x = static_cast<nk_int64>(pts[k] * 100.0 + (pts[k] < 0.0 ? -0.5 : 0.5));
						const nk_int64 y = static_cast<nk_int64>(pts[k + 1] * 100.0 + (pts[k + 1] < 0.0 ? -0.5 : 0.5));
						xa = premier || x < xa ? x : xa, xb = premier || x > xb ? x : xb;
						ya = premier || y < ya ? y : ya, yb = premier || y > yb ? y : yb;
						premier = false;
					}
				}
				const nk_int64 exa = ox, exb = ox + DivArrBanc(longueur * 10, 2 * ech);
				const nk_int64 eya = oy - DivArrBanc(e.z1 * 10, 2 * ech), eyb = oy - DivArrBanc(e.z0 * 10, 2 * ech);
				if (premier || Ecart(xa, exa) > 1 || Ecart(xb, exb) > 1 || Ecart(ya, eya) > 1 || Ecart(yb, eyb) > 1) {
					ok = false;
					detail += NkString(" ") + vue + " : silhouette " + Entier(xa) + ".." + Entier(xb) + " x " + Entier(ya) + ".." + Entier(yb) +
							  " au lieu de " + Entier(exa) + ".." + Entier(exb) + " x " + Entier(eya) + ".." + Entier(eyb) + " ;";
				}
				VerifierCotes(f, g, fin, b, e, ech, oy, vue, detail, ok);
				// les ouvertures dessinées de ce côté
				for (nk_size i = Chercher(f, "data-ouverture=\"", g); i < fin; i = Chercher(f, "data-ouverture=\"", i + 1)) {
					const NkString id = AttributDe(f, i, "data-ouverture");
					const nk_int64 u0 = LuEntier(AttributDe(f, i, "data-u0")), u1 = LuEntier(AttributDe(f, i, "data-u1"));
					const nk_int64 z0 = LuEntier(AttributDe(f, i, "data-z0")), z1 = LuEntier(AttributDe(f, i, "data-z1"));
					const bool cachee = !AttributDe(f, i, "data-cachee").Empty();
					const nk_int64 x = LuCentiemes(AttributDe(f, i, "x")), y = LuCentiemes(AttributDe(f, i, "y"));
					OuvertureAttendue *a = nullptr;
					for (nk_size k = 0; k < A.Size() && !a; ++k)
						if (A[k].id == id && A[k].face == face && !A[k].vue)
							a = &A[k];
					if (!a) {
						ok = false;
						detail += NkString(" ") + vue + " : " + id + " dessinée, le plan ne la met pas de ce côté ;";
						continue;
					}
					a->vue = true;
					const bool place = u0 == a->u0 && u1 == a->u1 && z0 == a->z0 && z1 == a->z1 && Ecart(x, ox + DivArrBanc(u0 * 10, 2 * ech)) <= 1 &&
									   Ecart(y, oy - DivArrBanc(z1 * 10, 2 * ech)) <= 1;
					if (!place || cachee != a->cachee) {
						ok = false;
						detail += NkString(" ") + vue + " : " + id + (place ? NkString() : NkString(" à u ") + Entier(u0) + ".." + Entier(u1) + ", z " + Entier(z0) + ".." + Entier(z1) +
																						   " au lieu de " + Entier(a->u0) + ".." + Entier(a->u1) + ", " + Entier(a->z0) + ".." + Entier(a->z1)) +
								  (cachee != a->cachee ? NkString(cachee ? " dite cachée" : " dite visible") + ", l'OBJ dit le contraire" : NkString()) + " ;";
					}
					cachees += cachee ? 1 : 0;
					vues += cachee ? 0 : 1;
					horsProto += a->cachee != a->cacheeProto ? 1 : 0; // l'écart chiffré à la règle du prototype
				}
			}
			for (nk_size k = 0; k < A.Size(); ++k)
				if (!A[k].vue) {
					ok = false;
					detail += NkString(" ") + A[k].id + " (côté " + A[k].face + ") manque sur les façades ;";
				}
			if (faces != 4) {
				ok = false;
				detail += NkString(" ") + b.id + " : " + Entier(faces) + " façades ;";
			}
			// --- les coupes
			const NkString c = NkPlanSvgCoupes(d, m, ib, 1, 1);
			const nk_int64 echC = LuEntier(AttributDe(c, Chercher(c, "data-echelle=\"", 0), "data-echelle"));
			nk_int32 coupes = 0;
			for (nk_size g = Chercher(c, "<g data-coupe=\"", 0); g < c.Length(); g = Chercher(c, "<g data-coupe=\"", g + 1)) {
				++coupes;
				const nk_size fin = Chercher(c, "<g data-coupe=\"", g + 1);
				const bool coupeA = AttributDe(c, g, "data-coupe") == "A";
				const NkString vue = NkString("coupe ") + (coupeA ? "A" : "B");
				const nk_int64 plan = Lu4(AttributDe(c, g, "data-plan")), ox = LuCentiemes(AttributDe(c, g, "data-ox")),
							   oy = LuCentiemes(AttributDe(c, g, "data-oy"));
				VerifierCotes(c, g, fin, b, e, echC, oy, vue, detail, ok);
				// les pièces attendues : chaque rectangle que le plan traverse
				NkVector<NkString> attendues;
				NkVector<nk_int64> bornes; // u0, u1, z0, z1
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					for (nk_size i = 0; i < n.pieces.Size(); ++i)
						for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
							const NkPlanRect &r = n.pieces[i].rects[k];
							if (coupeA ? !(r.x0 < plan && plan < r.x1) : !(r.y0 < plan && plan < r.y1))
								continue;
							attendues.PushBack(n.id + "/" + n.pieces[i].id);
							bornes.PushBack(coupeA ? 2 * r.y0 - e.y0 : 2 * r.x0 - e.x0);
							bornes.PushBack(coupeA ? 2 * r.y1 - e.y0 : 2 * r.x1 - e.x0);
							bornes.PushBack(2 * n.z);
							bornes.PushBack(2 * (n.z + n.h - NK_PLAN_DALLE));
						}
				}
				NkVector<nk_int32> prise;
				prise.Resize(attendues.Size());
				for (nk_size k = 0; k < prise.Size(); ++k)
					prise[k] = 0;
				for (nk_size i = Chercher(c, "data-piece=\"", g); i < fin; i = Chercher(c, "data-piece=\"", i + 1)) {
					const NkString id = AttributDe(c, i, "data-piece");
					const nk_int64 u0 = LuEntier(AttributDe(c, i, "data-u0")), u1 = LuEntier(AttributDe(c, i, "data-u1"));
					const nk_int64 z0 = LuEntier(AttributDe(c, i, "data-z0")), z1 = LuEntier(AttributDe(c, i, "data-z1"));
					const nk_int64 x = LuCentiemes(AttributDe(c, i, "x")), y = LuCentiemes(AttributDe(c, i, "y"));
					bool trouve = false;
					for (nk_size k = 0; k < attendues.Size() && !trouve; ++k)
						if (!prise[k] && attendues[k] == id && bornes[4 * k] == u0 && bornes[4 * k + 1] == u1 && bornes[4 * k + 2] == z0 &&
							bornes[4 * k + 3] == z1 && Ecart(x, ox + DivArrBanc(u0 * 10, 2 * echC)) <= 1 &&
							Ecart(y, oy - DivArrBanc(z1 * 10, 2 * echC)) <= 1)
							prise[k] = 1, trouve = true;
					if (!trouve) {
						ok = false;
						detail += NkString(" ") + vue + " : " + id + " dessinée à u " + Entier(u0) + ".." + Entier(u1) + ", z " + Entier(z0) + ".." +
								  Entier(z1) + ", le plan ne la coupe pas là ;";
					}
					++pieces;
				}
				for (nk_size k = 0; k < attendues.Size(); ++k)
					if (!prise[k]) {
						ok = false;
						detail += NkString(" ") + vue + " : " + attendues[k] + " traversée par le plan, absente de la coupe ;";
					}
				// l'escalier : 2 x marches + 1 points, du sol de son niveau au suivant, sur toute sa longueur
				for (nk_size i = Chercher(c, "data-escalier=\"", g); i < fin; i = Chercher(c, "data-escalier=\"", i + 1)) {
					const NkString id = AttributDe(c, i, "data-escalier");
					const nk_int64 marches = LuEntier(AttributDe(c, i, "data-marches"));
					const NkString pts = AttributDe(c, i, "points");
					NkVector<nk_int64> v; // x, y, x, y...
					NkString nb;
					for (nk_size k = 0; k <= pts.Length(); ++k) {
						const char ch = k < pts.Length() ? pts.CStr()[k] : ' ';
						if (ch == ',' || ch == ' ') {
							if (!nb.Empty())
								v.PushBack(LuCentiemes(nb));
							nb = NkString();
						} else
							nb.Append(ch);
					}
					bool bon = false;
					for (nk_size in = 0; in < b.niveaux.Size() && !bon; ++in) {
						const NkPlanNiveau &n = b.niveaux[in];
						for (nk_size p = 0; p < n.pieces.Size() && !bon; ++p) {
							const NkPlanPiece &q = n.pieces[p];
							if (!(n.id + "/" + q.id == id) || q.rects.Empty())
								continue;
							const NkPlanRect &r = q.rects[0];
							const nk_int64 attenduesM = (n.h + 1799) / 1800 > 8 ? (n.h + 1799) / 1800 : 8;
							const nk_int64 la = coupeA ? 2 * r.y0 - e.y0 : 2 * r.x0 - e.x0, lb = coupeA ? 2 * r.y1 - e.y0 : 2 * r.x1 - e.x0;
							const bool croissant = q.monte == "+x" || q.monte == "+y";
							const nk_int64 xd = ox + DivArrBanc((croissant ? la : lb) * 10, 2 * echC), xf = ox + DivArrBanc((croissant ? lb : la) * 10, 2 * echC);
							const nk_size np = v.Size() / 2;
							bon = marches == attenduesM && np == static_cast<nk_size>(2 * attenduesM + 1) && Ecart(v[0], xd) <= 1 &&
								  Ecart(v[1], oy - DivArrBanc(2 * n.z * 10, 2 * echC)) <= 1 && Ecart(v[2 * np - 2], xf) <= 1 &&
								  Ecart(v[2 * np - 1], oy - DivArrBanc(2 * (n.z + n.h) * 10, 2 * echC)) <= 1;
						}
					}
					if (!bon) {
						ok = false;
						detail += NkString(" ") + vue + " : l'escalier " + id + " (" + Entier(marches) + " marches, " +
								  Entier(static_cast<nk_int64>(v.Size() / 2)) + " points) ne va pas de son sol au niveau suivant ;";
					}
					++escaliers;
				}
			}
			if (coupes != 2) {
				ok = false;
				detail += NkString(" ") + b.id + " : " + Entier(coupes) + " coupes ;";
			}
		}
		releve = Entier(vues) + " ouvertures vues et " + Entier(cachees) + " cachées sur les façades (" + Entier(horsProto) +
				 " jugées autrement par la règle du prototype), " + Entier(pieces) + " pièces coupées, " + Entier(escaliers) +
				 " escaliers marche par marche";
		return ok;
	}

	/// Une cour et un escalier, INVENTÉS : deux fenêtres cachées par une aile posée devant, un escalier qui monte
	/// dans le plan de la coupe A.
	const char *kCour = "nkplan 2\n"
						"titre \"Cour et escalier (inventés)\"\n"
						"etat \"ESQUISSE\"\n"
						"murs ext 0.2 int 0.12\n"
						"batiment cour \"La cour\"\n"
						"  niveau rdc \"Rez-de-chaussée\" court \"Rez\" z 0 h 3\n"
						"    piece a sejour \"Aile sud\" rect 0 0 10 3\n"
						"    piece b chambre \"Aile ouest\" rect 0 3 3 7\n"
						"    piece esc escalier \"Escalier\" rect 0 7 3 10 monte +y\n"
						"    piece c chambre \"Aile est\" rect 7 3 10 10\n"
						"    porte battant entre a dehors mur h pos 0 centre 5 largeur 1 vers a charniere min\n"
						"    porte battant entre a b mur h pos 3 centre 1.5 largeur 0.9 vers b charniere min\n"
						"    porte battant entre b esc mur h pos 7 centre 1.5 largeur 0.9 vers b charniere min\n"
						"    fenetre b mur v pos 3 centre 5 largeur 1 allege 1 hauteur 1.2 vers dehors\n"
						"    fenetre c mur v pos 7 centre 8.5 largeur 1 allege 1 hauteur 1.2 vers dehors\n"
						"    fenetre c mur v pos 10 centre 6 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
						"  niveau r1 \"Étage\" court \"Étage\" z 3 h 3\n"
						"    piece a1 chambre \"Chambre sud\" rect 0 0 10 3\n"
						"    piece b1 chambre \"Chambre ouest\" rect 0 3 3 10\n"
						"    piece c1 chambre \"Chambre est\" rect 7 3 10 10\n"
						"    fenetre a1 mur h pos 0 centre 5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
						"    fenetre b1 mur v pos 3 centre 5 largeur 1 allege 1 hauteur 1.2 vers dehors\n";

	void BancVues() {
		NkPlanErreur e;
		// 1. la maison inventée : ses quatre façades et ses deux coupes
		NkPlanDocument d;
		if (!LireTexte(kMaison, d, e)) {
			Verdict(false, "vues_maison", e.message);
			return;
		}
		NkPlanMaquette m;
		NkPlanMaquetteConstruire(d, m);
		NkString detail, releve;
		const bool ok = VerifierVues(d, m, NkPlanMaquetteObj(d, m), detail, releve);
		Verdict(ok, "vues_maison",
				ok ? NkString("façades et coupes relues : hauteurs = plan et OBJ, ouvertures de chaque côté = plan, à leur place ; ") + releve
				   : NkString("écarts :") + detail);
		// 2. la cour : l'occultation et l'escalier
		NkPlanDocument c;
		if (!LireTexte(kCour, c, e)) {
			Verdict(false, "vues_cour_et_escalier", e.message);
			return;
		}
		NkPlanMaquette mc;
		NkPlanMaquetteConstruire(c, mc);
		const bool okC = VerifierVues(c, mc, NkPlanMaquetteObj(c, mc), detail, releve);
		const bool voit = Chercher(releve, " 3 cachées", 0) < releve.Length() && Chercher(releve, " 1 escaliers", 0) < releve.Length();
		Verdict(okC && voit, "vues_cour_et_escalier",
				okC ? releve + (voit ? NkString(" : les fenêtres derrière l'aile est et l'escalier sont vus") : NkString(" : ATTENDU 3 cachées et 1 escalier"))
					: NkString("écarts :") + detail);
		const char *sortie = env::GetEnvVar("NK_PLAN_VUES_EXEMPLE"); // base : <base>_maison.html et <base>_cour.html
		if (sortie && sortie[0]) {
			const bool e1 = EcrireTexte((NkString(sortie) + "_maison.html").CStr(), NkPlanHtmlDossier(d));
			const bool e2 = EcrireTexte((NkString(sortie) + "_cour.html").CStr(), NkPlanHtmlDossier(c));
			// le plan lui-même, pour le harnais qui chiffre l'écart au prototype Python (outils de nkplan-1)
			const bool e3 = EcrireTexte((NkString(sortie) + "_maison.nkplan").CStr(), NkPlanEcrire(d));
			Verdict(e1 && e2 && e3, "vues_exemple_ecrit", NkString(sortie) + "_maison.html, _cour.html et _maison.nkplan");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 8. (23/12, version 3) LES FORMES. Demande de Rodolf : « des formes pas seulement rectangulaires [...] on doit le
	// rendre complet ». Une maison INVENTÉE (rien d'un plan réel) : une tour ronde de trois niveaux, ses deux escaliers
	// tournants (l'un horaire, l'autre trigonométrique), sa porte et ses fenêtres dans le mur courbe, sa coupole ; la
	// maison, son toit à quatre pans et son escalier droit ; un kiosque octogonal, deux colonnes, un mur en arc percé, un
	// garage et son toit à deux pans. Chaque forme est MESURÉE sur l'OBJ relu et sur les feuilles relues, contre les
	// formules de la géométrie calculées ICI (π r², (2/3) π (R³ - r³), demi-portée × tangente de la pente, polygone
	// rentré : A - P d + d² Σ tan(φ/2)...), avec une racine et un sinus propres au banc : aucun code commun avec le module.
	// Les tolérances : 1 % pour ce que le module découpe en 48 segments par tour (il reste 0,3 % sous le cercle), 3 %
	// pour la coupole (48 x 12 cellules), 0,2 % pour ce qui est exact aux arrondis près (polygones, toits).
	// ---------------------------------------------------------------------------------------------------------------
	const char *kFormes = "nkplan 3\n"
						  "titre \"Maison des formes (inventée)\"\n"
						  "etat \"ESQUISSE\"\n"
						  "date \"23/12/2026\"\n"
						  "terrain largeur 40 profondeur 32 rue 6 nord 0\n"
						  "murs ext 0.2 int 0.12\n"
						  "ouverts porche loggia terrasse vide galerie\n"
						  "batiment maison \"La maison et sa tour\"\n"
						  "  niveau rdc \"Rez-de-chaussée\" court \"Rez\" z 0 h 3\n"
						  "    piece sejour sejour \"Séjour\" rect 6 8 14 15\n"
						  "    piece ch chambre \"Chambre\" rect 14 8 18 12\n"
						  "    piece esc escalier \"Escalier\" rect 14 12 18 15 monte +x\n"
						  // (FORMES-2) un rangement sous la terrasse de l'étage : ni acrotère (la terrasse le couvre) ni garde-corps
						  "    piece rang magasin \"Rangement\" rect 6 15 12 17\n"
						  "    porte battant entre sejour dehors mur h pos 8 centre 10 largeur 1 vers sejour charniere min\n"
						  "    porte battant entre sejour ch mur v pos 14 centre 10 largeur 0.9 vers ch charniere min\n"
						  "    porte battant entre sejour esc mur v pos 14 centre 13.5 largeur 0.9 vers sejour charniere max\n"
						  "    porte battant entre sejour rang mur h pos 15 centre 9 largeur 0.9 vers rang charniere min\n"
						  "    fenetre sejour mur h pos 8 centre 7.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
						  "    fenetre sejour mur v pos 6 centre 11.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
						  "    fenetre ch mur v pos 18 centre 10 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
						  "    forme tour0 salle circ \"Tour\" cercle 22 11.5 2.5\n"
						  "    forme vis0 escalier tournant 22 11.5 0.15 1.4 depart 260 tour -360 marches 17\n"
						  "    ouverture porte battant sur tour0 angle 270 largeur 0.9 vers dehors nom \"porte de la tour\"\n"
						  "    ouverture fenetre sur tour0 angle 0 largeur 0.8 allege 1 hauteur 1.2 vers dehors\n"
						  "  niveau r1 \"Étage\" court \"Étage\" z 3 h 2.8\n"
						  "    piece bur bureau \"Bureau\" rect 6 8 14 15\n"
						  "    piece ch2 chambre \"Chambre 2\" rect 14 8 18 12\n"
						  "    piece pal circ \"Palier\" rect 14 12 18 15\n"
						  // (FORMES-2) une terrasse à 3 m du sol : un garde-corps sur ses trois bords libres (10 m)
						  "    piece ter terrasse \"Terrasse\" rect 6 15 12 17\n"
						  "    porte battant entre bur pal mur v pos 14 centre 13.5 largeur 0.9 vers bur charniere min\n"
						  "    porte battant entre ch2 pal mur h pos 12 centre 16 largeur 0.9 vers ch2 charniere min\n"
						  "    porte coulissante entre bur ter mur h pos 15 centre 9 largeur 1.6 vers ter\n"
						  "    fenetre bur mur h pos 8 centre 10 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
						  "    fenetre bur mur v pos 6 centre 11.5 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
						  "    fenetre ch2 mur v pos 18 centre 10 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
						  "    forme toit1 toit quatre_pans 6 8 18 15 pente 30 debord 0.4\n"
						  "    forme tour1 salle bureau \"Tour, étage\" cercle 22 11.5 2.5\n"
						  "    forme vis1 escalier tournant 22 11.5 0.15 1.4 depart 260 tour 300 marches 16\n"
						  "    ouverture fenetre sur tour1 angle 0 largeur 0.8 allege 1 hauteur 1.2 vers dehors\n"
						  "    ouverture fenetre sur tour1 angle 180 largeur 0.8 allege 1 hauteur 1.2 vers dehors\n"
						  "  niveau r2 \"Belvédère\" court \"Belv.\" z 5.8 h 2.8\n"
						  "    forme tour2 salle sejour \"Belvédère\" cercle 22 11.5 2.5\n"
						  "    forme dome coupole 22 11.5 2.6 ep 0.15\n"
						  "    ouverture fenetre sur tour2 angle 45 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
						  "    ouverture fenetre sur tour2 angle 135 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
						  "    ouverture fenetre sur tour2 angle 225 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
						  "    ouverture fenetre sur tour2 angle 315 largeur 1 allege 0.6 hauteur 1.6 vers dehors\n"
						  "batiment annexe \"Le kiosque et le garage\"\n"
						  "  niveau jar \"Jardin\" court \"Jardin\" z 0 h 3\n"
						  "    piece gar garage \"Garage\" rect 28 18 34 22\n"
						  // (FORMES-2) un cellier couvert d'une voûte en berceau, une salle sphérique percée
						  "    piece cel magasin \"Cellier\" rect 28 24 34 28\n"
						  // (FORMES-2) un local technique à toit plat : un acrotère sur ses quatre bords (16 m)
						  "    piece loc tech \"Local\" rect 35 18 39 22\n"
						  "    porte battant entre gar dehors mur h pos 18 centre 31 largeur 2.4 vers gar charniere min\n"
						  "    porte battant entre cel dehors mur h pos 24 centre 31 largeur 0.9 vers cel charniere min\n"
						  "    porte battant entre loc dehors mur v pos 35 centre 20 largeur 0.9 vers loc charniere min\n"
						  "    forme toitg toit deux_pans 28 18 34 22 pente 35 faitage y debord 0.3\n"
						  "    forme voute1 toit voute 28 24 34 28 faitage x debord 0.3\n"
						  "    forme bulle salle sejour \"Bulle\" sphere 33 8 3\n"
						  "    forme kiosque salle sejour \"Kiosque\" poly 6.5 19 9.5 19 11.5 21 11.5 24 9.5 26 6.5 26 4.5 24 4.5 21\n"
						  "    forme c1 colonne 6.5 17.6 0.15\n"
						  "    forme c2 colonne 9.5 17.6 0.15\n"
						  "    forme exedre mur arc 20 22 4 200 340 ep 0.25\n"
						  "    ouverture porte battant sur exedre angle 270 largeur 1 vers dehors\n"
						  "    ouverture fenetre sur exedre angle 230 largeur 1.2 allege 0.8 hauteur 1.2 vers dehors\n"
						  // (FORMES-2) le kiosque percé : une porte au sud (côté 1), une fenêtre à l'est (côté 3), une sur un pan
						  // coupé (côté 4, de 2,83 m)
						  "    ouverture porte battant sur kiosque cote 1 centre 1.5 largeur 0.9 vers dehors\n"
						  "    ouverture fenetre sur kiosque cote 3 centre 1.5 largeur 1.2 allege 0.9 hauteur 1.2 vers dehors\n"
						  "    ouverture fenetre sur kiosque cote 4 centre 1.4142 largeur 0.8 allege 0.9 hauteur 1.2 vers dehors\n"
						  "    ouverture porte battant sur bulle angle 270 largeur 0.9 vers dehors\n"
						  "    ouverture fenetre sur bulle angle 90 largeur 0.8 allege 0.6 hauteur 0.8 vers dehors\n";

	const double kPiB = 3.14159265358979323846;
	/// La racine carrée du banc (Newton, par au-dessus : la suite décroît jusqu'à la racine).
	double RacineB(double x) {
		if (x <= 0.0)
			return 0.0;
		double r = x > 1.0 ? x : 1.0;
		for (int i = 0; i < 400; ++i) {
			const double s = 0.5 * (r + x / r);
			if (s >= r)
				break;
			r = s;
		}
		return r;
	}
	/// Le sinus et le cosinus du banc : réduction au quart de tour le plus proche, puis Taylor jusqu'au degré 17.
	void SinCosB(double a, double &s, double &c) {
		const double q = a / (kPiB / 2.0);
		const nk_int64 k = static_cast<nk_int64>(q >= 0.0 ? q + 0.5 : q - 0.5);
		const double x = a - static_cast<double>(k) * (kPiB / 2.0), x2 = x * x;
		double ts = x, tc = 1.0, ps = x, pc = 1.0;
		for (int i = 1; i <= 8; ++i) {
			ps *= -x2 / static_cast<double>((2 * i) * (2 * i + 1));
			pc *= -x2 / static_cast<double>((2 * i - 1) * (2 * i));
			ts += ps;
			tc += pc;
		}
		switch (((k % 4) + 4) % 4) {
			case 0:
				s = ts, c = tc;
				break;
			case 1:
				s = tc, c = -ts;
				break;
			case 2:
				s = -ts, c = -tc;
				break;
			default:
				s = -tc, c = ts;
				break;
		}
	}
	double Metre(nk_int64 unites) {
		return static_cast<double>(unites) / 10000.0;
	}
	double RadB(nk_int64 dixMilliemesDeDegre) {
		return static_cast<double>(dixMilliemesDeDegre) / 10000.0 * kPiB / 180.0;
	}
	/// (FORMES-4) L'aire couverte par l'UNION de polygones (x, y à la suite), par bandes verticales RÉGULIÈRES de
	/// largeur « pas » lues en leur milieu : aucun croisement calculé (le produit, lui, borne ses tranches aux sommets et
	/// aux croisements). Erreur : de l'ordre de pas² par sommet, sans commune mesure avec un demi-mur oublié.
	double AireUnionBandes(const NkVector<NkVector<double>> &polys, double pas) {
		double xa = 1e30, xz = -1e30;
		for (nk_size i = 0; i < polys.Size(); ++i)
			for (nk_size k = 0; k + 1 < polys[i].Size(); k += 2) {
				xa = polys[i][k] < xa ? polys[i][k] : xa;
				xz = polys[i][k] > xz ? polys[i][k] : xz;
			}
		if (xz <= xa)
			return 0.0;
		auto inserer = [](NkVector<double> &a, NkVector<double> &b) { // trie a, b suit
			for (nk_size i = 1; i < a.Size(); ++i) {
				const double x = a[i], y = b[i];
				nk_size j = i;
				while (j > 0 && a[j - 1] > x) {
					a[j] = a[j - 1];
					b[j] = b[j - 1];
					--j;
				}
				a[j] = x;
				b[j] = y;
			}
		};
		const nk_int64 nb = static_cast<nk_int64>((xz - xa) / pas) + 1;
		const double h = (xz - xa) / static_cast<double>(nb);
		double aire = 0.0;
		NkVector<double> ys, rien, deb, fin;
		for (nk_int64 s = 0; s < nb; ++s) {
			const double xm = xa + (static_cast<double>(s) + 0.5) * h;
			deb.Clear();
			fin.Clear();
			for (nk_size i = 0; i < polys.Size(); ++i) {
				const NkVector<double> &p = polys[i];
				const nk_size np = p.Size() / 2;
				ys.Clear();
				rien.Clear();
				for (nk_size k = 0; k < np; ++k) {
					const double ax = p[2 * k], ay = p[2 * k + 1], bx = p[2 * ((k + 1) % np)], by = p[2 * ((k + 1) % np) + 1];
					if ((ax < xm) != (bx < xm)) {
						ys.PushBack(ay + (xm - ax) * (by - ay) / (bx - ax));
						rien.PushBack(0.0);
					}
				}
				inserer(ys, rien);
				for (nk_size m = 0; m + 1 < ys.Size(); m += 2) {
					deb.PushBack(ys[m]);
					fin.PushBack(ys[m + 1]);
				}
			}
			inserer(deb, fin);
			double haut = -1e30, longueur = 0.0;
			for (nk_size i = 0; i < deb.Size(); ++i) {
				const double a = deb[i] > haut ? deb[i] : haut; // la part de [deb, fin] pas encore couverte
				if (fin[i] > a)
					longueur += fin[i] - a;
				haut = fin[i] > haut ? fin[i] : haut;
			}
			aire += longueur * h;
		}
		return aire;
	}
	bool Proche(double mesure, double attendu, double tolRel) {
		const double ecart = mesure - attendu, borne = tolRel * (attendu < 0.0 ? -attendu : attendu);
		return ecart <= borne && -ecart <= borne;
	}
	/// Un réel en texte, « n » décimales (pour les phrases du banc).
	NkString Dec(double v, int n) {
		double f = 1.0;
		for (int i = 0; i < n; ++i)
			f *= 10.0;
		const double w = v * f;
		const nk_int64 e = static_cast<nk_int64>(w >= 0.0 ? w + 0.5 : w - 0.5);
		const nk_int64 a = e < 0 ? -e : e, p = static_cast<nk_int64>(f);
		NkString s = e < 0 ? NkString("-") : NkString();
		s += Entier(a / p);
		if (n > 0) {
			NkString fr = Entier(a % p);
			while (fr.Length() < static_cast<nk_size>(n))
				fr = NkString("0") + fr;
			s += NkString(",") + fr;
		}
		return s;
	}

	/// Les mesures d'un objet de l'OBJ relu (en mètres) : son volume (flux de la hauteur), l'aire vue de dessus des
	/// faces tournées vers le haut et leur aire vraie (les pentes), l'aire des faces verticales, ses hauteurs extrêmes
	/// (demi-unités) et le centre de ses sommets (plan, mètres).
	struct MesureObj {
		bool present = false;
		double volume = 0.0, aireHaut = 0.0, aireHautVraie = 0.0, aireVerticale = 0.0, cx = 0.0, cy = 0.0;
		nk_int64 zMin = 0, zMax = 0;
		/// (FORMES-2) le centre de gravité du VOLUME (plan, mètres) : les faces entre deux cellules s'y annulent, il ne
		/// dépend pas du découpage (la moyenne des sommets, si : un méridien de plus d'un côté la fait pencher)
		double gx = 0.0, gy = 0.0;
	};
	nk_int32 ObjetNomme(const ObjLu &o, const NkString &nom) {
		for (nk_size i = 0; i < o.noms.Size(); ++i)
			if (o.noms[i] == nom)
				return static_cast<nk_int32>(i);
		return -1;
	}
	MesureObj Mesurer(const ObjLu &o, const NkString &nom) {
		MesureObj r;
		const nk_int32 ob = ObjetNomme(o, nom);
		if (ob < 0)
			return r;
		const double d = 1.0 / 20000.0; // une demi-unité, en mètres
		double sx = 0.0, sy = 0.0;
		nk_int64 nv = 0;
		nk_int64 ref[3] = {0, 0, 0};
		double gv = 0.0, gxs = 0.0, gzs = 0.0; // (FORMES-2) 6 × le volume, et ses moments en x et en z de l'OBJ
		for (nk_size t = 0; t < o.objetFace.Size(); ++t) {
			if (o.objetFace[t] != ob)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3], *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0], by = p2[1] - p0[1], bz = p2[2] - p0[2];
			const nk_int64 nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx; // axes de l'OBJ : Y monte
			const double fx = static_cast<double>(nx), fy = static_cast<double>(ny), fz = static_cast<double>(nz);
			const double aire = RacineB(fx * fx + fy * fy + fz * fz) / 2.0 * d * d;
			r.volume += static_cast<double>(p0[1] + p1[1] + p2[1]) * fy / 6.0 * d * d * d;
			if (ny > 0) {
				r.aireHaut += fy / 2.0 * d * d;
				r.aireHautVraie += aire;
			} else if (ny == 0)
				r.aireVerticale += aire;
			const nk_int64 *p[3] = {p0, p1, p2};
			// (FORMES-2) le centre de gravité du volume : chaque triangle et un point de référence (le premier sommet lu)
			// forment un tétraèdre de volume signé, dont le centre pèse ce volume
			if (!r.present)
				ref[0] = p0[0], ref[1] = p0[1], ref[2] = p0[2];
			{
				double q[3][3];
				for (int k = 0; k < 3; ++k)
					for (int c = 0; c < 3; ++c)
						q[k][c] = static_cast<double>(p[k][c] - ref[c]);
				const double v6 = q[0][0] * (q[1][1] * q[2][2] - q[1][2] * q[2][1]) - q[0][1] * (q[1][0] * q[2][2] - q[1][2] * q[2][0]) +
								  q[0][2] * (q[1][0] * q[2][1] - q[1][1] * q[2][0]);
				gv += v6;
				gxs += v6 * (q[0][0] + q[1][0] + q[2][0]) / 4.0;
				gzs += v6 * (q[0][2] + q[1][2] + q[2][2]) / 4.0;
			}
			for (int k = 0; k < 3; ++k) {
				if (!r.present || p[k][1] < r.zMin)
					r.zMin = p[k][1];
				if (!r.present || p[k][1] > r.zMax)
					r.zMax = p[k][1];
				r.present = true;
				sx += static_cast<double>(p[k][0]) * d;
				sy -= static_cast<double>(p[k][2]) * d; // OBJ : z = -y du plan
				++nv;
			}
		}
		if (nv > 0)
			r.cx = sx / static_cast<double>(nv), r.cy = sy / static_cast<double>(nv);
		if (gv != 0.0) {
			r.gx = (static_cast<double>(ref[0]) + gxs / gv) * d;
			r.gy = -(static_cast<double>(ref[2]) + gzs / gv) * d; // OBJ : z = -y du plan
		}
		return r;
	}
	/// Le centre (plan, mètres) des faces d'un objet tournées vers le haut et posées à la hauteur « z » (demi-unités),
	/// pondéré par l'aire : le dessus d'une marche.
	bool CentreDessus(const ObjLu &o, const NkString &nom, nk_int64 z, double &x, double &y) {
		const nk_int32 ob = ObjetNomme(o, nom);
		double s = 0.0, sx = 0.0, sy = 0.0;
		for (nk_size t = 0; ob >= 0 && t < o.objetFace.Size(); ++t) {
			if (o.objetFace[t] != ob)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3], *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			if (p0[1] != z || p1[1] != z || p2[1] != z)
				continue;
			const nk_int64 ax = p1[0] - p0[0], az = p1[2] - p0[2], bx = p2[0] - p0[0], bz = p2[2] - p0[2];
			const double a = static_cast<double>(az * bx - ax * bz); // deux fois l'aire, positive vers le haut
			if (a <= 0.0)
				continue;
			s += a;
			sx += a * static_cast<double>(p0[0] + p1[0] + p2[0]) / 3.0;
			sy -= a * static_cast<double>(p0[2] + p1[2] + p2[2]) / 3.0;
		}
		if (s <= 0.0)
			return false;
		x = sx / s / 20000.0, y = sy / s / 20000.0;
		return true;
	}
	/// (FORMES-2) L'étendue en plan (mètres) des sommets d'un objet posés à la hauteur « z » (demi-unités) : le faîtage.
	bool EtendueA(const ObjLu &o, const NkString &nom, nk_int64 z, double &x0, double &x1, double &y0, double &y1) {
		const nk_int32 ob = ObjetNomme(o, nom);
		bool vu = false;
		x0 = x1 = y0 = y1 = 0.0;
		for (nk_size t = 0; ob >= 0 && t < o.objetFace.Size(); ++t) {
			if (o.objetFace[t] != ob)
				continue;
			for (nk_size k = 0; k < 3; ++k) {
				const nk_int64 *p = &o.v[static_cast<nk_size>(o.f[3 * t + k]) * 3];
				if (p[1] != z)
					continue;
				const double x = static_cast<double>(p[0]) / 20000.0, y = -static_cast<double>(p[2]) / 20000.0;
				if (!vu || x < x0)
					x0 = x;
				if (!vu || x > x1)
					x1 = x;
				if (!vu || y < y0)
					y0 = y;
				if (!vu || y > y1)
					y1 = y;
				vu = true;
			}
		}
		return vu;
	}
	/// Le nombre de hauteurs distinctes des sommets d'un objet (une marche : son dessous et son dessus).
	nk_size HauteursDistinctes(const ObjLu &o, const NkString &nom) {
		const nk_int32 ob = ObjetNomme(o, nom);
		NkVector<nk_uint64> z;
		for (nk_size t = 0; ob >= 0 && t < o.objetFace.Size(); ++t)
			if (o.objetFace[t] == ob)
				for (nk_size k = 0; k < 3; ++k)
					z.PushBack(static_cast<nk_uint64>(o.v[static_cast<nk_size>(o.f[3 * t + k]) * 3 + 1] + (static_cast<nk_int64>(1) << 40)));
		TrierU64(z);
		nk_size n = 0;
		for (nk_size i = 0; i < z.Size(); ++i)
			if (i == 0 || z[i] != z[i - 1])
				++n;
		return n;
	}
	/// La direction (x, y) est-elle celle de l'angle « a » (radians), à « tolDeg » degrés près ?
	bool DansLaDirection(double x, double y, double a, double tolDeg) {
		double s, c, st, ct;
		SinCosB(a, s, c);
		SinCosB(tolDeg * kPiB / 180.0, st, ct);
		const double n = RacineB(x * x + y * y);
		if (n <= 0.0)
			return false;
		const double croix = (x * s - y * c) / n, point = (x * c + y * s) / n;
		return point > 0.0 && croix <= st && -croix <= st;
	}
	/// Les points « x,y x,y ... » d'un polygone de feuille (mm) : les valeurs, dans l'ordre.
	bool PointsDe(const NkString &pts, NkVector<double> &xy) {
		const char *c = pts.CStr();
		while (*c) {
			while (*c == ' ' || *c == ',')
				++c;
			if (!*c)
				break;
			char tampon[40];
			nk_size n = 0;
			while (*c && *c != ' ' && *c != ',' && n + 1 < 40)
				tampon[n++] = *c++;
			tampon[n] = 0;
			nk_int64 v = 0;
			if (!NkPlanNombreLire(tampon, v))
				return false;
			xy.PushBack(static_cast<double>(v) / 10000.0);
		}
		return xy.Size() >= 6 && xy.Size() % 2 == 0;
	}
	/// L'aire (mm² de feuille) d'un polygone, par la formule du lacet ; -1 s'il est illisible.
	double AireMm2(const NkString &pts) {
		NkVector<double> xy;
		if (!PointsDe(pts, xy))
			return -1.0;
		const nk_size k = xy.Size() / 2;
		double s = 0.0;
		for (nk_size i = 0; i < k; ++i) {
			const nk_size j = (i + 1) % k;
			s += xy[2 * i] * xy[2 * j + 1] - xy[2 * j] * xy[2 * i + 1];
		}
		return s < 0.0 ? -s / 2.0 : s / 2.0;
	}
	/// Le polygone rentré de « d » mètres d'un polygone convexe (sommets en unités, sens quelconque) : son aire et son
	/// périmètre, par les formules A - P d + d² Σ tan(φ/2) et P - 2 d Σ tan(φ/2) (φ : l'angle extérieur à chaque sommet).
	void PolygoneRentre(const NkVector<NkPlanPoint> &pts, double d, double &aire, double &perimetre, double &aireAxe, double &perimetreAxe) {
		const nk_size n = pts.Size();
		double A = 0.0, P = 0.0, T = 0.0;
		for (nk_size i = 0; i < n; ++i) {
			const NkPlanPoint &a = pts[(i + n - 1) % n], &b = pts[i], &c = pts[(i + 1) % n];
			A += Metre(b.x) * Metre(c.y) - Metre(c.x) * Metre(b.y);
			const double ux = Metre(b.x - a.x), uy = Metre(b.y - a.y), vx = Metre(c.x - b.x), vy = Metre(c.y - b.y);
			const double lu = RacineB(ux * ux + uy * uy), lv = RacineB(vx * vx + vy * vy);
			P += lv;
			const double sinPhi = (ux * vy - uy * vx) / (lu * lv), cosPhi = (ux * vx + uy * vy) / (lu * lv);
			T += (sinPhi < 0.0 ? -sinPhi : sinPhi) / (1.0 + cosPhi);
		}
		aireAxe = A < 0.0 ? -A / 2.0 : A / 2.0;
		perimetreAxe = P;
		aire = aireAxe - P * d + d * d * T;
		perimetre = P - 2.0 * d * T;
	}
	/// La demi-épaisseur (mètres) du mur d'une forme : la sienne, sinon celle des murs extérieurs.
	double DemiEp(const NkPlanDocument &doc, const NkPlanForme &f) {
		return Metre(f.epaisseur > 0 ? f.epaisseur : doc.murExt) / 2.0;
	}
	/// (FORMES-4) La surface nette d'une salle (m²), recalculée par le banc : un cercle, le 48-gone de rayon r - d
	/// (sommets sur le cercle) ; un polygone, ses côtés rentrés de d (sommet + d (n1 + n2) / (1 + n1.n2), n : les
	/// normales intérieures), puis le lacet. -1 pour une forme qui n'est pas une salle.
	double SurfaceSalleBanc(const NkPlanDocument &doc, const NkPlanForme &f) {
		const double dE = DemiEp(doc, f);
		double s, c;
		SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_TOUR), s, c);
		if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE) {
			const double rho = Metre(f.r) - dE;
			return static_cast<double>(NK_PLAN_SEGMENTS_TOUR) / 2.0 * rho * rho * s;
		}
		if (f.genre != NkPlanGenreForme::NK_SALLE_POLY || f.points.Size() < 3)
			return -1.0;
		const nk_size np = f.points.Size();
		double A = 0.0;
		for (nk_size k = 0; k < np; ++k)
			A += Metre(f.points[k].x) * Metre(f.points[(k + 1) % np].y) - Metre(f.points[(k + 1) % np].x) * Metre(f.points[k].y);
		const double sg = A > 0.0 ? 1.0 : -1.0; // sens trigonométrique : la normale intérieure est (-ey, ex)
		NkVector<double> x, y;
		for (nk_size k = 0; k < np; ++k) {
			const NkPlanPoint &pa = f.points[(k + np - 1) % np], &pb = f.points[k], &pc = f.points[(k + 1) % np];
			const double e1x = Metre(pb.x - pa.x), e1y = Metre(pb.y - pa.y), e2x = Metre(pc.x - pb.x), e2y = Metre(pc.y - pb.y);
			const double l1 = RacineB(e1x * e1x + e1y * e1y), l2 = RacineB(e2x * e2x + e2y * e2y);
			const double n1x = -sg * e1y / l1, n1y = sg * e1x / l1, n2x = -sg * e2y / l2, n2y = sg * e2x / l2;
			const double kk = dE / (1.0 + n1x * n2x + n1y * n2y);
			x.PushBack(Metre(pb.x) + kk * (n1x + n2x));
			y.PushBack(Metre(pb.y) + kk * (n1y + n2y));
		}
		double a = 0.0;
		for (nk_size k = 0; k < np; ++k)
			a += x[k] * y[(k + 1) % np] - x[(k + 1) % np] * y[k];
		return a < 0.0 ? -a / 2.0 : a / 2.0;
	}
	/// Le début d'une page de la feuille (« data-niveau » d'un plan, « data-facades » ou « data-coupes ») et sa fin.
	bool Page(const NkString &h, const NkString &cle, nk_size &debut, nk_size &fin, double &echelle) {
		debut = Chercher(h, cle.CStr(), 0);
		fin = debut;
		echelle = 0.0;
		if (debut >= h.Length())
			return false;
		fin = Chercher(h, "</svg>", debut);
		echelle = static_cast<double>(LuEntier(AttributDe(h, debut, "data-echelle")));
		return echelle > 0.0;
	}

	void BancFormes() {
		NkPlanDocument d, d2;
		NkPlanErreur e;
		if (!LireTexte(kFormes, d, e)) {
			Verdict(false, "formes_aller_retour", NkString("la maison des formes est refusée : ") + e.message);
			return;
		}
		// 1. le format : relu, réécrit À L'IDENTIQUE du texte d'origine (aller-retour exact), et la v2 refuse « forme »
		{
			const NkString t = NkPlanEcrire(d);
			NkString ou;
			const bool relu = NkPlanLire(t.CStr(), t.Length(), d2, e) && NkPlanEgaux(d, d2, ou) && NkPlanEcrire(d2) == t;
			const bool identique = t == NkString(kFormes);
			nk_size i = 0;
			while (i < t.Length() && kFormes[i] && t.CStr()[i] == kFormes[i])
				++i;
			NkString t2 = NkString("nkplan 2") + NkString(kFormes + 8);
			NkPlanDocument x;
			NkPlanErreur e2;
			const bool refusV2 = !LireTexte(t2.CStr(), x, e2) && Contient(e2.message, "demande la version 3");
			nk_size nf = 0, no = 0;
			for (nk_size b = 0; b < d.batiments.Size(); ++b)
				for (nk_size n = 0; n < d.batiments[b].niveaux.Size(); ++n)
					nf += d.batiments[b].niveaux[n].formes.Size(), no += d.batiments[b].niveaux[n].ouverturesCourbes.Size();
			const bool ok = relu && identique && refusV2 && d.version == 3;
			Verdict(ok, "formes_aller_retour",
					ok ? NkString("« nkplan 3 », ") + Entier(static_cast<nk_int64>(nf)) + " formes et " + Entier(static_cast<nk_int64>(no)) +
							 " ouvertures courbes : réécrit à l'identique, relu égal ; en version 2 : « " + e2.message + " »"
					   : NkString("relu ") + (relu ? NkString("égal") : NkString("différent : ") + ou) + " ; identique au texte : " +
							 (identique ? NkString("oui") : NkString("non, dès « ") + NkString(t.CStr() + i, t.Length() - i < 60 ? t.Length() - i : 60) + " »") +
							 " ; v2 : « " + e2.message + " »");
		}
		NkPlanMaquette m;
		NkPlanMaquetteConstruire(d, m);
		const NkString objTexte = NkPlanMaquetteObj(d, m);
		ObjLu o;
		NkString err;
		if (!LireObjTexte(objTexte, o, err)) {
			Verdict(false, "formes_maquette_fermee", NkString("OBJ illisible : ") + err);
			return;
		}
		// 2. la maquette : fermée, chaque triangle tourné vers le dehors
		{
			nk_size bords, doubles, degeneres;
			Fermeture(o, bords, doubles, degeneres);
			const nk_size mal = MalTournes(o);
			const bool ok = bords == 0 && doubles == 0 && degeneres == 0 && mal == 0 && m.solides.Size() > 0;
			Verdict(ok, "formes_maquette_fermee",
					NkString("") + Entier(static_cast<nk_int64>(m.solides.Size())) + " solides, " + Entier(static_cast<nk_int64>(o.f.Size() / 3)) +
						" triangles : " + Entier(static_cast<nk_int64>(bords)) + " bord(s), " + Entier(static_cast<nk_int64>(doubles)) + " arête(s) doublée(s), " +
						Entier(static_cast<nk_int64>(degeneres)) + " dégénéré(s), " + Entier(static_cast<nk_int64>(mal)) + " mal tourné(s)");
		}
		const NkString dossier = NkPlanHtmlDossier(d);
		// 3. chaque forme, mesurée sur l'OBJ ; les salles et leurs ouvertures, les escaliers, les toits...
		NkString faux[8];
		nk_int32 vus[8] = {0, 0, 0, 0, 0, 0, 0, 0};
		enum { SALLE_RONDE, SALLE_POLY, ARC_OUVERTURES, COLONNE, COUPOLE, TOIT, ESC_DROIT, ESC_TOURNANT };
		auto ecart = [&](int quoi, const NkString &qui, const char *mesure, double lu, double attendu, double tol) {
			++vus[quoi];
			if (!Proche(lu, attendu, tol))
				faux[quoi] += NkString(" ") + qui + " " + mesure + " " + Dec(lu, 4) + " au lieu de " + Dec(attendu, 4) + " ;";
		};
		auto exige = [&](int quoi, bool ok, const NkString &phrase) {
			++vus[quoi];
			if (!ok)
				faux[quoi] += NkString(" ") + phrase + " ;";
		};
		// (FORMES-2) les côtés d'une salle polygonale, écrite dans un sens puis dans l'autre : un carré de 4 m, mur de
		// demi-épaisseur 0,05 m (1000 demi-unités) ; le côté 1 va du 1er sommet au 2e, quel que soit le sens d'écriture.
		// Coins attendus (demi-unités) : dehors en A, dehors en B, dedans en B, dedans en A ; zone sans onglet [e, L - e].
		for (int sens = 0; sens < 2; ++sens) {
			NkPlanForme carre;
			carre.genre = NkPlanGenreForme::NK_SALLE_POLY;
			const nk_int64 L = 40000; // 4 m
			if (sens == 0) { // trigonométrique : (0,0) (4,0) (4,4) (0,4) ; le côté 1 est au sud, son dehors vers -y
				carre.points.PushBack(NkPlanPoint{0, 0});
				carre.points.PushBack(NkPlanPoint{L, 0});
				carre.points.PushBack(NkPlanPoint{L, L});
				carre.points.PushBack(NkPlanPoint{0, L});
			} else { // horaire : (0,0) (0,4) (4,4) (4,0) ; le côté 1 est à l'ouest, son dehors vers -x
				carre.points.PushBack(NkPlanPoint{0, 0});
				carre.points.PushBack(NkPlanPoint{0, L});
				carre.points.PushBack(NkPlanPoint{L, L});
				carre.points.PushBack(NkPlanPoint{L, 0});
			}
			NkPlanCotePoly c;
			const bool lu = NkPlanPolyCote(carre, 1, 1000, c);
			const NkPlanPoint dehA{-1000, -1000}, dedA{1000, 1000};
			const NkPlanPoint dehB = sens == 0 ? NkPlanPoint{2 * L + 1000, -1000} : NkPlanPoint{-1000, 2 * L + 1000};
			const NkPlanPoint dedB = sens == 0 ? NkPlanPoint{2 * L - 1000, 1000} : NkPlanPoint{1000, 2 * L - 1000};
			auto pres = [](const NkPlanPoint &p, const NkPlanPoint &q) { return p.x - q.x <= 1 && q.x - p.x <= 1 && p.y - q.y <= 1 && q.y - p.y <= 1; };
			const double enx = sens == 0 ? 0.0 : -1.0, eny = sens == 0 ? -1.0 : 0.0; // la normale vers le dehors
			const bool juste = lu && pres(c.coins[0], dehA) && pres(c.coins[1], dehB) && pres(c.coins[2], dedB) && pres(c.coins[3], dedA) &&
							   Proche(c.sMin, 1000.0, 0.001) && Proche(c.sMax, 2.0 * L - 1000.0, 0.001) && (c.nx - enx) * (c.nx - enx) + (c.ny - eny) * (c.ny - eny) < 1e-6;
			exige(SALLE_POLY, juste,
				  NkString("côté 1 d'un carré écrit ") + (sens == 0 ? "dans le sens trigonométrique" : "dans le sens horaire") + " : coins (" +
					  Entier(c.coins[0].x) + "," + Entier(c.coins[0].y) + ") (" + Entier(c.coins[1].x) + "," + Entier(c.coins[1].y) + ") (" +
					  Entier(c.coins[2].x) + "," + Entier(c.coins[2].y) + ") (" + Entier(c.coins[3].x) + "," + Entier(c.coins[3].y) + "), zone " +
					  Dec(c.sMin, 0) + " à " + Dec(c.sMax, 0));
		}
		for (nk_size ib = 0; ib < d.batiments.Size(); ++ib) {
			const NkPlanBatiment &b = d.batiments[ib];
			for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
				const NkPlanNiveau &n = b.niveaux[in];
				const NkString pre = b.id + "_" + n.id + "_";
				const nk_int64 zb = 2 * n.z, H = 2 * n.h; // demi-unités
				const double h = Metre(n.h);
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanForme &f = n.formes[i];
					const NkString qui = n.id + "/" + f.id;
					const MesureObj mf = Mesurer(o, pre + "forme_" + f.id);
					const double r = Metre(f.r), dE = DemiEp(d, f);
					// les ouvertures de cette forme : leur trou (largeur x hauteur x épaisseur), leur menuiserie à sa place
					double trous = 0.0, trousSphere = 0.0;
					nk_int32 rang = 0;
					for (nk_size k = 0; k < n.ouverturesCourbes.Size(); ++k) {
						const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[k];
						if (!(q.forme == f.id))
							continue;
						++rang;
						const nk_int64 bas = q.porte ? 0 : 2 * q.allege, haut = q.porte ? 2 * (q.hauteur > 0 ? q.hauteur : NK_PLAN_PORTE_HAUTEUR) : 2 * (q.allege + q.hauteur);
						trous += Metre(q.largeur) * static_cast<double>(haut - bas) / 20000.0;
						const bool vantail = q.porte && !(q.type == "baie") && !(q.type == "coulissante");
						const NkString nomM = pre + (vantail ? "courbe_vantail_" : "courbe_vitrage_") + f.id + (q.porte ? "_porte_" : "_fenetre_") + Entier(rang);
						const MesureObj mm = Mesurer(o, nomM);
						const nk_int64 t = 2 * NK_PLAN_CADRE;
						// (FORMES-2) une salle sphérique : la tranche de coque de l'ouverture ; la menuiserie, sur la sphère, monte
						// à (haut - t) × (rayon + demi-épaisseur du verre ou du vantail) / rayon (le parallèle passe à « haut - t »
						// sur l'axe), à 0,1 mm près (avant : les hauteurs d'un mur droit, seules)
						// const bool zJuste = mm.present && mm.zMin == zb + bas + (q.porte ? 0 : t) && mm.zMax == zb + haut - t;
						bool zJuste = mm.present && mm.zMin == zb + bas + (q.porte ? 0 : t) && mm.zMax == zb + haut - t;
						if (f.sphere) {
							const double ro = r + dE, rr = r - dE, ra = 2.0 * static_cast<double>(f.r); // ra : le rayon d'axe, demi-unités
							trousSphere += (ro * ro * ro - rr * rr * rr) / 3.0 * (Metre(q.largeur) / r) * (static_cast<double>(haut - bas) / ra);
							const double dm = static_cast<double>(vantail ? NK_PLAN_VANTAIL : NK_PLAN_VERRE) < 2.0 * dE * 10000.0
												  ? static_cast<double>(vantail ? NK_PLAN_VANTAIL : NK_PLAN_VERRE)
												  : 2.0 * dE * 10000.0;
							const double hautAttendu = static_cast<double>(zb) + static_cast<double>(haut - t) * (ra + dm) / ra;
							const double basAttendu = q.porte ? static_cast<double>(zb) : static_cast<double>(zb) + static_cast<double>(bas + t) * (ra - dm) / ra;
							zJuste = mm.present && static_cast<double>(mm.zMax) - hautAttendu < 2.0 && hautAttendu - static_cast<double>(mm.zMax) < 2.0 &&
									 static_cast<double>(mm.zMin) - basAttendu < 2.0 && basAttendu - static_cast<double>(mm.zMin) < 2.0;
						}
						// le centre de son dessus, pondéré par l'aire (la moyenne des sommets pencherait vers les cellules coupées)
						double mx = 0.0, my = 0.0;
						// (FORMES-2) sur un côté de salle polygonale : le point du côté à « centre » de son premier sommet, à 1 cm
						// près (avant : la direction de son angle depuis le centre, seule)
						// const bool aSaPlace = mm.present && CentreDessus(o, nomM, mm.zMax, mx, my) && DansLaDirection(mx - Metre(f.cx), my - Metre(f.cy), RadB(q.angle), 1.0);
						// (FORMES-2) sur une sphère, la menuiserie n'a pas de dessus horizontal : le centre de gravité de son volume,
						// dont la direction depuis le centre suffit (l'ouverture est symétrique autour de son angle)
						bool aSaPlace = mm.present && (f.sphere ? true : CentreDessus(o, nomM, mm.zMax, mx, my));
						if (f.sphere) { // (le centre de gravité du volume : la moyenne des sommets penchait de plus d'un degré)
							mx = mm.gx;
							my = mm.gy;
						}
						if (aSaPlace && q.cote > 0) {
							const NkPlanPoint &A = f.points[static_cast<nk_size>(q.cote - 1)], &B = f.points[static_cast<nk_size>(q.cote) % f.points.Size()];
							const double lx = Metre(B.x - A.x), ly = Metre(B.y - A.y), lc = RacineB(lx * lx + ly * ly);
							const double ex = Metre(A.x) + lx / lc * Metre(q.centre), ey = Metre(A.y) + ly / lc * Metre(q.centre);
							aSaPlace = (mx - ex) * (mx - ex) + (my - ey) * (my - ey) < 0.01 * 0.01;
						} else if (aSaPlace)
							aSaPlace = DansLaDirection(mx - Metre(f.cx), my - Metre(f.cy), RadB(q.angle), 1.0);
						exige(q.cote > 0 ? SALLE_POLY : ARC_OUVERTURES, zJuste && aSaPlace,
							  qui + " : « " + nomM + " » " + (!mm.present ? NkString("absent") : NkString("de ") + Dec(static_cast<double>(mm.zMin) / 20000.0, 3) + " à " +
																			  Dec(static_cast<double>(mm.zMax) / 20000.0, 3) + " m, " + (aSaPlace ? "à sa place" : "HORS de son angle")));
					}
					switch (f.genre) {
						case NkPlanGenreForme::NK_SALLE_CERCLE: {
							const double rs = r - dE;
							// le mur : l'anneau sur toute la hauteur, moins les trous
							// (FORMES-2) une salle sphérique : la demi-sphère creuse (2/3) pi (R³ - r³), R et r = rayon d'axe ± demi-mur,
							// moins ses trous (le volume de coque au-dessus de chaque ouverture : (1/3)(R³ - r³) × sa largeur
							// angulaire l / rayon × (haut - bas) / rayon, une tranche de sphère entre deux parallèles) ; son sommet
							// à R au-dessus du sol ; pas de dalle de toit : la demi-sphère la couvre
							if (f.sphere) {
								const double R3 = (r + dE) * (r + dE) * (r + dE) - (r - dE) * (r - dE) * (r - dE);
								ecart(SALLE_RONDE, qui, "volume de la demi-sphère", mf.volume, 2.0 / 3.0 * kPiB * R3 - trousSphere, 0.01);
								ecart(SALLE_RONDE, qui, "sommet de la demi-sphère", static_cast<double>(mf.zMax - zb) / 20000.0, r + dE, 0.001);
								exige(SALLE_RONDE, mf.zMin == zb && !Mesurer(o, pre + "toit_" + f.id).present,
									  qui + " : posée au sol et sans dalle de toit (de " + Dec(static_cast<double>(mf.zMin) / 20000.0, 3) + " m)");
							} else
								ecart(SALLE_RONDE, qui, "volume du mur", mf.volume, 2.0 * dE * (2.0 * kPiB * r * h - trous), 0.01);
							// le sol au nu intérieur, percé de la trémie d'un escalier tournant du niveau du dessous (même centre)
							double tremie = 0.0;
							for (nk_size j = 0; j < b.niveaux.Size(); ++j) {
								const NkPlanNiveau &v = b.niveaux[j];
								if (j == in || v.z + v.h != n.z)
									continue;
								for (nk_size k = 0; k < v.formes.Size(); ++k) {
									const NkPlanForme &s = v.formes[k];
									if (s.genre != NkPlanGenreForme::NK_ESCALIER_TOURNANT || s.cx != f.cx || s.cy != f.cy)
										continue;
									// dégagées : les marches dont le dessus monte à moins de 2,30 m sous ce sol
									nk_int32 k0 = s.marches;
									for (nk_int32 q = 0; q < s.marches && k0 == s.marches; ++q)
										if (static_cast<double>(v.h) * static_cast<double>(q + 1) / static_cast<double>(s.marches) > static_cast<double>(v.h - 23000))
											k0 = q;
									double balaye = RadB(s.a1 < 0 ? -s.a1 : s.a1) * static_cast<double>(s.marches - k0) / static_cast<double>(s.marches);
									if (balaye > 2.0 * kPiB)
										balaye = 2.0 * kPiB;
									const double rt = Metre(s.r2);
									tremie = balaye / 2.0 * rt * rt;
								}
							}
							const MesureObj ms = Mesurer(o, pre + "sol_" + f.id);
							ecart(SALLE_RONDE, qui, "aire du sol", ms.aireHaut, kPiB * rs * rs - tremie, 0.01);
							if (tremie == 0.0)
								ecart(SALLE_RONDE, qui, "périmètre du sol", ms.aireVerticale / Metre(NK_PLAN_DALLE), 2.0 * kPiB * rs, 0.01);
							break;
						}
						case NkPlanGenreForme::NK_SALLE_POLY: {
							double aire, perimetre, aireAxe, perimetreAxe;
							PolygoneRentre(f.points, dE, aire, perimetre, aireAxe, perimetreAxe);
							const MesureObj ms = Mesurer(o, pre + "sol_" + f.id);
							ecart(SALLE_POLY, qui, "aire du sol", ms.aireHaut, aire, 0.002);
							ecart(SALLE_POLY, qui, "périmètre du sol", ms.aireVerticale / Metre(NK_PLAN_DALLE), perimetre, 0.002);
							// (FORMES-2) moins les trous de ses portes et fenêtres (avant : côtés pleins, ligne en commentaire)
							// ecart(SALLE_POLY, qui, "volume du mur", mf.volume, 2.0 * dE * perimetreAxe * h, 0.002);
							ecart(SALLE_POLY, qui, "volume du mur", mf.volume, 2.0 * dE * (perimetreAxe * h - trous), 0.002);
							break;
						}
						case NkPlanGenreForme::NK_MUR_ARC:
							ecart(ARC_OUVERTURES, qui, "volume du mur", mf.volume, 2.0 * dE * (r * (RadB(f.a1) - RadB(f.a0)) * h - trous), 0.01);
							exige(ARC_OUVERTURES, rang > 0, qui + " sans ouverture");
							break;
						case NkPlanGenreForme::NK_COLONNE: {
							const double haut = static_cast<double>(mf.zMax - mf.zMin) / 20000.0;
							exige(COLONNE, mf.present && mf.zMin == zb && mf.zMax == zb + H - 2 * NK_PLAN_DALLE, qui + " : pas du sol au-dessous de la dalle");
							ecart(COLONNE, qui, "volume", mf.volume, kPiB * r * r * haut, 0.01);
							break;
						}
						case NkPlanGenreForme::NK_COUPOLE: {
							const double ri = r - 2.0 * dE;
							ecart(COUPOLE, qui, "volume", mf.volume, 2.0 / 3.0 * kPiB * (r * r * r - ri * ri * ri), 0.03);
							exige(COUPOLE, mf.present && mf.zMin == zb + H && mf.zMax == zb + H + 2 * f.r,
								  qui + " : du haut du niveau à " + Dec(static_cast<double>(mf.zMax) / 20000.0, 3) + " m au lieu de " +
									  Dec(static_cast<double>(zb + H + 2 * f.r) / 20000.0, 3));
							break;
						}
						case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
						case NkPlanGenreForme::NK_TOIT_QUATRE_PANS: {
							const double L = Metre(f.rect.x1 - f.rect.x0 + 2 * f.debord), W = Metre(f.rect.y1 - f.rect.y0 + 2 * f.debord);
							const bool quatre = f.genre == NkPlanGenreForme::NK_TOIT_QUATRE_PANS;
							const bool selonX = quatre ? L >= W : f.faitage == NkPlanSens::NK_H; // le faîtage : parallèle à x ?
							const double portee = selonX ? W : L, longueur = selonX ? L : W;
							double s, c;
							SinCosB(RadB(f.pente), s, c);
							const double tp = s / c;
							// (FORMES-2) LE TOIT EN COQUE. Le dessous des pans passe au haut du mur (z0) sur le nu extérieur (le
							// rectangle élargi de la demi-épaisseur des murs, « g » en deçà du bord du débord) ; chaque pan est une
							// dalle d'épaisseur ep (0,20 m par défaut), « dz = ep / cos » à la verticale. Attendu : volume =
							// emprise × dz (une dalle de faces verticales entre deux plans parallèles) ; bas du débord = z0 -
							// tan × g ; du bas du débord au faîtage : tan × portée / 2 + dz ; le faîtage long de « longueur -
							// portée » (quatre pans) ou de toute la longueur (deux pans) ; deux pignons de la matière des murs,
							// triangles de base « portée - 2 g » sur l'épaisseur du mur. Avant (le toit plein) : volume du
							// prisme, faîtage = demi-portée × tan au-dessus de z0, posé sur z0.
							const double eM = Metre(d.murExt) / 2.0, g = Metre(f.debord) - eM, dz = Metre(f.epaisseur > 0 ? f.epaisseur : NK_PLAN_DALLE) / c;
							const double z0 = static_cast<double>(zb + H) / 20000.0;
							ecart(TOIT, qui, "volume de la coque", mf.volume, L * W * dz, 0.002);
							ecart(TOIT, qui, "bas du débord", static_cast<double>(mf.zMin) / 20000.0, z0 - tp * g, 0.0002);
							ecart(TOIT, qui, "hauteur du faîtage", static_cast<double>(mf.zMax - mf.zMin) / 20000.0, tp * portee / 2.0 + dz, 0.002);
							ecart(TOIT, qui, "emprise", mf.aireHaut, L * W, 0.002);
							ecart(TOIT, qui, "aire des pans", mf.aireHautVraie, L * W / c, 0.002);
							double fx0, fx1, fy0, fy1;
							const bool faitage = EtendueA(o, pre + "forme_" + f.id, mf.zMax, fx0, fx1, fy0, fy1);
							ecart(TOIT, qui, "longueur du faîtage", faitage ? (selonX ? fx1 - fx0 : fy1 - fy0) : -1.0, quatre ? longueur - portee : longueur, 0.002);
							const MesureObj pg = Mesurer(o, pre + "pignon_" + f.id);
							if (quatre)
								exige(TOIT, !pg.present, qui + " : un toit à quatre pans n'a pas de pignon");
							else {
								const double base = portee - 2.0 * g;
								ecart(TOIT, qui, "volume des pignons", pg.volume, 2.0 * (2.0 * eM) * (base * (tp * base / 2.0) / 2.0), 0.005);
								// leur matière : celle des murs du niveau
								NkString mp, mm;
								for (nk_size k = 0; k < m.objets.Size(); ++k) {
									if (m.objets[k] == pre + "pignon_" + f.id)
										mp = m.matieres[k];
									if (m.objets[k] == pre + "murs")
										mm = m.matieres[k];
								}
								exige(TOIT, !mp.Empty() && mp == mm, qui + " : pignons en « " + mp + " », murs en « " + mm + " »");
							}
							break;
						}
						case NkPlanGenreForme::NK_TOIT_VOUTE: {
							// (FORMES-2) LA VOÛTE EN BERCEAU. Extrados de rayon la demi-portée hors tout (portée d'axe + 2 demi-murs),
							// intrados « ep » plus bas ; longueur : celle du rectangle + 2 × max(débord, demi-mur). Le demi-cercle
							// est un demi-polygone de nh = 24 côtés : l'aire d'un demi-anneau y vaut k (R² - r²) avec k = (nh / 2)
							// sin(pi / nh) (nh triangles de sommet le centre). Attendu : volume = k (R² - r²) × longueur ; clé à
							// R au-dessus du haut des murs ; deux tympans demi-disques de rayon r sur l'épaisseur des murs de bout :
							// 2 × k r² × 2 demi-murs, de la matière des murs.
							const double eM = Metre(d.murExt) / 2.0, ep = Metre(f.epaisseur > 0 ? f.epaisseur : NK_PLAN_DALLE);
							const bool selonX = f.faitage == NkPlanSens::NK_H;
							const double portee = Metre(selonX ? f.rect.y1 - f.rect.y0 : f.rect.x1 - f.rect.x0) + 2.0 * eM;
							const double prolonge = Metre(f.debord) > eM ? Metre(f.debord) : eM;
							const double longueur = Metre(selonX ? f.rect.x1 - f.rect.x0 : f.rect.y1 - f.rect.y0) + 2.0 * prolonge;
							const double R = portee / 2.0, ri = R - ep;
							const double nh = static_cast<double>(NK_PLAN_SEGMENTS_TOUR / 2);
							double s, c;
							SinCosB(kPiB / nh, s, c);
							const double k = nh / 2.0 * s;
							ecart(TOIT, qui, "volume de la voûte", mf.volume, k * (R * R - ri * ri) * longueur, 0.002);
							ecart(TOIT, qui, "hauteur de la clé", static_cast<double>(mf.zMax - (zb + H)) / 20000.0, R, 0.0005);
							exige(TOIT, mf.zMin == zb + H, qui + " : la voûte naît à " + Dec(static_cast<double>(mf.zMin) / 20000.0, 3) + " m, pas au haut des murs");
							// l'emprise : l'étendue des sommets à la naissance (aireHaut compterait aussi les faces entre deux
							// cellules, tournées vers le haut d'un côté : 46,5 m² au lieu de 27,7 au premier essai)
							double vx0, vx1, vy0, vy1;
							const bool naissance = EtendueA(o, pre + "forme_" + f.id, mf.zMin, vx0, vx1, vy0, vy1);
							ecart(TOIT, qui, "emprise de la voûte", naissance ? (vx1 - vx0) * (vy1 - vy0) : -1.0, portee * longueur, 0.002);
							const MesureObj pg = Mesurer(o, pre + "pignon_" + f.id);
							ecart(TOIT, qui, "volume des tympans", pg.volume, 2.0 * k * ri * ri * (2.0 * eM), 0.002);
							NkString mp, mm;
							for (nk_size j = 0; j < m.objets.Size(); ++j) {
								if (m.objets[j] == pre + "pignon_" + f.id)
									mp = m.matieres[j];
								if (m.objets[j] == pre + "murs")
									mm = m.matieres[j];
							}
							exige(TOIT, !mp.Empty() && mp == mm, qui + " : tympans en « " + mp + " », murs en « " + mm + " »");
							break;
						}
						case NkPlanGenreForme::NK_ESCALIER_TOURNANT: {
							exige(ESC_TOURNANT, HauteursDistinctes(o, pre + "forme_" + f.id) == static_cast<nk_size>(f.marches) + 1 && mf.zMin == zb && mf.zMax == zb + H,
								  qui + " : " + Entier(static_cast<nk_int64>(HauteursDistinctes(o, pre + "forme_" + f.id))) + " hauteurs au lieu de " + Entier(f.marches + 1));
							// le sens : la première marche, celle du milieu et la dernière, chacune sur sa fraction du tour
							const nk_int32 ks[3] = {0, f.marches / 2, f.marches - 1};
							for (int j = 0; j < 3; ++j) {
								const nk_int32 k = ks[j];
								double x = 0.0, y = 0.0;
								const bool lu = CentreDessus(o, pre + "forme_" + f.id, zb + H * (k + 1) / f.marches, x, y);
								const double a = RadB(f.a0) + RadB(f.a1) * (static_cast<double>(k) + 0.5) / static_cast<double>(f.marches);
								exige(ESC_TOURNANT, lu && DansLaDirection(x - Metre(f.cx), y - Metre(f.cy), a, 1.5),
									  qui + " : la marche " + Entier(k + 1) + " n'est pas à " + Dec(a * 180.0 / kPiB, 1) + " degrés");
							}
							const MesureObj noyau = Mesurer(o, pre + "noyau_" + f.id);
							ecart(ESC_TOURNANT, qui, "volume du noyau", noyau.volume, kPiB * r * r * h, 0.01);
							break;
						}
					}
				}
				// les escaliers droits : une marche par hauteur de marche, du sol au niveau du dessus
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					const NkPlanPiece &q = n.pieces[i];
					if (!(q.type == "escalier"))
						continue;
					nk_int64 nm = (n.h + 1799) / 1800; // 18 cm au plus par marche
					if (nm < 8)
						nm = 8;
					const MesureObj ma = Mesurer(o, pre + "marches_" + q.id);
					exige(ESC_DROIT, ma.present && HauteursDistinctes(o, pre + "marches_" + q.id) == static_cast<nk_size>(nm + 1) && ma.zMin == zb && ma.zMax == zb + H,
						  n.id + "/" + q.id + " : " + (ma.present ? Entier(static_cast<nk_int64>(HauteursDistinctes(o, pre + "marches_" + q.id))) + " hauteurs au lieu de " + Entier(nm + 1)
																  : NkString("aucune marche")));
					// la trémie, s'il y a un niveau au-dessus : au-dessus du milieu de chaque marche dont le dessus monte à
					// moins de 2,30 m sous le sol du dessus, ce sol est OUVERT ; au-dessus des autres, il est plein
					bool dessus = false;
					for (nk_size j = 0; j < b.niveaux.Size(); ++j)
						dessus = dessus || b.niveaux[j].z == n.z + n.h;
					nk_int32 ouvertes = 0, pleines = 0;
					for (nk_int64 k = 0; dessus && ma.present && k < nm; ++k) {
						double x = 0.0, y = 0.0;
						if (!CentreDessus(o, pre + "marches_" + q.id, zb + H * (k + 1) / nm, x, y)) {
							exige(ESC_DROIT, false, n.id + "/" + q.id + " : le dessus de la marche " + Entier(k + 1) + " est introuvable");
							continue;
						}
						const bool haute = n.h * (k + 1) > (n.h - 23000) * nm;
						const nk_int64 px = static_cast<nk_int64>(x * 20000.0 + 0.5) | 1, py = static_cast<nk_int64>(y * 20000.0 + 0.5) | 1;
						// la dalle du dessus seule (une boîte « sol ») : la dernière marche monte jusqu'à elle et la « couvrirait »
						bool couverte = false;
						for (nk_size ib2 = 0; ib2 < m.boites.Size(); ++ib2) {
							const NkPlanBoite &x2 = m.boites[ib2];
							if (x2.genre == NkPlanGenreBoite::NK_SOL && x2.x0 < px && px < x2.x1 && x2.y0 < py && py < x2.y1 && x2.z0 <= zb + H - 2 * NK_PLAN_DALLE &&
								x2.z1 >= zb + H)
								couverte = true;
						}
						if (couverte != haute)
							++(haute ? ouvertes : pleines);
						exige(ESC_DROIT, couverte != haute,
							  n.id + "/" + q.id + " : au-dessus de la marche " + Entier(k + 1) + ", le sol du dessus est " + (couverte ? "plein" : "ouvert"));
					}
					// les deux côtés de la règle sont vus (une trémie partout ou nulle part ne passerait pas)
					exige(ESC_DROIT, !dessus || (ouvertes > 0 && pleines > 0),
						  n.id + "/" + q.id + " : " + Entier(ouvertes) + " marche(s) sous la trémie, " + Entier(pleines) + " sous le sol plein");
				}
			}
		}
		const char *nomsV[8] = {"formes_salle_ronde", "formes_salle_polygonale", "formes_murs_courbes_et_ouvertures", "formes_colonnes",
								"formes_coupole", "formes_toits", "formes_escalier_droit", "formes_escaliers_tournants"};
		const char *phrases[8] = {
			"murs (anneau moins les ouvertures), sols (π r², moins la trémie au-dessus d'un escalier tournant) et périmètre : = calcul",
			"sol rentré (A - P d + d² Σ tan φ/2), son périmètre et le mur : = calcul",
			"mur en arc moins ses trous ; chaque menuiserie courbe à son angle et à sa hauteur",
			"π r² × hauteur, du sol au-dessous de la dalle",
			"(2/3) π (R³ - r³), posée sur le haut du niveau, sommet à R",
			"en coque : volume (emprise × ep / cos), bas du débord, faîtage (tan × demi-portée + dz) et sa longueur, emprise, aire des pans (emprise / cos), pignons maçonnés (volume, matière des murs) : = calcul",
			"une marche par hauteur (18 cm au plus), du sol à l'étage ; trémie au-dessus des marches à moins de 2,30 m du sol du dessus, plein ailleurs",
			"une hauteur par marche, chaque marche à sa fraction du tour (sens compris), noyau π r² h"};
		for (int k = 0; k < 8; ++k)
			Verdict(faux[k].Empty() && vus[k] > 0, nomsV[k],
					faux[k].Empty() ? NkString(phrases[k]) + " (" + Entier(vus[k]) + " mesures)" : NkString("écarts :") + faux[k]);

		// 4. le plan relu : l'aire de chaque polygone mesuré (« data-mesure ») = le calcul
		{
			NkString fauxP;
			nk_int32 lus = 0;
			for (nk_size ib = 0; ib < d.batiments.Size(); ++ib)
				for (nk_size in = 0; in < d.batiments[ib].niveaux.Size(); ++in) {
					const NkPlanNiveau &n = d.batiments[ib].niveaux[in];
					if (n.formes.Size() == 0)
						continue;
					nk_size p0, p1;
					double ech;
					if (!Page(dossier, NkString("data-niveau=\"") + n.id + "\" data-echelle=", p0, p1, ech)) {
						fauxP += NkString(" pas de page pour ") + n.id + " ;";
						continue;
					}
					const double k2 = (ech / 1000.0) * (ech / 1000.0); // mm² de feuille -> m²
					for (nk_size i = 0; i < n.formes.Size(); ++i) {
						const NkPlanForme &f = n.formes[i];
						const nk_size g = Chercher(dossier, (NkString("<g data-forme=\"") + f.id + "\"").CStr(), p0);
						nk_size gf = g < p1 ? Chercher(dossier, "<g data-forme=\"", g + 1) : p1;
						gf = gf < p1 ? gf : p1;
						auto aire = [&](const char *mesure) {
							const nk_size j = Chercher(dossier, (NkString("data-mesure=\"") + mesure + "\"").CStr(), g);
							return g < p1 && j < gf ? AireMm2(AttributDe(dossier, j, "points")) * k2 : -1.0;
						};
						auto compare = [&](const char *mesure, double attendu, double tol) {
							const double a = aire(mesure);
							++lus;
							if (!Proche(a, attendu, tol))
								fauxP += NkString(" ") + n.id + "/" + f.id + " " + mesure + " " + Dec(a, 3) + " au lieu de " + Dec(attendu, 3) + " ;";
						};
						const double r = Metre(f.r), dE = DemiEp(d, f);
						switch (f.genre) {
							case NkPlanGenreForme::NK_SALLE_CERCLE:
								compare("sol", kPiB * (r - dE) * (r - dE), 0.01);
								compare("nu-exterieur", kPiB * (r + dE) * (r + dE), 0.01);
								break;
							case NkPlanGenreForme::NK_SALLE_POLY: {
								double a, p, aA, pA;
								PolygoneRentre(f.points, dE, a, p, aA, pA);
								compare("sol", a, 0.005);
								compare("nu-exterieur", aA + pA * dE + (a - aA + pA * dE), 0.005); // A + P d + d² Σ tan(φ/2)
								// (FORMES-2) chaque ouverture d'un côté : son segment d'axe a la largeur écrite et suit son côté
								nk_int32 rangO = 0;
								for (nk_size k = 0; k < n.ouverturesCourbes.Size(); ++k) {
									const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[k];
									if (!(q.forme == f.id))
										continue;
									++rangO;
									++lus;
									const nk_size j = Chercher(dossier, (NkString("data-ouverture-courbe=\"") + f.id + "/" + Entier(rangO) + "\"").CStr(), g);
									NkVector<double> xy;
									// PointsDe veut un polygone (trois points au moins) : un segment se lit, son refus est ignoré
									if (g < p1 && j < gf)
										(void)PointsDe(AttributDe(dossier, j, "points"), xy);
									if (!(g < p1 && j < gf) || xy.Size() != 4) {
										fauxP += NkString(" ") + n.id + "/" + f.id + " ouverture " + Entier(rangO) + " absente du plan ;";
										continue;
									}
									const double vx = (xy[2] - xy[0]) * ech / 1000.0, vy = -(xy[3] - xy[1]) * ech / 1000.0; // m, y vers le haut
									const double lu = RacineB(vx * vx + vy * vy);
									const NkPlanPoint &A = f.points[static_cast<nk_size>(q.cote - 1)], &B = f.points[static_cast<nk_size>(q.cote) % f.points.Size()];
									const double sx = Metre(B.x - A.x), sy = Metre(B.y - A.y), sl = RacineB(sx * sx + sy * sy);
									const double travers = lu > 0.0 ? (vx * sy - vy * sx) / (lu * sl) : 1.0; // le sinus de l'écart au côté
									if (!Proche(lu, Metre(q.largeur), 0.01) || travers > 0.01 || travers < -0.01 || vx * sx + vy * sy <= 0.0)
										fauxP += NkString(" ") + n.id + "/" + f.id + " ouverture " + Entier(rangO) + " longue de " + Dec(lu, 3) + " m au lieu de " +
												 Dec(Metre(q.largeur), 3) + ", écart au côté " + Dec(travers, 3) + " ;";
								}
								break;
							}
							case NkPlanGenreForme::NK_MUR_ARC:
								compare("mur", 2.0 * dE * r * (RadB(f.a1) - RadB(f.a0)), 0.01);
								break;
							case NkPlanGenreForme::NK_COLONNE:
								compare("colonne", kPiB * r * r, 0.01);
								break;
							case NkPlanGenreForme::NK_COUPOLE:
								compare("coupole", kPiB * r * r, 0.01);
								break;
							case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
							case NkPlanGenreForme::NK_TOIT_QUATRE_PANS:
								compare("toit", Metre(f.rect.x1 - f.rect.x0 + 2 * f.debord) * Metre(f.rect.y1 - f.rect.y0 + 2 * f.debord), 0.002);
								break;
							case NkPlanGenreForme::NK_TOIT_VOUTE: {
								// (FORMES-2) l'emprise de la voûte : portée hors tout × (longueur + 2 max(débord, demi-mur))
								const double eM = Metre(d.murExt) / 2.0, pro = Metre(f.debord) > eM ? Metre(f.debord) : eM;
								const bool selonX = f.faitage == NkPlanSens::NK_H;
								compare("toit", (Metre(selonX ? f.rect.y1 - f.rect.y0 : f.rect.x1 - f.rect.x0) + 2.0 * eM) *
													(Metre(selonX ? f.rect.x1 - f.rect.x0 : f.rect.y1 - f.rect.y0) + 2.0 * pro),
										0.002);
								break;
							}
							case NkPlanGenreForme::NK_ESCALIER_TOURNANT: {
								nk_int32 marches = 0;
								for (nk_size j = Chercher(dossier, "data-marche=\"", g); g < p1 && j < gf; j = Chercher(dossier, "data-marche=\"", j + 1))
									++marches;
								++lus;
								if (marches != f.marches)
									fauxP += NkString(" ") + n.id + "/" + f.id + " " + Entier(marches) + " marches dessinées au lieu de " + Entier(f.marches) + " ;";
								break;
							}
						}
					}
				}
			Verdict(fauxP.Empty() && lus > 0, "formes_plan_relu",
					fauxP.Empty() ? NkString("") + Entier(lus) + " polygones relus sur les feuilles des niveaux : sols, nus extérieurs, mur en arc, colonnes, coupole, toits, marches = calcul"
								  : NkString("écarts :") + fauxP);
		}
		// 5. la coupe relue : la section de la coupole (somme des polygones « data-objet ») = ½ π ((R² - δ²) - (r² - δ²)),
		// δ : la distance du plan au centre ; les salles rondes traversées : leur corde (nu intérieur) et leurs hauteurs
		{
			NkString fauxC;
			nk_int32 coupesDome = 0, cordes = 0;
			const NkPlanBatiment &b = d.batiments[0];
			const NkPlanForme *dome = nullptr;
			NkString nomDome;
			for (nk_size in = 0; in < b.niveaux.Size(); ++in)
				for (nk_size i = 0; i < b.niveaux[in].formes.Size(); ++i)
					if (b.niveaux[in].formes[i].genre == NkPlanGenreForme::NK_COUPOLE)
						dome = &b.niveaux[in].formes[i], nomDome = b.id + "_" + b.niveaux[in].id + "_forme_" + b.niveaux[in].formes[i].id;
			nk_size p0, p1;
			double ech;
			if (!dome || !Page(dossier, NkString("data-coupes=\"") + b.id + "\"", p0, p1, ech))
				fauxC = " pas de coupole ou pas de feuille de coupes ;";
			else {
				const double k2 = (ech / 1000.0) * (ech / 1000.0);
				for (nk_size g = Chercher(dossier, "<g data-coupe=\"", p0); g < p1; g = Chercher(dossier, "<g data-coupe=\"", g + 1)) {
					nk_size gf = Chercher(dossier, "<g data-coupe=\"", g + 1);
					gf = gf < p1 ? gf : p1;
					const bool A = AttributDe(dossier, g, "data-coupe") == "A";
					const nk_int64 plan = Lu4(AttributDe(dossier, g, "data-plan"));
					double sec = 0.0;
					const NkString cle = NkString("data-objet=\"") + nomDome + "\"";
					for (nk_size j = Chercher(dossier, cle.CStr(), g); j < gf; j = Chercher(dossier, cle.CStr(), j + 1))
						sec += AireMm2(AttributDe(dossier, j, "points")) * k2;
					const double dl = Metre(plan - (A ? dome->cx : dome->cy)), R = Metre(dome->r), ri = R - 2.0 * DemiEp(d, *dome);
					const double ext = R * R - dl * dl, inte = ri * ri - dl * dl;
					const double attendu = 0.5 * kPiB * ((ext > 0.0 ? ext : 0.0) - (inte > 0.0 ? inte : 0.0));
					if (attendu > 0.0)
						++coupesDome;
					if (attendu > 0.0 ? !Proche(sec, attendu, 0.03) : sec != 0.0)
						fauxC += NkString(" coupe ") + (A ? "A" : "B") + " : section de la coupole " + Dec(sec, 3) + " m² au lieu de " + Dec(attendu, 3) + " ;";
					// les salles rondes coupées
					for (nk_size j = Chercher(dossier, "data-salle=\"", g); j < gf; j = Chercher(dossier, "data-salle=\"", j + 1)) {
						const NkString s = AttributDe(dossier, j, "data-salle");
						for (nk_size in = 0; in < b.niveaux.Size(); ++in)
							for (nk_size i = 0; i < b.niveaux[in].formes.Size(); ++i) {
								const NkPlanNiveau &n = b.niveaux[in];
								const NkPlanForme &f = n.formes[i];
								if (!(s == n.id + "/" + f.id) || f.genre != NkPlanGenreForme::NK_SALLE_CERCLE)
									continue;
								++cordes;
								const double rs = Metre(f.r) - DemiEp(d, f), dc = Metre(plan - (A ? f.cx : f.cy));
								// data-u0, data-u1 : des demi-unités entières (Lu4 les rend en dix-millièmes)
								const double corde = static_cast<double>(Lu4(AttributDe(dossier, j, "data-u1")) - Lu4(AttributDe(dossier, j, "data-u0"))) / 10000.0 / 20000.0;
								const bool hauteurs = Lu4(AttributDe(dossier, j, "data-z0")) / 10000 == 2 * n.z &&
													  Lu4(AttributDe(dossier, j, "data-z1")) / 10000 == 2 * (n.z + n.h - NK_PLAN_DALLE);
								if (!hauteurs || !Proche(corde, 2.0 * RacineB(rs * rs - dc * dc), 0.01))
									fauxC += NkString(" ") + s + " : corde " + Dec(corde, 3) + " m au lieu de " + Dec(2.0 * RacineB(rs * rs - dc * dc), 3) +
											 (hauteurs ? "" : ", hauteurs fausses") + " ;";
							}
					}
				}
			}
			const bool ok = fauxC.Empty() && coupesDome > 0 && cordes > 0;
			Verdict(ok, "formes_coupe_relue",
					ok ? NkString("la section de la coupole, relue dans ") + Entier(coupesDome) + " coupe(s) = ½ π (R² - r²) ; " + Entier(cordes) +
							 " salle(s) ronde(s) coupée(s) : corde 2 √(r² - δ²) et hauteurs = calcul"
					   : NkString("écarts :") + fauxC + " (" + Entier(coupesDome) + " coupe(s) de la coupole, " + Entier(cordes) + " corde(s))");
		}
		// 6. les façades relues : le haut de la silhouette dessinée = la cote du sommet = le haut de la coupole
		{
			NkString fauxF;
			nk_int32 faces = 0;
			const NkPlanBatiment &b = d.batiments[0];
			nk_int64 sommet = 0; // unités : le haut de la coupole, depuis le plan
			for (nk_size in = 0; in < b.niveaux.Size(); ++in)
				for (nk_size i = 0; i < b.niveaux[in].formes.Size(); ++i)
					if (b.niveaux[in].formes[i].genre == NkPlanGenreForme::NK_COUPOLE)
						sommet = b.niveaux[in].z + b.niveaux[in].h + b.niveaux[in].formes[i].r;
			nk_size p0, p1;
			double ech;
			if (!Page(dossier, NkString("data-facades=\"") + b.id + "\"", p0, p1, ech))
				fauxF = " pas de feuille de façades ;";
			for (nk_size g = p0 < dossier.Length() ? Chercher(dossier, "<g data-face=\"", p0) : p1; g < p1; g = Chercher(dossier, "<g data-face=\"", g + 1)) {
				nk_size gf = Chercher(dossier, "<g data-face=\"", g + 1);
				gf = gf < p1 ? gf : p1;
				++faces;
				const nk_size sil = Chercher(dossier, "data-silhouette=\"1\"", g), silF = Chercher(dossier, "</g>", sil);
				nk_int64 haut = 999999999;
				for (nk_size j = Chercher(dossier, "<rect ", sil); j < silF; j = Chercher(dossier, "<rect ", j + 1)) {
					const nk_int64 y = LuCentiemes(AttributDe(dossier, j + 1, "y"));
					haut = y < haut ? y : haut;
				}
				for (nk_size j = Chercher(dossier, "<polygon ", sil); j < silF; j = Chercher(dossier, "<polygon ", j + 1)) {
					NkVector<double> xy;
					if (PointsDe(AttributDe(dossier, j + 1, "points"), xy))
						for (nk_size k = 1; k < xy.Size(); k += 2) {
							const nk_int64 y = static_cast<nk_int64>(xy[k] * 100.0 + (xy[k] >= 0.0 ? 0.5 : -0.5));
							haut = y < haut ? y : haut;
						}
				}
				const nk_size js = Chercher(dossier, "data-sommet=\"", g);
				const nk_int64 ySommet = js < gf ? LuCentiemes(AttributDe(dossier, js, "y1")) : -1;
				const nk_int64 lu = js < gf ? Lu4(AttributDe(dossier, js, "data-sommet")) : -1;
				if (sil >= gf || Ecart(haut, ySommet) > 1 || lu != sommet)
					fauxF += NkString(" façade ") + AttributDe(dossier, g, "data-face") + " : silhouette en haut à " + Dec(static_cast<double>(haut) / 100.0, 2) +
							 " mm, sommet coté " + Dec(Metre(lu), 2) + " m à " + Dec(static_cast<double>(ySommet) / 100.0, 2) + " mm (attendu " + Dec(Metre(sommet), 2) + " m) ;";
			}
			const bool ok = fauxF.Empty() && faces == 4;
			Verdict(ok, "formes_facades_relues",
					ok ? NkString("4 façades : le haut de la silhouette = la cote du sommet = ") + Dec(Metre(sommet), 2) + " m, le haut de la coupole"
					   : NkString("écarts :") + fauxF);
		}
		// 7. (FORMES-2) LES GARDE-CORPS ET LES ACROTÈRES, mesurés sur l'OBJ. Le banc retrouve lui-même les bords libres de
		// chaque pièce en ÉCHANTILLONNANT son contour (pas de 5 cm, au milieu de chaque pas) : un pas est libre si le point
		// pris 0,1 mm dehors n'est dans aucune pièce du niveau et, pour un acrotère, si le point pris une épaisseur de mur en
		// dedans n'est sous aucune pièce du niveau posé dessus. Attendu : longueur libre × épaisseur × hauteur. Garde-corps
		// (0,05 × 1,00 m, du sol) : pièce ouverte dont le sol est à 1 m au moins, sans muret vers dehors. Acrotère (épaisseur
		// des murs extérieurs × 0,50 m, sur le haut des murs, en matière des murs) : pièce fermée hors de tout toit en pente
		// ou voûte du niveau. Sinon, l'objet est ABSENT ; les deux côtés de chaque règle sont vus.
		{
			NkString fauxB;
			nk_int32 gardes = 0, acros = 0, sans = 0;
			double lG = 0.0, lA = 0.0;
			for (nk_size ib = 0; ib < d.batiments.Size(); ++ib) {
				const NkPlanBatiment &b = d.batiments[ib];
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					const NkString pre = b.id + "_" + n.id + "_";
					const nk_int64 zb = 2 * n.z, H = 2 * n.h;
					auto dans = [](const NkPlanNiveau &v, double x, double y) { // unités
						for (nk_size i = 0; i < v.pieces.Size(); ++i)
							for (nk_size k = 0; k < v.pieces[i].rects.Size(); ++k) {
								const NkPlanRect &r = v.pieces[i].rects[k];
								if (static_cast<double>(r.x0) < x && x < static_cast<double>(r.x1) && static_cast<double>(r.y0) < y && y < static_cast<double>(r.y1))
									return true;
							}
						return false;
					};
					auto dessous = [&](double x, double y) {
						for (nk_size j = 0; j < b.niveaux.Size(); ++j)
							if (j != in && b.niveaux[j].z == n.z + n.h && dans(b.niveaux[j], x, y))
								return true;
						return false;
					};
					NkString matMurs;
					for (nk_size j = 0; j < m.objets.Size(); ++j)
						if (m.objets[j] == pre + "murs")
							matMurs = m.matieres[j];
					for (nk_size k = 0; k < n.pieces.Size(); ++k) {
						const NkPlanPiece &q = n.pieces[k];
						if (q.type == "vide")
							continue;
						const bool ouverte = NkPlanTypeOuvert(d, q.type);
						bool muret = false, sousToit = false;
						for (nk_size i = 0; i < n.murets.Size(); ++i)
							muret = muret || (n.murets[i].a == q.id && n.murets[i].b == "dehors") || (n.murets[i].b == q.id && n.murets[i].a == "dehors");
						for (nk_size i = 0; i < n.formes.Size(); ++i) {
							const NkPlanForme &t = n.formes[i];
							if (t.genre != NkPlanGenreForme::NK_TOIT_DEUX_PANS && t.genre != NkPlanGenreForme::NK_TOIT_QUATRE_PANS && t.genre != NkPlanGenreForme::NK_TOIT_VOUTE)
								continue;
							for (nk_size r = 0; r < q.rects.Size(); ++r) {
								const double x = static_cast<double>(q.rects[r].x0 + q.rects[r].x1) / 2.0, y = static_cast<double>(q.rects[r].y0 + q.rects[r].y1) / 2.0;
								sousToit = sousToit || (static_cast<double>(t.rect.x0) < x && x < static_cast<double>(t.rect.x1) && static_cast<double>(t.rect.y0) < y &&
														y < static_cast<double>(t.rect.y1));
							}
						}
						const bool garde = ouverte && n.z >= NK_PLAN_GARDE_CORPS_CHUTE && !muret, acro = !ouverte && !sousToit;
						double libre = 0.0; // mètres
						const double pas = 500.0, ep = static_cast<double>(d.murExt);
						for (nk_size r = 0; r < q.rects.Size(); ++r)
							for (int cote = 0; cote < 4; ++cote) { // sud, nord, ouest, est
								const NkPlanRect &R = q.rects[r];
								const bool selonX = cote < 2;
								const double ligne = static_cast<double>(cote == 0 ? R.y0 : (cote == 1 ? R.y1 : (cote == 2 ? R.x0 : R.x1)));
								const double dir = cote == 0 || cote == 2 ? -1.0 : 1.0;
								const double a0 = static_cast<double>(selonX ? R.x0 : R.y0), a1 = static_cast<double>(selonX ? R.x1 : R.y1);
								for (double t = a0; t < a1; t += pas) {
									const double u = t + pas < a1 ? pas : a1 - t, mi = t + u / 2.0;
									const double xo = selonX ? mi : ligne + dir, yo = selonX ? ligne + dir : mi;
									const double xi = selonX ? mi : ligne - dir * ep, yi = selonX ? ligne - dir * ep : mi;
									if (!dans(n, xo, yo) && !(acro && dessous(xi, yi)))
										libre += u / 10000.0;
								}
							}
						const MesureObj g = Mesurer(o, pre + "garde_corps_" + q.id), a = Mesurer(o, pre + "acrotere_" + q.id);
						const NkString qui = b.id + "/" + n.id + "/" + q.id;
						if (garde && libre > 0.0) {
							++gardes;
							lG += libre;
							// le garde-corps est EN DEDANS du bord (sa face extérieure sur le bord) : chaque angle saillant où deux
							// bords libres se rejoignent compte une fois l'épaisseur de moins (les angles rentrants, d'une pièce
							// en plusieurs rectangles, ne sont pas dans la maison du banc)
							nk_int32 saillants = 0;
							for (nk_size r = 0; r < q.rects.Size(); ++r)
								for (int c = 0; c < 4; ++c) {
									const double sx = c % 2 == 0 ? -1.0 : 1.0, sy = c < 2 ? -1.0 : 1.0;
									const double x = static_cast<double>(sx < 0.0 ? q.rects[r].x0 : q.rects[r].x1), y = static_cast<double>(sy < 0.0 ? q.rects[r].y0 : q.rects[r].y1);
									if (!dans(n, x - sx * 100.0, y + sy) && !dans(n, x + sx, y - sy * 100.0))
										++saillants;
								}
							const double t = Metre(NK_PLAN_GARDE_CORPS_EPAISSEUR);
							const double attendu = (libre - t * static_cast<double>(saillants)) * t * Metre(NK_PLAN_GARDE_CORPS_HAUTEUR);
							// (premier essai, sur l'axe du bord : libre × t × hauteur)
							if (!g.present || !Proche(g.volume, attendu, 0.002) || g.zMin != zb || g.zMax != zb + 2 * NK_PLAN_GARDE_CORPS_HAUTEUR)
								fauxB += NkString(" ") + qui + " : garde-corps " +
										 (g.present ? Dec(g.volume, 4) + " m³ de " + Dec(static_cast<double>(g.zMin) / 20000.0, 3) + " à " + Dec(static_cast<double>(g.zMax) / 20000.0, 3) + " m"
													: NkString("absent")) +
										 " au lieu de " + Dec(attendu, 4) + " m³ (" + Dec(libre, 2) + " m libres) ;";
							// rien ne dépasse le bord de la pièce (une pièce d'un seul rectangle)
							double vx0 = 0.0, vx1 = 0.0, vy0 = 0.0, vy1 = 0.0;
							if (g.present && q.rects.Size() == 1 && EtendueA(o, pre + "garde_corps_" + q.id, g.zMin, vx0, vx1, vy0, vy1) &&
								(vx0 < Metre(q.rects[0].x0) - 1e-6 || vx1 > Metre(q.rects[0].x1) + 1e-6 || vy0 < Metre(q.rects[0].y0) - 1e-6 || vy1 > Metre(q.rects[0].y1) + 1e-6))
								fauxB += NkString(" ") + qui + " : le garde-corps dépasse le bord de sa pièce ;";
						} else if (g.present)
							fauxB += NkString(" ") + qui + " : un garde-corps inattendu ;";
						if (acro && libre > 0.0) {
							++acros;
							lA += libre;
							const double attendu = libre * Metre(d.murExt) * Metre(NK_PLAN_ACROTERE_HAUTEUR);
							NkString mat;
							for (nk_size j = 0; j < m.objets.Size(); ++j)
								if (m.objets[j] == pre + "acrotere_" + q.id)
									mat = m.matieres[j];
							if (!a.present || !Proche(a.volume, attendu, 0.002) || a.zMin != zb + H || a.zMax != zb + H + 2 * NK_PLAN_ACROTERE_HAUTEUR || mat.Empty() ||
								!(mat == matMurs))
								fauxB += NkString(" ") + qui + " : acrotère " +
										 (a.present ? Dec(a.volume, 4) + " m³ de " + Dec(static_cast<double>(a.zMin) / 20000.0, 3) + " à " + Dec(static_cast<double>(a.zMax) / 20000.0, 3) +
														  " m, en « " + mat + " »"
													: NkString("absent")) +
										 " au lieu de " + Dec(attendu, 4) + " m³ (" + Dec(libre, 2) + " m libres), en « " + matMurs + " » ;";
						} else if (a.present)
							fauxB += NkString(" ") + qui + " : un acrotère inattendu ;";
						if (!(garde && libre > 0.0) && !(acro && libre > 0.0) && !g.present && !a.present)
							++sans;
					}
				}
			}
			const bool ok = fauxB.Empty() && gardes > 0 && acros > 0 && sans > 0;
			Verdict(ok, "formes_garde_corps_acroteres",
					ok ? NkString("") + Entier(gardes) + " garde-corps (" + Dec(lG, 2) + " m libres) et " + Entier(acros) + " acrotère(s) (" + Dec(lA, 2) +
							 " m) : volume = (longueur libre - épaisseur × angles saillants, pour le garde-corps posé en dedans) × épaisseur × hauteur, au bon niveau, matière des murs pour l'acrotère ; " +
							 Entier(sans) + " pièces couvertes ou sous un toit : sans"
					   : NkString("écarts :") + fauxB + " (" + Entier(gardes) + " garde-corps, " + Entier(acros) + " acrotère(s), " + Entier(sans) + " sans)");
		}
		// 8. (FORMES-2) LES TRAITS DE COUPE relus sur chaque plan de niveau de la maison : les deux traits (A vertical, B
		// horizontal) portent le plan de la feuille des coupes, et passent, sur la feuille, à la place que ce plan
		// donne par rapport au centre dessiné de la salle ronde du niveau : x = xc + (plan - cx) × 1000 / échelle
		{
			NkString fauxT;
			nk_int32 traits = 0;
			const NkPlanBatiment &b = d.batiments[0];
			nk_int64 planC[2] = {-1, -1};
			nk_size c0, c1;
			double echC;
			if (Page(dossier, NkString("data-coupes=\"") + b.id + "\"", c0, c1, echC))
				for (nk_size g = Chercher(dossier, "<g data-coupe=\"", c0); g < c1; g = Chercher(dossier, "<g data-coupe=\"", g + 1))
					planC[AttributDe(dossier, g, "data-coupe") == "A" ? 0 : 1] = Lu4(AttributDe(dossier, g, "data-plan"));
			for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
				const NkPlanNiveau &n = b.niveaux[in];
				nk_size p0, p1;
				double ech;
				if (!Page(dossier, NkString("data-niveau=\"") + n.id + "\" data-echelle=", p0, p1, ech)) {
					fauxT += NkString(" pas de page pour ") + n.id + " ;";
					continue;
				}
				const NkPlanForme *ref = nullptr;
				for (nk_size i = 0; i < n.formes.Size() && !ref; ++i)
					if (n.formes[i].genre == NkPlanGenreForme::NK_SALLE_CERCLE)
						ref = &n.formes[i];
				double rx = 0.0, ry = 0.0;
				bool refLu = false;
				if (ref) {
					const nk_size gF = Chercher(dossier, (NkString("<g data-forme=\"") + ref->id + "\"").CStr(), p0);
					const nk_size j = Chercher(dossier, "data-mesure=\"nu-exterieur\"", gF);
					NkVector<double> xy;
					if (gF < p1 && j < p1 && PointsDe(AttributDe(dossier, j, "points"), xy)) {
						for (nk_size k = 0; k < xy.Size(); k += 2)
							rx += xy[k], ry += xy[k + 1];
						rx /= static_cast<double>(xy.Size() / 2);
						ry /= static_cast<double>(xy.Size() / 2);
						refLu = true;
					}
				}
				for (int k = 0; k < 2; ++k) {
					const char *nom = k == 0 ? "A" : "B";
					const nk_size g = Chercher(dossier, (NkString("<g data-trait-coupe=\"") + nom + "\"").CStr(), p0);
					if (g >= p1) {
						fauxT += NkString(" ") + n.id + " : pas de trait " + nom + " ;";
						continue;
					}
					++traits;
					const nk_int64 plan = Lu4(AttributDe(dossier, g, "data-plan"));
					const nk_size l = Chercher(dossier, "<line ", g);
					const double x1 = static_cast<double>(Lu4(AttributDe(dossier, l + 1, "x1"))) / 10000.0, y1 = static_cast<double>(Lu4(AttributDe(dossier, l + 1, "y1"))) / 10000.0;
					const double x2 = static_cast<double>(Lu4(AttributDe(dossier, l + 1, "x2"))) / 10000.0, y2 = static_cast<double>(Lu4(AttributDe(dossier, l + 1, "y2"))) / 10000.0;
					// data-plan : des UNITÉS, comme sur la feuille des coupes (premier essai : / 20000, l'erreur du dessin partagée :
					// le trait à la moitié de sa coordonnée passait ; vu sur la feuille)
					const double pm = Metre(plan);
					const double attendu = !ref ? -1.0 : (k == 0 ? rx + (pm - Metre(ref->cx)) * 1000.0 / ech : ry - (pm - Metre(ref->cy)) * 1000.0 / ech);
					const double lu = k == 0 ? x1 : y1, ecartMm = lu > attendu ? lu - attendu : attendu - lu;
					const bool droit = k == 0 ? x1 == x2 : y1 == y2;
					if (plan != planC[k] || !droit || !refLu || ecartMm > 0.03)
						fauxT += NkString(" ") + n.id + " trait " + nom + " : plan " + Dec(pm, 3) + " m (feuille des coupes : " + Dec(Metre(planC[k]), 3) +
								 "), à " + Dec(lu, 2) + " mm au lieu de " + Dec(attendu, 2) + (droit ? "" : ", pas droit") + " ;";
				}
			}
			const bool ok = fauxT.Empty() && traits == 2 * static_cast<nk_int32>(b.niveaux.Size());
			Verdict(ok, "formes_traits_de_coupe",
					ok ? NkString("") + Entier(traits) + " traits sur les " + Entier(static_cast<nk_int64>(b.niveaux.Size())) +
							 " plans de niveau : le plan de la feuille des coupes, à sa place (xc + (plan - cx) × 1000 / échelle)"
					   : NkString("écarts :") + fauxT);
		}
		// 9. (FORMES-2) LE PLAN DE MASSE relu : l'aire du terrain ; l'emprise de chaque bâtiment (pièces fermées et salles de
		// son niveau le plus bas, à l'axe : rectangles, polygones à 48 côtés (N/2) r² sin(2π/N), lacet des salles
		// polygonales), écrite ET dessinée ; ses quatre reculs aux limites ; le CES = Σ emprises / aire du terrain.
		// (FORMES-4, arbitrage du coordinateur : la pratique des règlements) l'emprise écrite et le CES se prennent AU NU
		// EXTÉRIEUR (l'union des contours élargis) ; l'aire à l'axe reste vérifiée sur les pièces dessinées.
		{
			NkString fauxM;
			nk_int32 bats = 0;
			double somme = 0.0, ces = -1.0;
			nk_size p0, p1;
			double ech;
			if (!d.aTerrain || !Page(dossier, "data-masse=\"1\"", p0, p1, ech))
				fauxM = " pas de plan de masse ;";
			else {
				const double k2 = (ech / 1000.0) * (ech / 1000.0);
				const double L = Metre(d.terrain.largeur), P = Metre(d.terrain.profondeur);
				const nk_size jt = Chercher(dossier, "data-mesure=\"terrain\"", p0);
				const double at = jt < p1 ? AireMm2(AttributDe(dossier, jt, "points")) * k2 : -1.0;
				if (!Proche(at, L * P, 0.001))
					fauxM += NkString(" terrain ") + Dec(at, 2) + " m² au lieu de " + Dec(L * P, 2) + " ;";
				double s, c;
				SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_TOUR), s, c);
				for (nk_size ib = 0; ib < d.batiments.Size(); ++ib) {
					const NkPlanBatiment &b = d.batiments[ib];
					if (b.niveaux.Size() == 0)
						continue;
					nk_size bas = 0;
					for (nk_size in = 1; in < b.niveaux.Size(); ++in)
						if (b.niveaux[in].z < b.niveaux[bas].z)
							bas = in;
					const NkPlanNiveau &n = b.niveaux[bas];
					double E = 0.0, x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
					auto etendre = [&](double x, double y) {
						x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
					};
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						if (q.type == "vide" || NkPlanTypeOuvert(d, q.type))
							continue;
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &r = q.rects[k];
							E += Metre(r.x1 - r.x0) * Metre(r.y1 - r.y0);
							etendre(Metre(r.x0), Metre(r.y0));
							etendre(Metre(r.x1), Metre(r.y1));
						}
					}
					for (nk_size i = 0; i < n.formes.Size(); ++i) {
						const NkPlanForme &f = n.formes[i];
						if (NkPlanTypeOuvert(d, f.type))
							continue;
						if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE) {
							const double r = Metre(f.r);
							E += static_cast<double>(NK_PLAN_SEGMENTS_TOUR) / 2.0 * r * r * s;
							etendre(Metre(f.cx) - r, Metre(f.cy) - r);
							etendre(Metre(f.cx) + r, Metre(f.cy) + r);
						} else if (f.genre == NkPlanGenreForme::NK_SALLE_POLY) {
							double a = 0.0;
							for (nk_size k = 0; k < f.points.Size(); ++k) {
								const NkPlanPoint &u = f.points[k], &v = f.points[(k + 1) % f.points.Size()];
								a += Metre(u.x) * Metre(v.y) - Metre(v.x) * Metre(u.y);
								etendre(Metre(u.x), Metre(u.y));
							}
							E += a < 0.0 ? -a / 2.0 : a / 2.0;
						}
					}
					if (E <= 0.0)
						continue;
					++bats;
					const nk_size g = Chercher(dossier, (NkString("<g data-batiment=\"") + b.id + "\" data-emprise=").CStr(), p0);
					if (g >= p1) {
						fauxM += NkString(" ") + b.id + " : pas d'emprise ;";
						continue;
					}
					const double ecrite = static_cast<double>(Lu4(AttributDe(dossier, g, "data-emprise"))) / 10000.0;
					// (FORMES-2 : écrite et dessinée = E, l'aire à l'axe, toutes les pièces du groupe sommées)
					// (FORMES-4) les pièces et salles dessinées à l'axe (sans `data-nu`) font toujours E ; l'union des
					// contours `data-nu` fait l'emprise au nu extérieur, comparée plus bas à celle du banc
					double dessinee = 0.0;
					NkVector<NkVector<double>> dessinNu; // mm de feuille
					const nk_size gf = Chercher(dossier, "</g>", g);
					for (nk_size j = Chercher(dossier, "<polygon ", g); j < gf; j = Chercher(dossier, "<polygon ", j + 1)) {
						if (AttributDe(dossier, j + 1, "data-nu").Empty()) {
							dessinee += AireMm2(AttributDe(dossier, j + 1, "points")) * k2;
							continue;
						}
						NkVector<double> pts;
						(void)PointsDe(AttributDe(dossier, j + 1, "points"), pts);
						dessinNu.PushBack(pts);
					}
					if (!Proche(dessinee, E, 0.01))
						fauxM += NkString(" ") + b.id + " : pièces dessinées à l'axe " + Dec(dessinee, 3) + " m² au lieu de " + Dec(E, 3) + " ;";
					const char *noms[4] = {"ouest", "est", "sud", "nord"};
					// (FORMES-2 : les reculs depuis l'englobant à l'axe des murs, att = {x0, L - x1, y0, P - y1})
					// (FORMES-3) LE VRAI CONTOUR, au nu extérieur : pièces élargies du demi-mur extérieur, cercles de rayon
					// r + d, polygones décalés de d vers le dehors (sommet + d (n1 + n2) / (1 + n1.n2), n : les normales
					// sortantes des deux côtés) ; recul = l'écart de la limite au contour ; la cote PART DU CONTOUR
					struct Seg {
						double ax, ay, bx, by;
					};
					NkVector<Seg> segs;
					NkVector<NkVector<double>> nu; // (FORMES-4) les mêmes contours en polygones (m), pour l'emprise
					NkVector<double> cercles;	   // cx, cy, R
					double ox0 = 1e30, ox1 = -1e30, oy0 = 1e30, oy1 = -1e30;
					auto etendreO = [&](double x, double y) {
						ox0 = x < ox0 ? x : ox0;
						ox1 = x > ox1 ? x : ox1;
						oy0 = y < oy0 ? y : oy0;
						oy1 = y > oy1 ? y : oy1;
					};
					const double eM = Metre(d.murExt) / 2.0;
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						if (q.type == "vide" || NkPlanTypeOuvert(d, q.type))
							continue;
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const double ax = Metre(q.rects[k].x0) - eM, ay = Metre(q.rects[k].y0) - eM, bx = Metre(q.rects[k].x1) + eM, by = Metre(q.rects[k].y1) + eM;
							segs.PushBack(Seg{ax, ay, bx, ay});
							segs.PushBack(Seg{bx, ay, bx, by});
							segs.PushBack(Seg{bx, by, ax, by});
							segs.PushBack(Seg{ax, by, ax, ay});
							etendreO(ax, ay);
							etendreO(bx, by);
							const double r4[8] = {ax, ay, bx, ay, bx, by, ax, by};
							NkVector<double> v4;
							for (int im = 0; im < 8; ++im)
								v4.PushBack(r4[im]);
							nu.PushBack(v4);
						}
					}
					for (nk_size i = 0; i < n.formes.Size(); ++i) {
						const NkPlanForme &f = n.formes[i];
						if (NkPlanTypeOuvert(d, f.type))
							continue;
						const double dE = DemiEp(d, f);
						if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE) {
							const double R = Metre(f.r) + dE;
							cercles.PushBack(Metre(f.cx));
							cercles.PushBack(Metre(f.cy));
							cercles.PushBack(R);
							etendreO(Metre(f.cx) - R, Metre(f.cy) - R);
							etendreO(Metre(f.cx) + R, Metre(f.cy) + R);
							// l'emprise : le 48-gone de la salle au nu extérieur, sommets sur le cercle de rayon r + d
							NkVector<double> c48;
							for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k) {
								double sk, ck;
								SinCosB(2.0 * kPiB * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR), sk, ck);
								c48.PushBack(Metre(f.cx) + R * ck);
								c48.PushBack(Metre(f.cy) + R * sk);
							}
							nu.PushBack(c48);
						} else if (f.genre == NkPlanGenreForme::NK_SALLE_POLY) {
							const nk_size np = f.points.Size();
							double A = 0.0;
							for (nk_size k = 0; k < np; ++k)
								A += Metre(f.points[k].x) * Metre(f.points[(k + 1) % np].y) - Metre(f.points[(k + 1) % np].x) * Metre(f.points[k].y);
							NkVector<double> ox, oy;
							for (nk_size k = 0; k < np; ++k) {
								const NkPlanPoint &pa = f.points[(k + np - 1) % np], &pb = f.points[k], &pc = f.points[(k + 1) % np];
								const double e1x = Metre(pb.x - pa.x), e1y = Metre(pb.y - pa.y), e2x = Metre(pc.x - pb.x), e2y = Metre(pc.y - pb.y);
								const double l1 = RacineB(e1x * e1x + e1y * e1y), l2 = RacineB(e2x * e2x + e2y * e2y);
								const double sg = A > 0.0 ? 1.0 : -1.0; // sens trigonométrique : la normale sortante est (ey, -ex)
								const double n1x = sg * e1y / l1, n1y = -sg * e1x / l1, n2x = sg * e2y / l2, n2y = -sg * e2x / l2;
								const double kk = dE / (1.0 + n1x * n2x + n1y * n2y);
								ox.PushBack(Metre(pb.x) + kk * (n1x + n2x));
								oy.PushBack(Metre(pb.y) + kk * (n1y + n2y));
								etendreO(ox[k], oy[k]);
							}
							NkVector<double> pn;
							for (nk_size k = 0; k < np; ++k) {
								segs.PushBack(Seg{ox[k], oy[k], ox[(k + 1) % np], oy[(k + 1) % np]});
								pn.PushBack(ox[k]);
								pn.PushBack(oy[k]);
							}
							nu.PushBack(pn);
						}
					}
					// (FORMES-4) L'EMPRISE AU NU EXTÉRIEUR : l'union de ces contours, par bandes régulières de 0,5 mm (le
					// produit : tranches exactes) ; écrite à 0,002 m² près (les sommets du 48-gone arrondis à la demi-unité),
					// dessinée (union des polygones `data-nu`, ramenée en m²) à 1 % ; le CES la suit
					const double Enu = AireUnionBandes(nu, 0.0005);
					const double dessineeNu = AireUnionBandes(dessinNu, 0.005) * k2;
					somme += Enu;
					if ((ecrite > Enu ? ecrite - Enu : Enu - ecrite) > 0.002 || !Proche(dessineeNu, Enu, 0.01))
						fauxM += NkString(" ") + b.id + " : emprise écrite " + Dec(ecrite, 3) + " m², dessinée " + Dec(dessineeNu, 3) + " au lieu de " + Dec(Enu, 3) +
								 " (au nu extérieur ; à l'axe : " + Dec(E, 3) + ") ;";
					auto surContour = [&](double px, double py) { // l'écart (m) du point au contour le plus proche
						double best = 1e30;
						for (nk_size i = 0; i < segs.Size(); ++i) {
							const Seg &sg = segs[i];
							const double vx = sg.bx - sg.ax, vy = sg.by - sg.ay, l2 = vx * vx + vy * vy;
							double u = l2 > 0.0 ? ((px - sg.ax) * vx + (py - sg.ay) * vy) / l2 : 0.0;
							u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
							const double dx = px - (sg.ax + u * vx), dy = py - (sg.ay + u * vy), dd = RacineB(dx * dx + dy * dy);
							best = dd < best ? dd : best;
						}
						for (nk_size i = 0; i + 2 < cercles.Size(); i += 3) {
							const double dx = px - cercles[i], dy = py - cercles[i + 1], r = RacineB(dx * dx + dy * dy) - cercles[i + 2];
							best = (r < 0.0 ? -r : r) < best ? (r < 0.0 ? -r : r) : best;
						}
						return best;
					};
					// l'origine de la feuille : le premier sommet du polygone du terrain est son coin (0, 0)
					NkVector<double> txy;
					(void)PointsDe(AttributDe(dossier, jt, "points"), txy);
					const double att[4] = {ox0, L - ox1, oy0, P - oy1};
					for (int k = 0; k < 4; ++k) {
						const nk_size j = Chercher(dossier, (NkString("<g data-recul=\"") + noms[k] + "\" data-batiment=\"" + b.id + "\"").CStr(), p0);
						const double lu = j < p1 ? static_cast<double>(Lu4(AttributDe(dossier, j, "data-valeur"))) / 10000.0 : -1.0;
						if ((lu > att[k] ? lu - att[k] : att[k] - lu) > 0.0002)
							fauxM += NkString(" ") + b.id + " : recul " + noms[k] + " " + Dec(lu, 3) + " m au lieu de " + Dec(att[k], 3) + " ;";
						// le bout de la cote côté bâtiment (ouest, sud : le second ; est, nord : le premier), ramené au plan
						const nk_size l = j < p1 ? Chercher(dossier, "<line ", j) : p1;
						if (l >= p1 || txy.Size() < 2) {
							fauxM += NkString(" ") + b.id + " : cote du recul " + noms[k] + " absente ;";
							continue;
						}
						const bool second = k == 0 || k == 2;
						const double mx = static_cast<double>(Lu4(AttributDe(dossier, l + 1, second ? "x2" : "x1"))) / 10000.0;
						const double my = static_cast<double>(Lu4(AttributDe(dossier, l + 1, second ? "y2" : "y1"))) / 10000.0;
						const double px = (mx - txy[0]) * ech / 1000.0, py = (txy[1] - my) * ech / 1000.0;
						const double ecartC = surContour(px, py);
						if (ecartC > 0.01)
							fauxM += NkString(" ") + b.id + " : la cote du recul " + noms[k] + " part de (" + Dec(px, 2) + ", " + Dec(py, 2) + "), à " + Dec(ecartC, 3) +
									 " m du contour ;";
					}
				}
				const nk_size jc = Chercher(dossier, "data-ces=\"", p0);
				ces = jc < p1 ? static_cast<double>(Lu4(AttributDe(dossier, jc, "data-ces"))) / 10000.0 : -1.0;
				const double cesA = somme / (L * P);
				if ((ces > cesA ? ces - cesA : cesA - ces) > 0.0001)
					fauxM += NkString(" CES ") + Dec(ces, 4) + " au lieu de " + Dec(cesA, 4) + " ;";
			}
			const bool ok = fauxM.Empty() && bats > 0;
			Verdict(ok, "formes_plan_de_masse",
					ok ? NkString("terrain = largeur × profondeur ; ") + Entier(bats) + " emprises (" + Dec(somme, 2) +
							 " m² au nu extérieur, écrites et dessinées = union des contours élargis par bandes régulières ; à l'axe : rectangles + (N/2) r² sin(2π/N) + lacet) ; reculs aux quatre limites depuis le contour au nu extérieur (cercles r + d, polygones décalés), chaque cote partant du contour ; CES " + Dec(ces, 4) + " = Σ emprises / terrain"
					   : NkString("écarts :") + fauxM);
		}
		// 10. (FORMES-3) LE CÔTÉ DE LA RUE : le polygone `data-rue` du plan de masse, ramené au plan par le coin (0, 0) du
		// terrain, couvre exactement la bande attendue (côté, largeur « rue », segment « de a a b » ou toute la limite).
		// Sur la maison des formes (sud par défaut, rien d'écrit) puis sur la même avec « cote_rue est de 4 a 20 » :
		// relue, réécrite à l'identique, la rue à l'est sur 16 m.
		{
			NkString fauxR;
			nk_int32 rues = 0;
			auto verifierRue = [&](const NkPlanDocument &doc, const NkString &dos, const char *quoi) {
				nk_size q0, q1;
				double eh;
				if (!Page(dos, "data-masse=\"1\"", q0, q1, eh)) {
					fauxR += NkString(" ") + quoi + " : pas de plan de masse ;";
					return;
				}
				const NkPlanTerrain &t = doc.terrain;
				const NkString cote = t.coteRue.Empty() ? NkString("sud") : t.coteRue;
				const bool selonX = cote == "sud" || cote == "nord";
				const double a = t.aSegmentRue ? Metre(t.rueDe) : 0.0, z = t.aSegmentRue ? Metre(t.rueA) : Metre(selonX ? t.largeur : t.profondeur);
				const double w = Metre(t.rue), L = Metre(t.largeur), P = Metre(t.profondeur);
				const double ax = cote == "sud" || cote == "nord" ? a : (cote == "ouest" ? -w : L), bx = cote == "sud" || cote == "nord" ? z : (cote == "ouest" ? 0.0 : L + w);
				const double ay = selonX ? (cote == "sud" ? -w : P) : a, by = selonX ? (cote == "sud" ? 0.0 : P + w) : z;
				NkVector<double> txy, rxy;
				const nk_size jt = Chercher(dos, "data-mesure=\"terrain\"", q0), jr = Chercher(dos, (NkString("data-rue=\"") + cote + "\"").CStr(), q0);
				if (jt >= q1 || jr >= q1 || !PointsDe(AttributDe(dos, jt, "points"), txy) || !PointsDe(AttributDe(dos, jr, "points"), rxy)) {
					fauxR += NkString(" ") + quoi + " : pas de rue « " + cote + " » sur le plan de masse ;";
					return;
				}
				++rues;
				double x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
				for (nk_size k = 0; k + 1 < rxy.Size(); k += 2) {
					const double px = (rxy[k] - txy[0]) * eh / 1000.0, py = (txy[1] - rxy[k + 1]) * eh / 1000.0;
					x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
				}
				const double tol = 0.02;
				auto loin = [tol](double u, double v) { return (u > v ? u - v : v - u) > tol; };
				if (loin(x0, ax) || loin(x1, bx) || loin(y0, ay) || loin(y1, by))
					fauxR += NkString(" ") + quoi + " : rue de (" + Dec(x0, 2) + ", " + Dec(y0, 2) + ") à (" + Dec(x1, 2) + ", " + Dec(y1, 2) + ") au lieu de (" + Dec(ax, 2) +
							 ", " + Dec(ay, 2) + ") à (" + Dec(bx, 2) + ", " + Dec(by, 2) + ") ;";
			};
			verifierRue(d, dossier, "la maison des formes");
			// la même, la rue à l'est sur un segment
			const NkString base(kFormes);
			const nk_size j = Chercher(base, "rue 6 nord 0\n", 0);
			NkString variante = NkString(base.CStr(), j) + "rue 6 nord 0 cote_rue est de 4 a 20\n" + NkString(base.CStr() + j + 13);
			NkPlanDocument dv, dv2;
			NkPlanErreur ev;
			if (j >= base.Length() || !LireTexte(variante.CStr(), dv, ev))
				fauxR += NkString(" la variante est refusée : ") + ev.message + " ;";
			else {
				NkString ou;
				const NkString tv = NkPlanEcrire(dv);
				if (!(tv == variante) || !NkPlanLire(tv.CStr(), tv.Length(), dv2, ev) || !NkPlanEgaux(dv, dv2, ou))
					fauxR += NkString(" la variante n'est pas réécrite à l'identique ") + ou + " ;";
				verifierRue(dv, NkPlanHtmlDossier(dv), "la variante à l'est");
			}
			const bool ok = fauxR.Empty() && rues == 2;
			Verdict(ok, "formes_cote_de_la_rue",
					ok ? NkString("la rue au sud par défaut (rien d'écrit), puis « cote_rue est de 4 a 20 » : relue, réécrite à l'identique, la bande dessinée = côté, largeur et segment")
					   : NkString("écarts :") + fauxR);
		}
		// 11. (FORMES-3) LA HAUTEUR DES ACROTÈRES réglée par le plan : une pièce seule de 4 × 5 m (murs de 0,20 m) avec
		// « acrotere 1.2 » : acrotère = 2 (4 + 5) × 0,20 × 1,20 = 4,32 m³, du haut des murs à 1,20 m au-dessus ; avec
		// « acrotere 0 » : aucun ; sans la ligne : le défaut, 2 (4 + 5) × 0,20 × 0,50 = 1,80 m³. Chacun réécrit à l'identique.
		{
			NkString fauxA;
			const char *kTete = "nkplan 3\nmurs ext 0.2 int 0.12\n";
			const char *kCorps = "batiment b \"Le cube\"\n  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n    piece p sejour \"Pièce\" rect 0 0 4 5\n";
			const char *lignes[3] = {"acrotere 1.2\n", "acrotere 0\n", ""};
			const char *nomsL[3] = {"acrotere 1.2", "acrotere 0", "sans la ligne"};
			const double attendus[3] = {2.0 * (4.0 + 5.0) * 0.2 * 1.2, 0.0, 2.0 * (4.0 + 5.0) * 0.2 * 0.5};
			const nk_int64 hauts[3] = {12000, 0, NK_PLAN_ACROTERE_HAUTEUR};
			double lus[3] = {-1.0, -1.0, -1.0};
			for (int k = 0; k < 3; ++k) {
				const NkString texte = NkString(kTete) + lignes[k] + kCorps;
				NkPlanDocument da;
				NkPlanErreur ea;
				if (!LireTexte(texte.CStr(), da, ea)) {
					fauxA += NkString(" « ") + nomsL[k] + " » refusé : " + ea.message + " ;";
					continue;
				}
				if (!(NkPlanEcrire(da) == texte))
					fauxA += NkString(" « ") + nomsL[k] + " » n'est pas réécrit à l'identique ;";
				NkPlanMaquette ma;
				NkPlanMaquetteConstruire(da, ma);
				ObjLu oa;
				NkString erra;
				if (!LireObjTexte(NkPlanMaquetteObj(da, ma), oa, erra)) {
					fauxA += NkString(" OBJ illisible ;");
					continue;
				}
				const MesureObj ac = Mesurer(oa, "b_n0_acrotere_p");
				lus[k] = ac.present ? ac.volume : 0.0;
				const bool bon = attendus[k] == 0.0 ? !ac.present
													: ac.present && Proche(ac.volume, attendus[k], 0.001) && ac.zMin == 2 * 30000 && ac.zMax == 2 * 30000 + 2 * hauts[k];
				if (!bon)
					fauxA += NkString(" « ") + nomsL[k] + " » : acrotère " + (ac.present ? Dec(ac.volume, 4) + " m³" : NkString("absent")) + " au lieu de " +
							 Dec(attendus[k], 4) + " m³ ;";
			}
			const bool ok = fauxA.Empty();
			Verdict(ok, "formes_hauteur_acrotere",
					ok ? NkString("« acrotere 1.2 » : ") + Dec(lus[0], 2) + " m³ ; « acrotere 0 » : aucun ; sans la ligne : " + Dec(lus[2], 2) +
							 " m³ (le défaut) = 2 (a + b) × épaisseur × hauteur ; réécrits à l'identique"
					   : NkString("écarts :") + fauxA);
		}
		// 12. (FORMES-4) L'EMPRISE AU NU EXTÉRIEUR, À LA MAIN (sans le calcul par bandes de la section 9) : un terrain de
		// 30 × 20 m ; deux pièces voisines 2..6 et 6..10 × 2..6, une salle carrée 2..8 × 6..10 collée au nord, une salle
		// ronde de rayon 3 à l'écart ; murs extérieurs de 0,20 m (demi-mur d = 0,10). Au nu extérieur : la bande des pièces
		// 8,2 × 4,2 = 34,44, la salle 6,2 × 4,2 = 26,04 moins leur recouvrement sur le mur commun 6,2 × 0,2 = 1,24, la ronde
		// (48/2) 3,1² sin(2π/48) ; le CES = emprise / 600. À l'axe on aurait 32 + 24 + (48/2) 3² sin(2π/48).
		{
			NkString fauxE;
			const char *kTexte = "nkplan 3\n"
								 "terrain largeur 30 profondeur 20 rue 5 nord 0\n"
								 "murs ext 0.2 int 0.12\n"
								 "batiment b \"Deux pièces et deux salles\"\n"
								 "  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n"
								 "    piece a sejour \"A\" rect 2 2 6 6\n"
								 "    piece c bureau \"C\" rect 6 2 10 6\n"
								 "    forme k salle sejour \"Carrée\" poly 2 6 8 6 8 10 2 10\n"
								 "    forme r salle bureau \"Ronde\" cercle 20 10 3\n";
			double s48, c48;
			SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_TOUR), s48, c48);
			const double ronde = static_cast<double>(NK_PLAN_SEGMENTS_TOUR) / 2.0 * 3.1 * 3.1 * s48;
			const double attendu = 8.2 * 4.2 + 6.2 * 4.2 - 6.2 * 0.2 + ronde;
			const double axe = 32.0 + 24.0 + static_cast<double>(NK_PLAN_SEGMENTS_TOUR) / 2.0 * 9.0 * s48;
			double lue = -1.0, ces = -1.0;
			NkPlanDocument de;
			NkPlanErreur ee;
			if (!LireTexte(kTexte, de, ee))
				fauxE = NkString(" plan refusé : ") + ee.message + " ;";
			else {
				const NkString dos = NkPlanHtmlDossier(de);
				nk_size q0, q1;
				double eh;
				if (!Page(dos, "data-masse=\"1\"", q0, q1, eh))
					fauxE = " pas de plan de masse ;";
				else {
					const nk_size g = Chercher(dos, "<g data-batiment=\"b\" data-emprise=", q0);
					const nk_size jc = Chercher(dos, "data-ces=\"", q0);
					lue = g < q1 ? static_cast<double>(Lu4(AttributDe(dos, g, "data-emprise"))) / 10000.0 : -1.0;
					ces = jc < q1 ? static_cast<double>(Lu4(AttributDe(dos, jc, "data-ces"))) / 10000.0 : -1.0;
					if ((lue > attendu ? lue - attendu : attendu - lue) > 0.002)
						fauxE += NkString(" emprise ") + Dec(lue, 4) + " m² au lieu de " + Dec(attendu, 4) + " (à l'axe : " + Dec(axe, 4) + ") ;";
					if ((ces > attendu / 600.0 ? ces - attendu / 600.0 : attendu / 600.0 - ces) > 0.0001)
						fauxE += NkString(" CES ") + Dec(ces, 4) + " au lieu de " + Dec(attendu / 600.0, 4) + " ;";
				}
			}
			const bool ok = fauxE.Empty();
			Verdict(ok, "formes_emprise_au_nu",
					ok ? NkString("emprise ") + Dec(lue, 4) + " m² = 8,2 × 4,2 + 6,2 × 4,2 - 6,2 × 0,2 (le mur commun compté une fois) + (48/2) 3,1² sin(2π/48) ; à l'axe : " +
							 Dec(axe, 4) + " ; CES " + Dec(ces, 4) + " = emprise / 600"
					   : NkString("écarts :") + fauxE);
		}
		// 13. (FORMES-4) LES CONTRÔLES DU MODE --fichier CONNAISSENT LES FORMES : ceux que lance « --fichier ... --dessin »
		// (VerifierDessin, VerifierVues), passés sur la maison des formes, passent ; une forme que le plan ne dessine pas
		// (« forme_plan_ignore ») ou que les façades oublient (« forme_facade_ignoree ») les fait rougir.
		{
			NkString detailD, detailV, releve;
			nk_size lues = 0;
			const bool okD = VerifierDessin(d, detailD, lues);
			NkPlanMaquette mv;
			NkPlanMaquetteConstruire(d, mv);
			const bool okV = VerifierVues(d, mv, NkPlanMaquetteObj(d, mv), detailV, releve);
			const bool ok = okD && okV && lues > 0;
			Verdict(ok, "formes_controles_du_mode_fichier",
					ok ? NkString("DESSIN : ") + Entier(static_cast<nk_int64>(lues)) + " surfaces relues (pièces et salles), formes, ouvertures courbes et portes comptées ; VUES : " + releve
					   : NkString("écarts :") + (okD ? NkString() : NkString(" DESSIN") + detailD) + (okV ? NkString() : NkString(" VUES") + detailV));
		}
		const char *sortie = env::GetEnvVar("NK_PLAN_FORMES_EXEMPLE"); // base : <base>.nkplan, .html, .obj, .mtl
		if (sortie && sortie[0]) {
			const NkString mtllib = NomDeBase(sortie) + ".mtl";
			const bool e1 = EcrireTexte((NkString(sortie) + ".nkplan").CStr(), NkPlanEcrire(d));
			const bool e2 = EcrireTexte((NkString(sortie) + ".html").CStr(), dossier);
			const bool e3 = EcrireTexte((NkString(sortie) + ".obj").CStr(), NkPlanMaquetteObj(d, m, mtllib.CStr()));
			const bool e4 = EcrireTexte((NkString(sortie) + ".mtl").CStr(), NkPlanMaquetteMtl(m));
			Verdict(e1 && e2 && e3 && e4, "formes_exemple_ecrit", NkString(sortie) + ".nkplan, .html, .obj et .mtl");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// Le mode fichier : un plan réel, relu, réécrit, mesuré (ses chiffres ne vont dans aucun banc livré)
	// ---------------------------------------------------------------------------------------------------------------
	int ModeFichier(const char *chemin, const char *sortie, const char *dessin, const char *maquette) {
		NkPlanDocument d, d2;
		NkPlanErreur e;
		if (!NkPlanLireFichier(chemin, d, e)) {
			Dire(NkString("REFUS ") + e.message);
			return 2;
		}
		int rc = 0;
		const NkString t1 = NkPlanEcrire(d);
		NkString ou;
		const bool relu = NkPlanLire(t1.CStr(), t1.Length(), d2, e);
		const bool egaux = relu && NkPlanEgaux(d, d2, ou);
		const bool stable = relu && NkPlanEcrire(d2) == t1;
		Dire(NkString(egaux && stable ? "ALLER-RETOUR OK" : "ALLER-RETOUR ROUGE") + (ou.Empty() ? NkString() : NkString(" (") + ou + ")"));
		if (!(egaux && stable))
			rc = 1;
		// le texte canonique est-il celui du fichier ?
		const NkVector<nk_uint8> brut = NkFile::ReadAllBytes(chemin);
		bool identique = brut.Size() == t1.Length();
		for (nk_size i = 0; identique && i < brut.Size(); ++i)
			identique = static_cast<char>(brut[i]) == t1.CStr()[i];
		Dire(NkString("FORME CANONIQUE ") + (identique ? "oui (le fichier est exactement ce que NKPlan écrit)" : "non"));
		for (nk_size b = 0; b < d.batiments.Size(); ++b)
			for (nk_size in = 0; in < d.batiments[b].niveaux.Size(); ++in) {
				const NkPlanNiveau &n = d.batiments[b].niveaux[in];
				NkVector<nk_int64> S;
				NkPlanSurfaces(d, n, S);
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					Dire(NkString("surface ") + n.id + " " + n.pieces[i].id + " " + NkPlanQuartsTexte(S[i]));
			}
		NkVector<NkPlanEcart> E;
		NkString resume;
		NkPlanVerifierPieces(d, E, resume);
		for (nk_size i = 0; i < E.Size(); ++i)
			Dire(NkString("ECART ") + E[i].regle + " " + E[i].phrase);
		Dire(NkString(E.Empty() ? "REGLES OK " : "REGLES ROUGE ") + resume);
		if (sortie) {
			const bool ok = NkPlanEcrireFichier(sortie, d);
			Dire(NkString(ok ? "ECRIT " : "ECRITURE IMPOSSIBLE ") + sortie);
			if (!ok)
				rc = 1;
		}
		if (dessin) {
			NkString detail;
			nk_size lues = 0;
			const bool ok = VerifierDessin(d, detail, lues);
			Dire(NkString(ok ? "DESSIN OK " : "DESSIN ROUGE ") + Entier(static_cast<nk_int64>(lues)) +
				 " surfaces écrites relues" + (ok ? NkString(", égales aux surfaces calculées") : NkString(" ; écarts :") + detail));
			// (23/12) les façades et les coupes du dossier, relues
			NkPlanMaquette mv;
			NkPlanMaquetteConstruire(d, mv);
			NkString dv, releve;
			const bool okV = VerifierVues(d, mv, NkPlanMaquetteObj(d, mv), dv, releve);
			Dire(NkString(okV ? "VUES OK " : "VUES ROUGE ") + releve + (okV ? NkString(" ; hauteurs = plan et OBJ, ouvertures = plan") : NkString(" ; écarts :") + dv));
			if (!okV)
				rc = 1;
			const NkString h = NkPlanHtmlDossier(d);
			NkVector<nk_uint8> o;
			o.Resize(h.Length());
			for (nk_size i = 0; i < h.Length(); ++i)
				o[i] = static_cast<nk_uint8>(h.CStr()[i]);
			const bool ecrit = NkFile::WriteAllBytes(dessin, o);
			Dire(NkString(ecrit ? "DOSSIER HTML " : "DOSSIER HTML IMPOSSIBLE ") + dessin);
			if (!ok || !ecrit)
				rc = 1;
		}
		if (maquette) {
			NkPlanMaquette m;
			NkPlanMaquetteConstruire(d, m);
			const NkString obj = NkPlanMaquetteObj(d, m, (NomDeBase(maquette) + ".mtl").CStr());
			NkString detail, matieres;
			nk_int64 total6 = 0;
			const bool ok = VerifierMaquette(d, m, obj, detail, total6);
			MatieresDistinctes(m, matieres);
			Dire(NkString(ok ? "MAQUETTE OK " : "MAQUETTE ROUGE ") + Entier(static_cast<nk_int64>(m.boites.Size())) + " boîtes, " +
				 Entier(m.ouvertures) + " ouvertures percées (par niveau dans l'OBJ : " + ouverturesParNiveau + Entier(m.vitrages) + " vitrages)" +
				 (ok ? NkString(" ; murs = calcul à chaque niveau ; maillage fermé ; façades sans rainure, aucun toit ouvert ; ") + matieres
					 : NkString(" ; écarts :") + detail));
			for (nk_size i = 0; i < m.sansMur.Size(); ++i)
				Dire(NkString("SANS MUR ") + m.sansMur[i]);
			const bool e1 = EcrireTexte((NkString(maquette) + ".obj").CStr(), obj);
			const bool e2 = EcrireTexte((NkString(maquette) + "_vues.html").CStr(), NkPlanMaquetteVues(d, m));
			const bool e3 = EcrireTexte((NkString(maquette) + ".mtl").CStr(), NkPlanMaquetteMtl(m));
			Dire(NkString(e1 && e2 && e3 ? "MAQUETTE ECRITE " : "MAQUETTE IMPOSSIBLE ") + maquette + ".obj (et .mtl)");
			if (!ok || !e1 || !e2 || !e3)
				rc = 1;
		}
		return rc;
	}
} // namespace

int main(int argc, char **argv) {
	const char *fichier = nullptr, *sortie = nullptr, *dessin = nullptr, *maquette = nullptr;
	for (int i = 1; i + 1 < argc; ++i) {
		const NkString a(argv[i]);
		if (a == "--fichier")
			fichier = argv[++i];
		else if (a == "--ecrire")
			sortie = argv[++i];
		else if (a == "--dessin")
			dessin = argv[++i];
		else if (a == "--maquette") // `--maquette <base>` : <base>.obj et <base>_vues.html
			maquette = argv[++i];
	}
	if (fichier)
		return ModeFichier(fichier, sortie, dessin, maquette);
	Dire("NKPlanBanc : le format .nkplan, les surfaces nettes, le contrôle « pieces » (maison inventée)");
	BancAllerRetour();
	BancRefus();
	BancSurfaces();
	BancRegles();
	BancDessin();
	BancMaquette();
	BancVues();
	BancVersion2();
	BancHauteurMur();
	BancUsages();
	BancFormes();
	Dire(NkString("BILAN : ") + Entier(gOk) + " OK, " + Entier(gRouge) + " ROUGE");
	return gRouge == 0 ? 0 : 1;
}
