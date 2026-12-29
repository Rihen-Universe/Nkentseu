// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlanBanc — le banc du cœur de NKPlan (étape 1 : le format, les surfaces nettes, le contrôle « pieces »).
//
//   NKPlanBanc                      les bancs sur une maison INVENTÉE (jamais un plan réel) ; code 0 si tout passe
//   NKPlanBanc --fichier <f.nkplan> [--ecrire <sortie.nkplan>]
//                                   relit un plan, prouve son aller-retour, écrit ses surfaces nettes pièce par pièce
//                                   et les écarts aux règles (pour comparer un plan à son dossier d'origine)
// Les contre-épreuves : NK_PLAN_MUTATION=<nom> (voir NkPlanMutation) doit rendre ce banc ROUGE
// (banc/contre_epreuves.sh).
// =============================================================================
#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRules.h"
#include "NKPlan/NkPlanDrawing.h"
#include "NKPlan/NkPlanModel.h"
#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanShapes.h" // (FORMES-2) les côtés d'une salle polygonale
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
	void Say(const NkString &s) {
		const NkString t = s + "\n";
#if defined(_WIN32)
		HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
		if (h == nullptr || h == INVALID_HANDLE_VALUE)
			return;
		DWORD written = 0;
		WriteFile(h, t.CStr(), static_cast<DWORD>(t.Length()), &written, nullptr);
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

	int gOk = 0, gRed = 0;

	void Verdict(bool ok, const char *name, const NkString &detail) {
		if (ok)
			++gOk;
		else
			++gRed;
		Say(NkString(ok ? "OK     " : "ROUGE  ") + name + (detail.Empty() ? NkString() : NkString(" : ") + detail));
	}

	bool Contains(const NkString &s, const char *f) {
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

	nk_size Length(const char *s) {
		nk_size n = 0;
		while (s[n])
			++n;
		return n;
	}

	NkString Integer(nk_int64 v) {
		return NkPlanNumberText(v * NK_PLAN_UNITS_PER_METER);
	}

	/// Un entier écrit chiffre par chiffre, pour les grands nombres (les volumes en 6 × demi-unités cubes) : Entier
	/// les multiplie par 10 000 et déborde au-delà de 9,2e14 (vu le 23/12 : « murs -840514407370955.1616 »).
	NkString Raw(nk_int64 v) {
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
	const char *kHouse =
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
		"    porte battant entre sejour dehors mur h pos 5 centre 8 largeur 1 vers sejour charniere max nom \"entrée "
		"\\\"famille\\\"\" cle\n"
		"    porte coulissante entre deg sdb mur v pos 13 centre 12 largeur 0.8\n"
		"    porte battant entre deg wc mur h pos 11 centre 14 largeur 0.7 vers wc charniere min\n"
		"    porte baie entre sejour ter mur h pos 13 centre 8 largeur 2.4 public\n"
		"    fenetre ch mur v pos 15 centre 7 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors nom \"fenêtre de la "
		"chambre\"\n"
		"    fenetre sejour mur v pos 5 centre 9 largeur 2 allege 0.4 hauteur 1.8 vers dehors\n"
		// (23/12) des fenêtres au sud et aux étages : une maison de trois niveaux sans fenêtres n'était pas crédible
		// (vu sur le rendu de la maquette dans NKCraft)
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
	struct Expected {
			const char *level, *room;
			nk_int64 width, depth; ///< le rectangle net, en dix-millièmes de mètre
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
	const Expected kExpected[] = {
		{"rdc", "sejour", 58400, 78000}, {"rdc", "ch", 38400, 38400},	{"rdc", "sdb", 18800, 38400},
		{"rdc", "wc", 18400, 18800},	 {"rdc", "deg", 18400, 18400},	{"rdc", "ter", 100000, 19000},
		{"r1", "bur", 49000, 78000},	 {"r1", "salon", 49000, 78000}, {"r1", "bal1", 48000, 9000},
		{"r1", "bal2", 49000, 9000},	 {"r2", "a_sej", 48000, 78000}, {"r2", "b_sej", 48000, 78000},
		{"r2", "gal", 100000, 9000},
	};

	bool ReadText(const char *text, NkPlanDocument &doc, NkPlanError &err) {
		return NkPlanRead(text, Length(text), doc, err);
	}

	const NkPlanLevel *Level(const NkPlanDocument &doc, const char *id) {
		for (nk_size b = 0; b < doc.buildings.Size(); ++b)
			for (nk_size n = 0; n < doc.buildings[b].levels.Size(); ++n)
				if (doc.buildings[b].levels[n].id == id)
					return &doc.buildings[b].levels[n];
		return nullptr;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 1. Le format : l'aller-retour est exact
	// ---------------------------------------------------------------------------------------------------------------
	void BenchRoundTrip() {
		NkPlanDocument d1, d2, d3;
		NkPlanError e;
		if (!ReadText(kHouse, d1, e)) {
			Verdict(false, "format_lecture", e.message);
			return;
		}
		// ce qu'on vient de lire est bien ce qui est écrit (quelques témoins, dont le sens d'une porte)
		const NkPlanLevel *groundFloor = Level(d1, "rdc");
		const bool witnesses = groundFloor && groundFloor->rooms.Size() == 6 && groundFloor->doors.Size() == 5 &&
							   groundFloor->doors[0].toward == "ch" && groundFloor->doors[1].locked &&
							   groundFloor->doors[1].name == "entrée \"famille\"" &&
							   groundFloor->rooms[2].name == "Salle\nd'eau" && groundFloor->rooms[3].wc &&
							   groundFloor->dimensions.Size() == 2 && groundFloor->dimensions[1].offset == -12500 &&
							   d1.terrain.north == 125000 && d1.rules.Size() == 5 && d1.rules[4].numbers.Size() == 2 &&
							   d1.rules[4].numbers[1] == 6400 && d1.hasOpenTypes && d1.openTypes.Size() == 5 &&
							   groundFloor->rooms[5].material == "pierre";
		Verdict(witnesses, "format_lecture",
				witnesses ? NkString("6 pièces au rez, 5 portes, le sens « vers ch » lu")
						  : NkString("un champ lu ne vaut pas ce qui est écrit"));
		const NkString t1 = NkPlanWrite(d1);
		if (!ReadText(t1.CStr(), d2, e)) {
			Verdict(false, "format_aller_retour", NkString("le texte écrit est refusé : ") + e.message);
			return;
		}
		NkString ou;
		const bool equal = NkPlanEqual(d1, d2, ou);
		Verdict(equal, "format_aller_retour",
				equal ? NkString("écrire puis relire rend le même document") : NkString("diffère : ") + ou);
		const NkString t2 = NkPlanWrite(d2);
		Verdict(t1 == t2, "format_ecriture_stable",
				t1 == t2 ? NkString("le texte réécrit est identique, octet pour octet")
						 : NkString("le texte réécrit change"));
		// le témoin négatif de l'égalité : un document modifié n'est PAS égal
		d3 = d2;
		NkPlanLevel *r = const_cast<NkPlanLevel *>(Level(d3, "rdc"));
		if (r)
			r->doors[0].toward = "sejour";
		const bool distinguishes = !NkPlanEqual(d1, d3, ou);
		Verdict(distinguishes, "format_egalite_distingue",
				distinguishes ? NkString("un sens de porte changé est vu (") + ou + ")"
							  : NkString("l'égalité ne voit pas un sens changé"));
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 2. Les fichiers abîmés sont refusés, avec une phrase claire et la bonne ligne
	// ---------------------------------------------------------------------------------------------------------------
	struct Damaged {
			const char *name, *text;
			nk_int32 line;
			const char *sentence;
	};

	const char *kStart = "nkplan 1\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\n";

	void BenchRejections() {
		const Damaged testCase[] = {
			{"vide", "", 0, "le fichier est vide"},
			{"sans_entete", "plan 1\n", 1, "l'en-tête « nkplan 1 » manque"},
			// (lot 4) la version 2 existe désormais : le cas d'avant, « nkplan 2 », est devenu « nkplan 3 »
			// (23/12, formes) la version 3 existe désormais : la version inconnue devient la 4. Avant :
			// {"version_inconnue", "nkplan 3\n", 1, "version « 3 » inconnue"},
			{"version_inconnue", "nkplan 5\n", 1,
			 "version « 5 » inconnue"}, // (26/12) la 4 est lue ; avant : « nkplan 4 »
			{"mot_inconnu", "nkplan 1\n\nmaison x\n", 3, "mot inconnu « maison »"},
			{"piece_hors_niveau", "nkplan 1\npiece a chambre \"A\" rect 0 0 1 1\n", 2, "« piece » hors d'un niveau"},
			{"murs_incomplets", "nkplan 1\nmurs ext 0.2\n", 2, "il manque « int »"},
			{"guillemet_ouvert", "nkplan 1\ntitre \"abc\n", 2, "guillemet non fermé"},
			{"rect_retourne", "@piece a chambre \"A\" rect 0 0 0 1\n", 4, "vide ou retourné"},
			{"virgule_decimale", "@piece a chambre \"A\" rect 0 0 1,5 1\n", 4, "« 1,5 » n'est pas un nombre"},
			{"cinq_decimales", "@piece a chambre \"A\" rect 0 0 1.23456 1\n", 4, "quatre décimales au plus"},
			{"attribut_inconnu", "@piece a chambre \"A\" rect 0 0 1 1 balcon\n", 4,
			 "mot inconnu « balcon » dans la pièce"},
			{"piece_double", "@piece a chambre \"A\" rect 0 0 1 1\npiece a eau \"B\" rect 1 0 2 1\n", 5,
			 "« a » existe déjà"},
			{"piece_dehors", "@piece dehors chambre \"A\" rect 0 0 1 1\n", 4, "« dehors » est réservé"},
			{"porte_piece_inconnue",
			 "@piece a chambre \"A\" rect 0 0 1 1\nporte battant entre a zz mur v pos 1 centre 0.5 largeur 0.9\n", 5,
			 "pièce inconnue « zz »"},
			{"porte_sens_faux",
			 "@piece a chambre \"A\" rect 0 0 1 1\npiece b chambre \"B\" rect 1 0 2 1\npiece c chambre \"C\" rect 2 0 "
			 "3 1\nporte battant entre a b mur v pos 1 centre 0.5 largeur 0.9 vers c\n",
			 7, "s'ouvre vers « c », qui n'est ni « a » ni « b »"},
			{"sans_mur_inconnu", "@piece a chambre \"A\" rect 0 0 1 1\nsans_mur a b\n", 5,
			 "« sans_mur » cite une pièce inconnue"},
			// (23/12, version 3) les formes : refusées avant la version 3, une salle non convexe, une ouverture hors de
			// son arc
			{"forme_en_version_2",
			 "nkplan 2\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme c colonne 1 1 0.2\n", 4,
			 "demande la version 3"},
			{"salle_non_convexe",
			 "nkplan 3\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle sejour \"K\" poly 0 0 4 0 "
			 "1 1 0 4\n",
			 4, "doit être CONVEXE"},
			{"ouverture_hors_arc",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme a mur arc 0 "
			 "0 4 0 90\n"
			 "ouverture fenetre sur a angle 100 largeur 1 allege 1 hauteur 1\n",
			 6, "sort du mur en arc"},
			// (FORMES-2) un côté de salle polygonale : l'ouverture déborde dans l'onglet de l'angle (côté de 4 m,
			// demi-mur 0,1 m : la zone percable va de 0,1 à 3,9 m) ; un côté qui n'existe pas ; deux ouvertures qui se
			// chevauchent
			{"ouverture_hors_cote",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle "
			 "sejour \"K\" poly 0 0 4 0 4 4 0 4\n"
			 "ouverture fenetre sur k cote 1 centre 0.55 largeur 1 allege 1 hauteur 1\n",
			 6, "sort du côté"},
			{"ouverture_cote_inconnu",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle "
			 "sejour \"K\" poly 0 0 4 0 4 4 0 4\n"
			 "ouverture fenetre sur k cote 5 centre 2 largeur 1 allege 1 hauteur 1\n",
			 6, "n'a pas de côté"},
			{"ouverture_cote_chevauche",
			 "nkplan 3\nmurs ext 0.2 int 0.12\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\nforme k salle "
			 "sejour \"K\" poly 0 0 4 0 4 4 0 4\n"
			 "ouverture fenetre sur k cote 2 centre 1 largeur 1 allege 1 hauteur 1\nouverture porte battant sur k cote "
			 "2 centre 1.9 largeur 0.9\n",
			 7, "chevauche une autre ouverture du même côté"},
			// (FORMES-3) le côté de la rue et la hauteur des acrotères : version 3, valeurs connues, segment dans sa
			// limite
			{"cote_rue_en_version_2", "nkplan 2\nterrain largeur 20 profondeur 20 rue 5 nord 0 cote_rue est\n", 2,
			 "demande la version 3"},
			{"cote_rue_inconnu", "nkplan 3\nterrain largeur 20 profondeur 20 rue 5 nord 0 cote_rue haut\n", 2,
			 "le côté de la rue est"},
			{"rue_hors_limite", "nkplan 3\nterrain largeur 20 profondeur 30 rue 5 nord 0 cote_rue sud de 4 a 25\n", 2,
			 "le segment de la rue"},
			{"acrotere_en_version_2", "nkplan 2\nacrotere 1\n", 2, "demande la version 3"},
			{"acrotere_negatif", "nkplan 3\nacrotere -1\n", 2, "ne peut pas être négative"},
			{"acrotere_double", "nkplan 3\nacrotere 1\nacrotere 0.5\n", 3, "est écrit deux fois"},
		};
		for (const Damaged &c : testCase) {
			NkString text;
			if (c.text[0] == '@') {
				text = NkString(kStart);
				text.Append(c.text + 1);
			} else
				text = NkString(c.text);
			NkPlanDocument d;
			NkPlanError e;
			const bool read = NkPlanRead(text.CStr(), text.Length(), d, e);
			NkString name("refus_");
			name.Append(c.name);
			if (read) {
				Verdict(false, name.CStr(), "ACCEPTÉ alors qu'il est abîmé");
				continue;
			}
			const bool ok = e.line == c.line && Contains(e.message, c.sentence);
			Verdict(ok, name.CStr(),
					ok ? NkString("« ") + e.message + " »"
					   : NkString("phrase ou ligne inattendue : « ") + e.message + " » (attendu ligne " +
							 Integer(c.line) + ", « " + c.sentence + " »)");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 3. Les surfaces nettes, contre le calcul à la main
	// ---------------------------------------------------------------------------------------------------------------
	void BenchSurfaces() {
		NkPlanDocument d;
		NkPlanError e;
		if (!ReadText(kHouse, d, e)) {
			Verdict(false, "surfaces", e.message);
			return;
		}
		int exact = 0, total = 0;
		NkString bad;
		for (const Expected &a : kExpected) {
			++total;
			const NkPlanLevel *n = Level(d, a.level);
			if (!n)
				continue;
			NkVector<nk_int64> S;
			NkPlanSurfaces(d, *n, S);
			const nk_int32 i = NkPlanRoomIndex(*n, NkString(a.room));
			if (i < 0)
				continue;
			const nk_int64 expected = 4 * a.width * a.depth; // en quarts, EXACT (tolérance : zéro)
			if (S[static_cast<nk_size>(i)] == expected)
				++exact;
			else
				bad += NkString(" ") + a.level + "/" + a.room + " " + NkPlanQuartersText(S[static_cast<nk_size>(i)]) +
					   " au lieu de " + NkPlanQuartersText(expected);
		}
		Verdict(exact == total, "surfaces_a_la_main",
				exact == total
					? Integer(total) + " pièces, surfaces nettes égales au calcul à la main (au quart d'unité près)"
					: Integer(total - exact) + " fausses :" + bad);
		// les murs déduits du rez : 4 murs extérieurs côté rue, etc. Témoin simple : le genre du mur entre ch et sejour
		const NkPlanLevel *groundFloor = Level(d, "rdc");
		NkVector<NkPlanDerivedWall> M;
		NkPlanWalls(d, *groundFloor, M);
		int partitions = 0, walls = 0;
		for (nk_size i = 0; i < M.Size(); ++i)
			(M[i].kind == NkPlanWallKind::NK_PlanWallKind_Interior ? partitions : walls) += 1;
		Verdict(partitions > 0 && walls > 0, "murs_deduits",
				Integer(static_cast<nk_int64>(M.Size())) + " murs au rez (" + Integer(walls) + " extérieurs, " +
					Integer(partitions) + " cloisons)");
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 4. Le contrôle « pieces » : vert sur la maison, ROUGE sur chaque violation volontaire
	// ---------------------------------------------------------------------------------------------------------------
	void ChangeRule(NkPlanDocument &d, const char *key, nk_int64 v) {
		for (nk_size i = 0; i < d.rules.Size(); ++i)
			if (d.rules[i].key == key)
				d.rules[i].numbers[0] = v;
	}

	NkPlanRoom *Room(NkPlanDocument &d, const char *level, const char *id) {
		NkPlanLevel *n = const_cast<NkPlanLevel *>(Level(d, level));
		if (!n)
			return nullptr;
		const nk_int32 i = NkPlanRoomIndex(*n, NkString(id));
		return i < 0 ? nullptr : &n->rooms[static_cast<nk_size>(i)];
	}

	bool Gaps(const NkPlanDocument &d, const char *fragment, NkString &seen) {
		NkVector<NkPlanDeviation> E;
		NkString summary;
		NkPlanCheckRooms(d, E, summary);
		seen = NkString();
		bool found = false;
		for (nk_size i = 0; i < E.Size(); ++i) {
			seen += (seen.Empty() ? NkString() : NkString(" | ")) + E[i].sentence;
			if (fragment && Contains(E[i].sentence, fragment))
				found = true;
		}
		return fragment ? found : E.Empty();
	}

	void BenchRules() {
		NkPlanDocument base;
		NkPlanError e;
		if (!ReadText(kHouse, base, e)) {
			Verdict(false, "regles", e.message);
			return;
		}
		NkString seen;
		const bool green = Gaps(base, nullptr, seen);
		Verdict(green, "regles_maison_verte",
				green ? NkString("aucun écart sur la maison d'exemple") : NkString("écarts : ") + seen);

		struct Violation {
				const char *name, *expected;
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
				case 0:
					ChangeRule(d, "chambre_min", 150000);
					break;
				case 1:
					ChangeRule(d, "douche_min", 80000);
					break;
				case 2:
					ChangeRule(d, "wc_min", 40000);
					break;
				case 3:
					ChangeRule(d, "couloir", 20000);
					break;
				case 4:
					Room(d, "rdc", "sdb")->rects[0].x0 = 105000;
					break;
				default:
					Room(d, "rdc", "deg")->rects[0].y1 = 125000;
					break;
			}
			const bool red = Gaps(d, V[k].expected, seen);
			NkString name("regle_voit_");
			name.Append(V[k].name);
			Verdict(red, name.CStr(),
					red ? NkString("rouge comme attendu : « ") + V[k].expected + " »"
						: NkString("la violation n'est pas vue (écarts : ") + seen + ")");
		}
		// (24/12) LE TROU SE MESURE PAR BLOC : un abri posé à 5 m de la maison, au même niveau, n'est pas un
		// trou entre les pièces (avant : la boîte unique du niveau comptait l'espace entre les deux). L'encoche de
		// « regle_voit_trou » ci-dessus, elle, reste dans le bloc de la maison et reste vue. Contre-épreuve :
		// NK_PLAN_MUTATION=trou_boite_unique (la boîte unique) doit rougir ce contrôle.
		{
			NkPlanDocument d = base;
			NkPlanLevel *n = const_cast<NkPlanLevel *>(Level(d, "rdc"));
			if (n) {
				NkPlanRoom shed;
				shed.id = "abri";
				shed.type = "magasin";
				shed.name = "Abri";
				shed.rects.PushBack(NkPlanRect{200000, 50000, 230000, 80000});
				n->rooms.PushBack(shed);
			}
			const bool noHole = n != nullptr && Gaps(d, nullptr, seen);
			Verdict(noHole, "regle_trou_par_bloc",
					noHole ? NkString("un abri séparé au même niveau : aucun écart")
						   : NkString("faux trou entre deux bâtisses (écarts : ") + seen + ")");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 5. Le dessin 2D : la feuille RELUE dit-elle les surfaces calculées ? (et tous les murs, portes, fenêtres)
	// ---------------------------------------------------------------------------------------------------------------
	nk_size Find(const NkString &s, const char *f, nk_size from) {
		const nk_size n = Length(f);
		const char *p = s.CStr();
		for (nk_size i = from; i + n <= s.Length(); ++i) {
			nk_size k = 0;
			while (k < n && p[i + k] == f[k])
				++k;
			if (k == n)
				return i;
		}
		return s.Length();
	}

	/// La valeur entre guillemets (ou jusqu'à « fin ») qui suit « cle » à partir de « i ».
	NkString After(const NkString &s, nk_size i, const char *key, const char *end, nk_size &next) {
		const nk_size a = Find(s, key, i);
		if (a >= s.Length()) {
			next = s.Length();
			return NkString();
		}
		const nk_size d = a + Length(key);
		const nk_size z = Find(s, end, d);
		next = z;
		return NkString(s.CStr() + d, z - d);
	}

	nk_size Count(const NkString &s, const char *f) {
		nk_size n = 0;
		for (nk_size i = Find(s, f, 0); i < s.Length(); i = Find(s, f, i + 1))
			++n;
		return n;
	}

	double HallSurfaceBench(const NkPlanDocument &doc, const NkPlanShape &f); // plus bas, avec les outils réels
	NkString AttributeOf(const NkString &s, nk_size i, const char *name);
	NkString Dec(double v, int n);
	bool PointsOf(const NkString &pts, NkVector<double> &xy);

	/// Relit chaque feuille du plan ; faux (et le détail) si une surface écrite diffère de la surface calculée.
	/// (FORMES-4) les formes aussi : chaque forme a son groupe, chaque ouverture d'un mur courbe ou d'un côté de salle
	/// son trait (portes et fenêtres comptées à part de celles des pièces), chaque salle nommée sa surface nette, égale
	/// à celle que le banc recalcule. Premier essai (gardé) : les portes comptées par « data-porte=" » (les ouvertures
	/// courbes, qui portent aussi data-porte, s'y ajoutaient) et les surfaces des seules pièces : un plan à formes
	/// rougissait.
	bool CheckDrawing(const NkPlanDocument &d, NkString &detail, nk_size &surfacesRead) {
		surfacesRead = 0;
		bool ok = true;
		detail = NkString();
		nk_int32 total = 0;
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			total += static_cast<nk_int32>(d.buildings[b].levels.Size());
		nk_int32 number = 0;
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			for (nk_size in = 0; in < d.buildings[b].levels.Size(); ++in) {
				const NkPlanLevel &n = d.buildings[b].levels[in];
				const NkString svg = NkPlanSvgLevel(d, b, in, ++number, total);
				NkVector<nk_int64> S;
				NkPlanSurfaces(d, n, S);
				NkVector<NkPlanDerivedWall> M;
				NkPlanWalls(d, n, M);
				nk_size expectedCount = 0;
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					if (!n.rooms[i].nameHidden && !n.rooms[i].name.Empty() && !(n.rooms[i].type == "escalier"))
						++expectedCount;
				// (FORMES-4) les salles nommées ont leur surface ; les ouvertures courbes, leur trait
				nk_size curvesDoors = 0;
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanShape &fo = n.shapes[i];
					if ((fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
						 fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) &&
						!fo.nameHidden && !fo.name.Empty())
						++expectedCount;
				}
				for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i)
					curvesDoors += n.curvedOpenings[i].door ? 1 : 0;
				// (premier essai : portes = Compter(svg, "data-porte=\""), comparé à n.portes.Size())
				const nk_size walls = Count(svg, "data-mur=\""), doors = Count(svg, "<g data-porte=\""),
							  windows = Count(svg, "data-fenetre=\""), written = Count(svg, "data-surface=\"");
				const nk_size shapes = Count(svg, "<g data-forme=\""), curves = Count(svg, "data-ouverture-courbe=\""),
							  curvesP = Count(svg, "data-porte=\"1\"");
				if (walls != M.Size() || doors != n.doors.Size() || windows != n.windows.Size() ||
					written != expectedCount) {
					ok = false;
					detail += NkString(" ") + n.id + " : " + Integer(static_cast<nk_int64>(walls)) + "/" +
							  Integer(static_cast<nk_int64>(M.Size())) + " murs, " +
							  Integer(static_cast<nk_int64>(doors)) + "/" +
							  Integer(static_cast<nk_int64>(n.doors.Size())) + " portes, " +
							  Integer(static_cast<nk_int64>(windows)) + "/" +
							  Integer(static_cast<nk_int64>(n.windows.Size())) + " fenêtres, " +
							  Integer(static_cast<nk_int64>(written)) + "/" +
							  Integer(static_cast<nk_int64>(expectedCount)) + " surfaces ;";
				}
				if (shapes != n.shapes.Size() || curves != n.curvedOpenings.Size() || curvesP != curvesDoors) {
					ok = false;
					detail += NkString(" ") + n.id + " : " + Integer(static_cast<nk_int64>(shapes)) + "/" +
							  Integer(static_cast<nk_int64>(n.shapes.Size())) + " formes, " +
							  Integer(static_cast<nk_int64>(curves)) + "/" +
							  Integer(static_cast<nk_int64>(n.curvedOpenings.Size())) + " ouvertures courbes dont " +
							  Integer(static_cast<nk_int64>(curvesP)) + "/" +
							  Integer(static_cast<nk_int64>(curvesDoors)) + " portes ;";
				}
				// la surface nette de chaque salle écrite = celle du banc (0,002 m² : les sommets arrondis à la
				// demi-unité)
				for (nk_size j = Find(svg, "<g data-salle=\"", 0); j < svg.Length();
					 j = Find(svg, "<g data-salle=\"", j + 1)) {
					const NkString id = AttributeOf(svg, j + 1, "data-salle");
					const NkPlanShape *fo = nullptr;
					for (nk_size i = 0; i < n.shapes.Size() && !fo; ++i)
						if (n.shapes[i].id == id)
							fo = &n.shapes[i];
					nk_int64 read = -1;
					const bool readable = NkPlanParseNumber(AttributeOf(svg, j + 1, "data-surface").CStr(), read);
					const double expected = fo ? HallSurfaceBench(d, *fo) : -1.0,
								 writes = static_cast<double>(read) / 10000.0;
					++surfacesRead;
					if (!fo || !readable || expected < 0.0 ||
						(writes > expected ? writes - expected : expected - writes) > 0.002) {
						ok = false;
						detail += NkString(" ") + n.id + "/" + id + " : salle écrite " + Dec(writes, 4) +
								  " m² au lieu de " + Dec(expected, 4) + " ;";
					}
				}
				nk_size i = Find(svg, "<g data-piece=\"", 0);
				while (i < svg.Length()) {
					nk_size next = 0;
					const NkString id = After(svg, i, "data-piece=\"", "\"", next);
					const nk_size endGroup = Find(svg, "</g>", i);
					const nk_size s = Find(svg, "data-surface=\"", i);
					if (s < endGroup) {
						++surfacesRead;
						const NkString val = After(svg, i, "data-surface=\"", "\"", next);
						const NkString seen = After(svg, i, "data-texte-surface=\"1\">", "</text>", next);
						const nk_int32 k = NkPlanRoomIndex(n, id);
						nk_int64 read = -1;
						const bool readable = NkPlanParseNumber(val.CStr(), read); // en dix-millièmes de m²
						const nk_int64 q = k >= 0 ? S[static_cast<nk_size>(k)] : -1;
						const nk_int64 expected = (q + 20000) / 40000;
						const NkString textExpected = NkPlanQuartersFr(q) + " m²";
						if (k < 0 || !readable || read != expected || !(seen == textExpected)) {
							ok = false;
							detail += NkString(" ") + n.id + "/" + id + " écrit " + val + " (« " + seen +
									  " ») au lieu de " + NkPlanQuartersText(q) + " ;";
						}
					}
					i = Find(svg, "<g data-piece=\"", i + 1);
				}
				// les chaînes de cotes : aucun segment sous 5,5 mm SUR LA FEUILLE (son texte chevaucherait le voisin) ;
				// 545 et non 550 : les deux bouts sont arrondis chacun au centième de mm
				nk_size c = Find(svg, "data-cote-feuille=\"", 0);
				while (c < svg.Length()) {
					nk_size next = 0;
					const NkString val = After(svg, c, "data-cote-feuille=\"", "\"", next);
					nk_int64 l = -1;
					const bool readable = NkPlanParseNumber(val.CStr(), l); // en dix-millièmes de centième de mm
					if (!readable || l < 545 * 10000) {
						ok = false;
						detail += NkString(" ") + n.id + " : une cote de " + val +
								  " centièmes de mm sur la feuille (moins de 5,5 mm) ;";
					}
					c = Find(svg, "data-cote-feuille=\"", c + 1);
				}
				// les escaliers et les meubles : aucune boîte sur un mur, ni dans la zone d'une porte (sa largeur de
				// part et d'autre du mur) ; les boîtes sont relues dans le SVG
				static const char *const kSymbols[2] = {"data-meuble=\"", "data-escalier=\""};
				for (int gk = 0; gk < 2; ++gk) {
					nk_size c2 = Find(svg, kSymbols[gk], 0);
					while (c2 < svg.Length()) {
						nk_size next = 0;
						const NkString quoi = After(svg, c2, kSymbols[gk], "\"", next);
						const NkString bt = After(svg, c2, "data-boite=\"", "\"", next);
						nk_int64 v4[4] = {0, 0, 0, 0};
						const char *p = bt.CStr();
						int readCount = 0;
						for (; readCount < 4 && *p; ++readCount) {
							while (*p == ' ')
								++p;
							const bool neg = *p == '-';
							if (neg)
								++p;
							if (!(*p >= '0' && *p <= '9'))
								break;
							while (*p >= '0' && *p <= '9')
								v4[readCount] = v4[readCount] * 10 + (*p++ - '0');
							if (neg)
								v4[readCount] = -v4[readCount];
						}
						if (readCount != 4) {
							ok = false;
							detail += NkString(" ") + n.id + " : boîte illisible pour " + quoi + " ;";
						}
						for (nk_size w = 0; w < M.Size(); ++w)
							if (2 * v4[0] < M[w].r2.x1 && M[w].r2.x0 < 2 * v4[2] && 2 * v4[1] < M[w].r2.y1 &&
								M[w].r2.y0 < 2 * v4[3]) {
								ok = false;
								detail += NkString(" ") + n.id + " : " + quoi + " sur un mur ;";
								break;
							}
						for (nk_size k = 0; k < n.doors.Size(); ++k) {
							const NkPlanDoor &po = n.doors[k];
							const nk_int64 a = po.center - po.width / 2, z = po.center + po.width / 2;
							const NkPlanRect Z = po.orientation == NkPlanOrientation::NK_PlanOrientation_V
													 ? NkPlanRect{po.pos - po.width, a, po.pos + po.width, z}
													 : NkPlanRect{a, po.pos - po.width, z, po.pos + po.width};
							if (v4[0] < Z.x1 && Z.x0 < v4[2] && v4[1] < Z.y1 && Z.y0 < v4[3]) {
								ok = false;
								detail += NkString(" ") + n.id + " : " + quoi + " dans la zone d'une porte ;";
								break;
							}
						}
						c2 = Find(svg, kSymbols[gk], c2 + 1);
					}
				}
			}
		return ok;
	}

	bool WriteText(const char *path, const NkString &t); // plus bas, avec la maquette

	void BenchDrawing() {
		NkPlanDocument d;
		NkPlanError e;
		if (!ReadText(kHouse, d, e)) {
			Verdict(false, "dessin", e.message);
			return;
		}
		NkString detail;
		nk_size read = 0;
		const bool ok = CheckDrawing(d, detail, read);
		Verdict(ok && read > 0, "dessin_surfaces_ecrites",
				ok ? Integer(static_cast<nk_int64>(read)) + " surfaces écrites sur les feuilles, égales aux surfaces "
															"calculées ; murs, portes et fenêtres tous dessinés"
				   : NkString("écarts :") + detail);
		// un grand plateau inventé (30 × 20 m : dessiné à 1:125 au moins) : une gaine de 0,40 m entre deux logements.
		// À cette échelle, la gaine ferait 3,2 mm sur la feuille : sa cote ne doit pas entrer dans la chaîne ; le
		// tableau dit le logement de chaque pièce (deux logements), jamais « commun »
		const char *kLarge = "nkplan 1\n"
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
		if (!ReadText(kLarge, g, e)) {
			Verdict(false, "dessin_grand_plateau", e.message);
			return;
		}
		NkString dg;
		nk_size lg = 0;
		const bool dimensionsOk = CheckDrawing(g, dg, lg);
		const NkString svg = NkPlanSvgLevel(g, 0, 0, 1, 1);
		const nk_size scale = Find(svg, "data-echelle=\"125\"", 0) < svg.Length()
								  ? 125
								  : (Find(svg, "data-echelle=\"150\"", 0) < svg.Length() ? 150 : 0);
		Verdict(dimensionsOk && lg == 3 && scale > 0, "dessin_cotes_lisibles",
				dimensionsOk ? NkString("plateau à 1:") + Integer(static_cast<nk_int64>(scale)) +
								   " : chaque cote de la chaîne fait 5,5 mm au moins sur la feuille"
							 : NkString("écarts :") + dg);
		const bool perDwelling = Find(svg, "Ouest · A</text>", 0) < svg.Length() &&
								 Find(svg, "Est · B</text>", 0) < svg.Length() &&
								 Find(svg, "Gaine · ", 0) >= svg.Length();
		Verdict(perDwelling, "dessin_tableau_par_logement",
				perDwelling ? NkString("le tableau écrit « Ouest · A », « Est · B », et « Gaine » sans « commun »")
							: NkString("le tableau ne dit pas le logement de chaque pièce"));
		// un appartement inventé, meublé : chaque usage reçoit ses symboles, l'escalier ses marches ; rien sur un mur
		// ni dans la zone d'une porte. Attendus, écrits avant la mesure : lit, douche, lavabo, wc, plan de travail,
		// canapé (6 meubles) et 1 escalier.
		const char *kFurniture =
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
		if (!ReadText(kFurniture, am, e)) {
			Verdict(false, "dessin_meubles_et_escaliers", e.message);
			return;
		}
		NkString dm;
		nk_size lm = 0;
		const bool withoutOverlap = CheckDrawing(am, dm, lm);
		const NkString svgM = NkPlanSvgLevel(am, 0, 0, 1, 1);
		const nk_size furniture = Count(svgM, "data-meuble=\""), stairs = Count(svgM, "data-escalier=\"");
		const bool all = Count(svgM, "data-meuble=\"lit\"") == 1 && Count(svgM, "data-meuble=\"douche\"") == 1 &&
						 Count(svgM, "data-meuble=\"lavabo\"") == 1 && Count(svgM, "data-meuble=\"wc\"") == 1 &&
						 Count(svgM, "data-meuble=\"plan_de_travail\"") == 1 &&
						 Count(svgM, "data-meuble=\"canape\"") == 1;
		Verdict(withoutOverlap && all && furniture == 6 && stairs == 1, "dessin_meubles_et_escaliers",
				withoutOverlap && all
					? NkString("6 meubles et 1 escalier posés ; aucun sur un mur ni dans la zone d'une porte")
					: NkString("meubles ") + Integer(static_cast<nk_int64>(furniture)) + ", escaliers " +
						  Integer(static_cast<nk_int64>(stairs)) + " ; écarts :" + dm);
		const char *outputM = env::GetEnvVar("NK_PLAN_MEUBLES_EXEMPLE");
		if (outputM && outputM[0])
			Verdict(WriteText(outputM, NkPlanHtmlDrawingSet(am)), "dessin_meubles_exemple_ecrit", NkString(outputM));
		// la feuille d'exemple, pour la regarder (une maison inventée : rien de privé)
		const char *output = env::GetEnvVar("NK_PLAN_DESSIN_EXEMPLE");
		if (output && output[0]) {
			const NkString h = NkPlanHtmlDrawingSet(d);
			NkVector<nk_uint8> o;
			o.Resize(h.Length());
			for (nk_size i = 0; i < h.Length(); ++i)
				o[i] = static_cast<nk_uint8>(h.CStr()[i]);
			Verdict(NkFile::WriteAllBytes(output, o), "dessin_exemple_ecrit", NkString(output));
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// La maquette 3D : l'OBJ écrit est RELU ici (pas la structure en mémoire), puis mesuré
	// ---------------------------------------------------------------------------------------------------------------
	struct ReadObj {
			NkVector<NkString> names;	   ///< les objets « o »
			NkVector<nk_int64> v;		   ///< x, y, z de chaque sommet, en demi-unités (0,05 mm)
			NkVector<nk_int64> f;		   ///< a, b, c de chaque triangle (indices à partir de 0)
			NkVector<nk_int32> objectFace; ///< l'objet de chaque triangle
			NkVector<nk_int64> vn;		   ///< les normales (demi-unités : seul leur sens compte)
			NkVector<nk_int64> fn;		   ///< la normale de chaque coin (-1 : aucune)
	};

	/// Les triangles dont la normale « main droite » ne suit pas leurs `vn` (ou sans `vn`) : le lecteur de NKCraft
	/// lit l'ordre sur `vn` (NkRenduRealiste::LireObj) ; un triangle sans `vn` ou à contresens y serait vu de dos.
	nk_size BadlyTurned(const ReadObj &o) {
		nk_size n = 0;
		for (nk_size t = 0; t * 3 < o.f.Size(); ++t) {
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3],
						   *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0],
						   by = p2[1] - p0[1], bz = p2[2] - p0[2];
			const nk_int64 rh[3] = {ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
			nk_int64 d = 0;
			bool without = false;
			for (int k = 0; k < 3; ++k) {
				const nk_int64 j = o.fn[3 * t + static_cast<nk_size>(k)];
				if (j < 0 || static_cast<nk_size>(j) * 3 >= o.vn.Size()) {
					without = true;
					break;
				}
				// vn en demi-unités : 1 = 20000. (23/12, soir, version 3) le produit avec la composante entière : une
				// normale oblique (0,7071 = 14142) ne se réduit plus à 0. Avant : « rh[a] * (vn / 20000) », juste pour
				// les normales des boîtes (0 ou ±1 seulement).
				for (int a = 0; a < 3; ++a)
					d += rh[a] * o.vn[static_cast<nk_size>(j) * 3 + static_cast<nk_size>(a)];
			}
			if (without || d <= 0)
				++n;
		}
		return n;
	}

	/// Un nombre décimal (5 décimales au plus) en demi-unités ; faux s'il ne tombe pas sur une demi-unité.
	bool ReadHalfUnits(const char *&c, nk_int64 &output) {
		while (*c == ' ')
			++c;
		bool neg = false;
		if (*c == '-') {
			neg = true;
			++c;
		}
		nk_int64 ent = 0, frac = 0;
		int dec = 0;
		bool digit = false;
		while (*c >= '0' && *c <= '9') {
			ent = ent * 10 + (*c++ - '0');
			digit = true;
		}
		if (*c == '.') {
			++c;
			while (*c >= '0' && *c <= '9') {
				if (dec >= 5)
					return false;
				frac = frac * 10 + (*c++ - '0');
				++dec;
				digit = true;
			}
		}
		while (dec < 5) {
			frac *= 10;
			++dec;
		}
		const nk_int64 u = ent * 100000 + frac; // en 1e-5 m
		if (!digit || u % 5 != 0)
			return false;
		output = neg ? -(u / 5) : u / 5;
		return true;
	}

	bool ReadObjText(const NkString &t, ReadObj &o, NkString &err) {
		const char *c = t.CStr();
		nk_int64 line = 0;
		while (*c) {
			++line;
			const char *end = c;
			while (*end && *end != '\n')
				++end;
			if (c[0] == 'o' && c[1] == ' ')
				o.names.PushBack(NkString(c + 2, static_cast<nk_size>(end - c - 2)));
			else if (c[0] == 'v' && c[1] == ' ') {
				const char *p = c + 2;
				for (int k = 0; k < 3; ++k) {
					nk_int64 x = 0;
					if (!ReadHalfUnits(p, x)) {
						err = NkString("ligne ") + Integer(line) + " : coordonnée illisible";
						return false;
					}
					o.v.PushBack(x);
				}
			} else if (c[0] == 'v' && c[1] == 'n' && c[2] == ' ') {
				const char *p = c + 3;
				for (int k = 0; k < 3; ++k) {
					nk_int64 x = 0;
					if (!ReadHalfUnits(p, x)) {
						err = NkString("ligne ") + Integer(line) + " : normale illisible";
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
					bool digit = false;
					while (*p >= '0' && *p <= '9') {
						i = i * 10 + (*p++ - '0');
						digit = true;
					}
					if (p[0] == '/' && p[1] == '/') { // « a//n » : la normale du coin
						p += 2;
						while (*p >= '0' && *p <= '9')
							nrm = nrm * 10 + (*p++ - '0');
					}
					if (!digit || i < 1) {
						err = NkString("ligne ") + Integer(line) + " : face illisible";
						return false;
					}
					o.f.PushBack(i - 1);
					o.fn.PushBack(nrm - 1);
				}
				o.objectFace.PushBack(static_cast<nk_int32>(o.names.Size()) - 1);
			}
			c = *end ? end + 1 : end;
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
	nk_int64 Volume6(const ReadObj &o, const NkString &prefix, const char *const *kinds, int nKinds) {
		nk_int64 s = 0;
		for (nk_size t = 0; t < o.objectFace.Size(); ++t) {
			const nk_int32 ob = o.objectFace[t];
			if (ob < 0)
				continue;
			const NkString &name = o.names[static_cast<nk_size>(ob)];
			bool guard = nKinds == 0;
			for (int g = 0; g < nKinds && !guard; ++g) {
				const NkString expected = prefix + kinds[g];
				guard = name.Length() >= expected.Length();
				for (nk_size k = 0; guard && k < expected.Length(); ++k)
					guard = name.CStr()[k] == expected.CStr()[k];
			}
			if (!guard)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3],
						   *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], az = p1[2] - p0[2], bx = p2[0] - p0[0], bz = p2[2] - p0[2];
			const nk_int64 cy = az * bx - ax * bz;
			s += (p0[1] + p1[1] + p2[1]) * cy;
		}
		return s;
	}

	void SortU64(NkVector<nk_uint64> &a) { // tas : quelques centaines de milliers d'arêtes
		const nk_size n = a.Size();
		auto descend = [&a](nk_size i, nk_size end) {
			for (;;) {
				nk_size g = 2 * i + 1;
				if (g >= end)
					return;
				if (g + 1 < end && a[g + 1] > a[g])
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
			descend(i - 1, n);
		for (nk_size end = n; end > 1; --end) {
			const nk_uint64 x = a[0];
			a[0] = a[end - 1];
			a[end - 1] = x;
			descend(0, end - 1);
		}
	}

	/// Arêtes sans leur arête inverse (bords), arêtes doublées, triangles dégénérés.
	void Closure(const ReadObj &o, nk_size &edges, nk_size &doubles, nk_size &degenerate) {
		edges = doubles = degenerate = 0;
		NkVector<nk_uint64> A;
		for (nk_size t = 0; t * 3 < o.f.Size(); ++t) {
			const nk_int64 i[3] = {o.f[3 * t], o.f[3 * t + 1], o.f[3 * t + 2]};
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(i[0]) * 3], *p1 = &o.v[static_cast<nk_size>(i[1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(i[2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0],
						   by = p2[1] - p0[1], bz = p2[2] - p0[2];
			if (i[0] == i[1] || i[1] == i[2] || i[0] == i[2] ||
				(ay * bz - az * by == 0 && az * bx - ax * bz == 0 && ax * by - ay * bx == 0))
				++degenerate;
			for (int k = 0; k < 3; ++k)
				A.PushBack((static_cast<nk_uint64>(i[k]) << 32) | static_cast<nk_uint64>(i[(k + 1) % 3]));
		}
		SortU64(A);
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
				++edges;
		}
	}

	/// Six fois le volume des murs d'un niveau, CALCULÉ sans la maquette : l'aire de l'union des murs pleins (même
	/// fonction que les surfaces nettes) × leur hauteur, plus les murets, moins chaque ouverture (largeur × hauteur ×
	/// épaisseur du mur percé).
	/// « vitrees » (23/12) : celles qui doivent recevoir un verre (les fenêtres, les portes baie et coulissante) sur un
	/// mur.
	nk_int64 ComputedWallVolume6(const NkPlanDocument &d, const NkPlanLevel &n, nk_int32 &onWall,
								 nk_int32 *glazed = nullptr) {
		NkVector<NkPlanDerivedWall> M;
		NkPlanWalls(d, n, M);
		// (23/12) la règle : les murs extérieurs sur toute la hauteur d'étage (2h), les cloisons, les ouvertures et
		// les murets sous la dalle. Première version : « pleins × (2h - 2 dalle) » pour tous les murs.
		NkVector<NkPlanRect> ext, solid, lowWalls, nothing;
		for (nk_size i = 0; i < M.Size(); ++i) {
			(M[i].kind == NkPlanWallKind::NK_PlanWallKind_Low_Wall ? lowWalls : solid).PushBack(M[i].r2);
			if (M[i].kind == NkPlanWallKind::NK_PlanWallKind_Exterior)
				ext.PushBack(M[i].r2);
		}
		nk_int64 hm = 2 * n.h - 2 * NK_PLAN_SLAB;
		if (hm <= 0)
			hm = 2 * n.h;
		const nk_int64 hLowWall = 2 * NK_PLAN_LOW_WALL_HEIGHT < hm ? 2 * NK_PLAN_LOW_WALL_HEIGHT : hm;
		nk_int64 v = NkPlanAreaMinus(ext, nothing) * (2 * n.h) + NkPlanAreaMinus(solid, ext) * hm +
					 NkPlanAreaMinus(lowWalls, solid) * hLowWall;
		auto opening = [&](NkPlanOrientation s, nk_int64 pos, nk_int64 center, nk_int64 width, nk_int64 bottom,
						   nk_int64 top, bool glass) {
			nk_int64 e = 0;
			for (nk_size i = 0; i < M.Size(); ++i)
				if (M[i].kind != NkPlanWallKind::NK_PlanWallKind_Low_Wall && M[i].orientation == s && M[i].pos == pos &&
					M[i].a < center + width / 2 && center - width / 2 < M[i].b && M[i].thickness > e)
					e = M[i].thickness;
			if (top > hm)
				top = hm;
			if (e > 0 && top > bottom) {
				v -= (2 * width) * (top - bottom) * (2 * e);
				++onWall; // une ouverture du plan qui tombe sur un mur plein : la maquette doit la percer
				if (glass && glazed)
					++*glazed;
			}
		};
		for (nk_size k = 0; k < n.doors.Size(); ++k)
			opening(n.doors[k].orientation, n.doors[k].pos, n.doors[k].center, n.doors[k].width, 0,
					2 * NK_PLAN_DOOR_HEIGHT, n.doors[k].type == "baie" || n.doors[k].type == "coulissante");
		for (nk_size k = 0; k < n.windows.Size(); ++k)
			opening(n.windows[k].orientation, n.windows[k].pos, n.windows[k].center, n.windows[k].width,
					2 * n.windows[k].sill, 2 * (n.windows[k].sill + n.windows[k].height), true);
		return 6 * v;
	}

	/// Les boîtes de la maquette qui contiennent STRICTEMENT le point (px, py) (demi-unités) couvrent-elles [z0, z1] ?
	bool Covers(const NkPlanModel &m, nk_int64 px, nk_int64 py, nk_int64 z0, nk_int64 z1) {
		NkVector<nk_int64> a, b; // les intervalles, triés par leur bas
		for (nk_size i = 0; i < m.boxes.Size(); ++i) {
			const NkPlanBox &x = m.boxes[i];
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
		nk_int64 reached = z0;
		for (nk_size i = 0; i < a.Size() && reached < z1; ++i)
			if (a[i] <= reached && b[i] > reached)
				reached = b[i];
		return reached >= z1;
	}

	/// (23/12) L'ENVELOPPE, sondée dans les boîtes, sans refaire le calcul de la maquette :
	///   - aucune RAINURE : sur chaque mur extérieur qui donne dehors, ses deux faces sont pleines sur toute la hauteur
	///     d'étage (hors ouvertures), sur jusqu'à 7 points de sa longueur ;
	///   - aucun TOIT OUVERT : sous chaque pièce (sauf le vide), la tranche de sa dalle de sol est pleine ; au-dessus
	///   de
	///     chaque pièce fermée, la tranche de la dalle du dessus (toit ou plancher), sauf sous un « vide » ; 25 points
	///     par rectangle (coordonnées impaires : jamais sur un bord).
	bool Envelope(const NkPlanDocument &d, const NkPlanModel &m, nk_int32 &grooves, nk_int32 &roofs, NkString &detail) {
		grooves = roofs = 0;
		const nk_int64 D2 = 2 * NK_PLAN_SLAB;
		for (nk_size ib = 0; ib < d.buildings.Size(); ++ib) {
			const NkPlanBuilding &bldg = d.buildings[ib];
			for (nk_size in = 0; in < bldg.levels.Size(); ++in) {
				const NkPlanLevel &n = bldg.levels[in];
				const nk_int64 zb = 2 * n.z, zh = 2 * n.z + 2 * n.h;
				NkVector<NkPlanDerivedWall> M;
				NkPlanWalls(d, n, M);
				for (nk_size i = 0; i < M.Size(); ++i) {
					const NkPlanDerivedWall &w = M[i];
					if (w.kind != NkPlanWallKind::NK_PlanWallKind_Exterior || (w.roomA >= 0 && w.roomB >= 0))
						continue;
					for (int k = 1; k <= 7; ++k) {
						const nk_int64 t2 = (2 * w.a + (2 * w.b - 2 * w.a) * k / 8) | 1;
						bool inOpening = false;
						for (nk_size p = 0; p < n.doors.Size(); ++p)
							if (n.doors[p].orientation == w.orientation && n.doors[p].pos == w.pos &&
								t2 > 2 * n.doors[p].center - n.doors[p].width - 2 &&
								t2 < 2 * n.doors[p].center + n.doors[p].width + 2)
								inOpening = true;
						for (nk_size p = 0; p < n.windows.Size(); ++p)
							if (n.windows[p].orientation == w.orientation && n.windows[p].pos == w.pos &&
								t2 > 2 * n.windows[p].center - n.windows[p].width - 2 &&
								t2 < 2 * n.windows[p].center + n.windows[p].width + 2)
								inOpening = true;
						if (inOpening)
							continue;
						for (int face = -1; face <= 1; face += 2) {
							const nk_int64 q = 2 * w.pos + face * (w.thickness - 1);
							const nk_int64 px = w.orientation == NkPlanOrientation::NK_PlanOrientation_V ? q : t2,
										   py = w.orientation == NkPlanOrientation::NK_PlanOrientation_V ? t2 : q;
							if (!Covers(m, px, py, zb, zh)) {
								if (++grooves <= 3)
									detail +=
										NkString(" rainure ") + n.id + " (" + Integer(px) + ", " + Integer(py) + ") ;";
							}
						}
						break; // un point par mur suffit à voir la rainure ; les autres ne servent qu'à fuir les
							   // ouvertures
					}
				}
				// les niveaux du dessus (leur « vide » laisse la double hauteur ouverte)
				for (nk_size k = 0; k < n.rooms.Size(); ++k) {
					const NkPlanRoom &q = n.rooms[k];
					if (q.type == "vide")
						continue;
					const bool closed = !NkPlanIsOpenType(d, q.type);
					for (nk_size r = 0; r < q.rects.Size(); ++r) {
						const NkPlanRect &R = q.rects[r];
						for (int i = 0; i < 5; ++i)
							for (int j = 0; j < 5; ++j) {
								const nk_int64 px = (2 * R.x0 + (2 * R.x1 - 2 * R.x0) * (2 * i + 1) / 10) | 1;
								const nk_int64 py = (2 * R.y0 + (2 * R.y1 - 2 * R.y0) * (2 * j + 1) / 10) | 1;
								bool aboveVoid = false;
								for (nk_size jv = 0; jv < bldg.levels.Size() && !aboveVoid; ++jv)
									if (bldg.levels[jv].z == n.z + n.h)
										for (nk_size kv = 0; kv < bldg.levels[jv].rooms.Size(); ++kv)
											if (bldg.levels[jv].rooms[kv].type == "vide")
												for (nk_size rv = 0; rv < bldg.levels[jv].rooms[kv].rects.Size();
													 ++rv) {
													const NkPlanRect &V = bldg.levels[jv].rooms[kv].rects[rv];
													if (2 * V.x0 < px && px < 2 * V.x1 && 2 * V.y0 < py &&
														py < 2 * V.y1)
														aboveVoid = true;
												}
								// (23/12, soir, version 3) une TRÉMIE d'escalier droit est voulue : au-dessus d'un
								// escalier du niveau du dessous, le sol peut être ouvert ; le plafond d'un escalier
								// aussi. Sa place exacte est mesurée par « formes_escalier_droit » (ouverte au-dessus
								// des hautes marches, fermée ailleurs). Avant : « const bool sol = Couvre(...) » et «
								// toit = !fermee || aboveVoid || Couvre(...) ».
								bool onStair = false;
								for (nk_size jv = 0; jv < bldg.levels.Size() && !onStair; ++jv)
									if (bldg.levels[jv].z + bldg.levels[jv].h == n.z)
										for (nk_size kv = 0; kv < bldg.levels[jv].rooms.Size(); ++kv) {
											const NkPlanRoom &E = bldg.levels[jv].rooms[kv];
											if (!(E.type == "escalier") && !(E.type == "escalier_ext"))
												continue;
											for (nk_size rv = 0; rv < E.rects.Size(); ++rv) {
												const NkPlanRect &V = E.rects[rv];
												if (2 * V.x0 < px && px < 2 * V.x1 && 2 * V.y0 < py && py < 2 * V.y1)
													onStair = true;
											}
										}
								const bool stair = q.type == "escalier" || q.type == "escalier_ext";
								const bool floor = onStair || Covers(m, px, py, zb - D2, zb);
								const bool roof = !closed || aboveVoid || stair || Covers(m, px, py, zh - D2, zh);
								if (!floor || !roof) {
									if (++roofs <= 3)
										detail += NkString(" ") + (floor ? "toit" : "sol") + " ouvert " + n.id + "/" +
												  q.id + " ;";
								}
							}
					}
				}
			}
		}
		return grooves == 0 && roofs == 0;
	}

	/// (23/12) Les matières : les murs, les sols et les toits n'en partagent aucune, et chacune est décrite (Kd) dans
	/// le .mtl, avec une couleur à elle.
	bool DistinctMaterials(const NkPlanModel &m, NkString &detail) {
		const NkString mtl = NkPlanModelMtl(m);
		NkVector<NkString> walls, floors, roofs;
		auto add = [](NkVector<NkString> &v, const NkString &s) {
			for (nk_size i = 0; i < v.Size(); ++i)
				if (v[i] == s)
					return;
			v.PushBack(s);
		};
		// par le GENRE des boîtes, pas par le nom des objets (première version : « _toit_ » dans le nom ; un niveau
		// nommé « i_toit » rangeait ses murs parmi les toits)
		for (nk_size i = 0; i < m.boxes.Size(); ++i) {
			const NkString &mat = m.materials[static_cast<nk_size>(m.boxes[i].object)];
			const NkPlanBoxKind g = m.boxes[i].kind;
			if (g == NkPlanBoxKind::NK_PlanBoxKind_Wall || g == NkPlanBoxKind::NK_PlanBoxKind_Around_Opening)
				add(walls, mat);
			else if (g == NkPlanBoxKind::NK_PlanBoxKind_Floor)
				add(floors, mat);
			else if (g == NkPlanBoxKind::NK_PlanBoxKind_Ceiling)
				add(roofs, mat);
		}
		bool ok = !walls.Empty() && !floors.Empty() && !roofs.Empty();
		NkVector<NkString> kd;
		auto check = [&](const NkVector<NkString> &v, const NkVector<NkString> &a, const NkVector<NkString> &b,
						 const char *quoi) {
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
				const nk_size p = Find(mtl, (NkString("newmtl ") + v[i] + "\nKd ").CStr(), 0);
				if (p >= mtl.Length()) {
					ok = false;
					detail += NkString(" « ") + v[i] + " » absente du .mtl ;";
					continue;
				}
				nk_size next = 0;
				const NkString c = After(mtl, p, "Kd ", "\n", next);
				for (nk_size j = 0; j < kd.Size(); ++j)
					if (kd[j] == c) {
						ok = false;
						detail += NkString(" couleur « ") + c + " » en double ;";
					}
				kd.PushBack(c);
			}
		};
		check(walls, floors, roofs, "les murs");
		check(floors, walls, roofs, "les sols");
		check(roofs, walls, floors, "les toits");
		if (ok)
			detail = Integer(static_cast<nk_int64>(walls.Size() + floors.Size() + roofs.Size())) +
					 " matières : murs « " + walls[0] + " », sols « " + floors[0] + " »" +
					 (floors.Size() > 1 ? NkString(" (et ") + Integer(static_cast<nk_int64>(floors.Size() - 1)) + ")"
										: NkString()) +
					 ", toits « " + roofs[0] + " »";
		return ok;
	}

	/// Le nombre d'objets de l'OBJ dont le nom commence par `prefixe` et qui ont au moins une face.
	nk_int32 ObjectsWithPrefix(const ReadObj &o, const NkString &prefix) {
		NkVector<nk_int32> seen;
		seen.Resize(o.names.Size());
		for (nk_size i = 0; i < seen.Size(); ++i)
			seen[i] = 0;
		for (nk_size t = 0; t < o.objectFace.Size(); ++t)
			if (o.objectFace[t] >= 0)
				seen[static_cast<nk_size>(o.objectFace[t])] = 1;
		nk_int32 n = 0;
		for (nk_size i = 0; i < o.names.Size(); ++i)
			if (seen[i] && Find(o.names[i], prefix.CStr(), 0) == 0)
				++n;
		return n;
	}

	NkString openingsPerLevel; ///< le relevé « niveau : ouvertures (vitrées) » du dernier CheckModel, pour les verdicts

	/// Vérifie la maquette d'un document : faux (et le détail) au premier écart.
	bool CheckModel(const NkPlanDocument &d, const NkPlanModel &m, const NkString &obj, NkString &detail,
					nk_int64 &total6) {
		ReadObj o;
		NkString err;
		detail = NkString();
		total6 = 0;
		if (!ReadObjText(obj, o, err)) {
			detail = NkString("OBJ illisible : ") + err;
			return false;
		}
		bool ok = true;
		nk_size edges = 0, doubles = 0, degenerate = 0;
		Closure(o, edges, doubles, degenerate);
		const nk_size badly = BadlyTurned(o);
		if (edges || doubles || degenerate || badly) {
			ok = false;
			detail += NkString(" maillage : ") + Integer(static_cast<nk_int64>(edges)) + " arêtes de bord, " +
					  Integer(static_cast<nk_int64>(doubles)) + " doublées, " +
					  Integer(static_cast<nk_int64>(degenerate)) + " triangles dégénérés, " +
					  Integer(static_cast<nk_int64>(badly)) + " sans normale sortante ;";
		}
		static const char *const kWalls[3] = {"murs", "murets", "ouverture_"};
		// plan : toutes les ouvertures écrites ; onWall : celles qui tombent sur un mur plein (calculé sans la
		// maquette). Une baie entre deux espaces sans mur n'a rien à percer : elle est dite, pas comptée (vu sur un
		// immeuble : 2 baies entre parties communes ouvertes ; première version : percées == plan, rouge à tort)
		nk_int32 plan = 0, onWall = 0;
		openingsPerLevel = NkString();
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			for (nk_size in = 0; in < d.buildings[b].levels.Size(); ++in) {
				const NkPlanLevel &n = d.buildings[b].levels[in];
				plan += static_cast<nk_int32>(n.doors.Size() + n.windows.Size());
				const NkString pre = d.buildings[b].id + "_" + n.id + "_";
				const nk_int64 read = Volume6(o, pre, kWalls, 3);
				const nk_int32 before = onWall;
				nk_int32 glazed = 0;
				const nk_int64 calc = ComputedWallVolume6(d, n, onWall, &glazed);
				if (read != calc) {
					ok = false;
					detail += NkString(" ") + n.id + " : murs " + Raw(read) + " au lieu de " + Raw(calc) +
							  " (6 × demi-unités cubes) ;";
				}
				// (23/12) NIVEAU PAR NIVEAU, lu dans l'OBJ : une ouverture percée = un objet « ouverture_ » (son allège
				// ou son linteau), une vitrée = un objet « vitrage_ ». Attendus : ceux du plan qui tombent sur un mur.
				const nk_int32 holesObj = ObjectsWithPrefix(o, pre + "ouverture_"),
							   glassesObj = ObjectsWithPrefix(o, pre + "vitrage_");
				if (holesObj != onWall - before || glassesObj != glazed) {
					ok = false;
					detail += NkString(" ") + n.id + " : OBJ " + Integer(holesObj) + " ouvertures et " +
							  Integer(glassesObj) + " vitrages, plan " + Integer(onWall - before) + " et " +
							  Integer(glazed) + " ;";
				}
				openingsPerLevel += NkString(n.id) + " " + Integer(holesObj) +
									(glassesObj ? NkString(" (") + Integer(glassesObj) + " vitrées)" : NkString()) +
									", ";
			}
		total6 = Volume6(o, NkString(), nullptr, 0);
		if (m.openings != onWall || m.openings + static_cast<nk_int32>(m.unplacedOpenings.Size()) != plan) {
			ok = false;
			detail += NkString(" ") + Integer(m.openings) + " ouvertures percées pour " + Integer(onWall) +
					  " sur un mur (" + Integer(plan) + " au plan) ;";
			for (nk_size i = 0; i < m.unplacedOpenings.Size(); ++i)
				detail += NkString(" [") + m.unplacedOpenings[i] + "]";
		}
		// (23/12) l'enveloppe (aucune rainure, aucun toit ouvert) et les matières
		nk_int32 grooves = 0, roofs = 0;
		NkString probe;
		if (!Envelope(d, m, grooves, roofs, probe)) {
			ok = false;
			detail += NkString(" enveloppe : ") + Integer(grooves) + " rainure(s), " + Integer(roofs) +
					  " sol(s) ou toit(s) ouvert(s) :" + probe;
		}
		NkString mat;
		if (!DistinctMaterials(m, mat)) {
			ok = false;
			detail += NkString(" matières :") + mat;
		}
		return ok;
	}

	/// Le nom d'un chemin sans son dossier (« E:/x/maison » -> « maison »).
	NkString BaseName(const char *path) {
		const char *p = path;
		for (const char *c = path; *c; ++c)
			if (*c == '/' || *c == '\\')
				p = c + 1;
		return NkString(p);
	}

	bool WriteText(const char *path, const NkString &t) {
		NkVector<nk_uint8> b;
		b.Resize(t.Length());
		for (nk_size i = 0; i < t.Length(); ++i)
			b[i] = static_cast<nk_uint8>(t.CStr()[i]);
		return NkFile::WriteAllBytes(path, b);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// La version 2 du format (« monte ») et le sens de montée dessiné ; la table des usages
	// ---------------------------------------------------------------------------------------------------------------
	void BenchVersion2() {
		// deux escaliers inventés : esc1 monte vers -y (le long de son grand côté), esc2 vers -x. Attendu, écrit avant
		// : la flèche de esc1 a sa tête plus bas (y) que son pied, celle de esc2 plus à gauche (x) ; le texte réécrit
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
		NkPlanError e;
		if (!ReadText(kV2, d, e)) {
			Verdict(false, "format_version_2", e.message);
			return;
		}
		const NkString t = NkPlanWrite(d);
		NkString ou;
		const bool reread = NkPlanRead(t.CStr(), t.Length(), d2, e) && NkPlanEqual(d, d2, ou) && NkPlanWrite(d2) == t;
		const bool v2 = Find(t, "nkplan 2\n", 0) == 0 && Find(t, " monte -y\n", 0) < t.Length() && d.version == 2;
		Verdict(reread && v2, "format_version_2",
				reread && v2 ? NkString("« nkplan 2 » et « monte » lus, réécrits, relus égaux")
							 : NkString("diffère : ") + ou + " / " + t);
		// l'ancien format : « nkplan 1 » se réécrit « nkplan 1 » ; « monte » y est refusé ; une version 4 est refusée
		// (la 3 est lue depuis les formes)
		NkPlanDocument m;
		const bool v1 = ReadText(kHouse, m, e) && Find(NkPlanWrite(m), "nkplan 1\n", 0) == 0;
		NkString t1(kV2);
		t1 = NkString("nkplan 1") + NkString(t1.CStr() + 8);
		NkPlanDocument x;
		NkPlanError e1, e3;
		const bool rejection1 =
			!ReadText(t1.CStr(), x, e1) && Find(e1.message, "demande la version 2", 0) < e1.message.Length();
		// (23/12, formes) la version 3 est lue désormais : la version refusée devient la 4. Avant :
		// const NkString t3 = NkString("nkplan 3") + NkString(kV2 + 8);
		// (26/12) la version 4 est lue (les hauteurs de mur) : la version refusée devient la 5. Avant : « nkplan 4 »
		const NkString t3 = NkString("nkplan 5") + NkString(kV2 + 8);
		const bool rejection3 = !ReadText(t3.CStr(), x, e3) && Find(e3.message, "inconnue", 0) < e3.message.Length();
		Verdict(v1 && rejection1 && rejection3, "format_version_1_telle_quelle",
				v1 && rejection1 && rejection3
					? NkString("« nkplan 1 » réécrit tel quel ; « ") + e1.message + " » ; « " + e3.message + " »"
					: NkString("version 1 : ") + (v1 ? "ok" : "réécrite autrement") + " ; refus : « " + e1.message +
						  " » « " + e3.message + " »");
		// le sens dessiné : relu dans `data-fleche` (pied puis tête, unités réelles)
		const NkString svg = NkPlanSvgLevel(d, 0, 0, 1, 1);
		auto arrow = [&svg](const char *id, nk_int64 *v4) {
			const nk_size i = Find(svg, (NkString("data-escalier=\"") + id + "\"").CStr(), 0);
			if (i >= svg.Length())
				return false;
			nk_size next = 0;
			const NkString f = After(svg, i, "data-fleche=\"", "\"", next);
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
		const bool read = arrow("esc1", a) && arrow("esc2", b);
		const bool direction = read && a[0] == a[2] && a[3] < a[1] && b[1] == b[3] && b[2] < b[0];
		Verdict(direction, "escalier_sens_de_montee",
				direction ? NkString("esc1 monte vers -y, esc2 vers -x : les flèches dessinées vont dans le sens écrit")
						  : NkString("flèches : esc1 ") + Integer(a[0]) + " " + Integer(a[1]) + " -> " + Integer(a[2]) +
								" " + Integer(a[3]) + ", esc2 " + Integer(b[0]) + " " + Integer(b[1]) + " -> " +
								Integer(b[2]) + " " + Integer(b[3]));
	}

	// (version 4) LA HAUTEUR PARTICULIÈRE D'UN MUR : un plan d'avant se relit et se réécrit à l'octet près, sans «
	// hauteur_mur » ; avec la ligne, le plan passe à « nkplan 4 », se relit égal ; en version 3 la ligne est refusée ;
	// dans le volume, le mur sud d'une pièce de 4 × 3 m monte à 1,00 m et les autres gardent l'étage.
	void BenchWallHeight() {
		static const char *const kRoom =
			"nkplan 1\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\n    piece p chambre \"P\" rect 0 0 4 3\n";
		NkPlanDocument d, d2, x;
		NkPlanError e, e3;
		if (!ReadText(kRoom, d, e)) {
			Verdict(false, "format_hauteur_mur", e.message);
			return;
		}
		const NkString before = NkPlanWrite(d);
		NkPlanModel m0, m1;
		NkPlanBuildModel(d, m0);
		NkPlanWallHeight h;
		h.orientation = NkPlanOrientation::NK_PlanOrientation_H;
		h.pos = 0;
		h.de = 0;
		h.a = 40000;
		h.h = 10000;
		d.buildings[0].levels[0].wallHeights.PushBack(h);
		const NkString t = NkPlanWrite(d);
		NkString ou;
		const bool reread = NkPlanRead(t.CStr(), t.Length(), d2, e) && NkPlanEqual(d, d2, ou) && NkPlanWrite(d2) == t;
		const bool v4 = Find(t, "nkplan 4\n", 0) == 0 && Find(t, "hauteur_mur h 0 0 4 1\n", 0) < t.Length();
		NkString t3 = NkString("nkplan 3") + NkString(t.CStr() + 8);
		const bool refusal =
			!ReadText(t3.CStr(), x, e3) && Find(e3.message, "demande la version 4", 0) < e3.message.Length();
		Verdict(Find(before, "nkplan 1\n", 0) == 0 && Find(before, "hauteur_mur", 0) >= before.Length() && reread &&
					v4 && refusal,
				"format_hauteur_mur",
				NkString("relu=") + (reread ? "1" : "0") + " v4=" + (v4 ? "1" : "0") +
					" refus3=" + (refusal ? "1" : "0") + " " + t);
		// le volume : le haut du mur au milieu du côté sud (y = 0) et du côté nord (y = 3 m), en demi-unités
		NkPlanBuildModel(d, m1);
		auto top = [](const NkPlanModel &m, nk_int64 y) {
			nk_int64 z = 0;
			for (nk_size i = 0; i < m.boxes.Size(); ++i) {
				const NkPlanBox &b = m.boxes[i];
				if (b.kind == NkPlanBoxKind::NK_PlanBoxKind_Wall && b.z0 < 60000 && b.x0 <= 40000 && 40000 <= b.x1 &&
					b.y0 <= y && y <= b.y1 && b.z1 > z) // sans l'acrotère
					z = b.z1;
			}
			return z;
		};
		const bool volume = top(m0, 0) == 60000 && top(m1, 0) == 20000 && top(m1, 60000) == 60000;
		Verdict(volume, "maquette_hauteur_mur",
				NkString::Format("sud %lld puis %lld, nord %lld (demi-unités)", static_cast<long long>(top(m0, 0)),
								 static_cast<long long>(top(m1, 0)), static_cast<long long>(top(m1, 60000))));
	}

	void BenchUses() {
		// la table des usages, attendus écrits avant : la buanderie et la laverie n'ont JAMAIS de douche
		struct TestCase {
				const char *type, *name;
				bool wc;
				const char *expected;
		};

		static const TestCase kCase[] = {{"eau", "Buanderie", false, "lave_linge,evier,"},
										 {"eau", "Laverie", false, "lave_linge,evier,"},
										 {"eau", "Douche des\nparents", false, "douche,lavabo,"},
										 {"eau", "WC", true, "wc,"},
										 {"eau", "Vestiaire,\nWC", false, "wc,lave_mains,"},
										 {"eau", "Salle de bain", false, "baignoire,lavabo,"},
										 {"eau", "Salle\nd'eau", false, "douche,lavabo,"},
										 {"garage", "Garage", false, "voiture,"},
										 {"dressing", "Dressing", false, "penderie,"},
										 {"chambre", "Chambre", false, "lit,"},
										 {"circ", "Couloir", false, ""}};
		NkString bad;
		for (const TestCase &c : kCase) {
			NkPlanRoom q;
			q.type = c.type;
			q.name = c.name;
			q.wc = c.wc;
			NkPlanFurnitureItem t[4];
			const int n = NkPlanFurnitureOf(q, t, 4);
			NkString s;
			for (int k = 0; k < n; ++k)
				s += NkString(t[k].name) + ",";
			if (!(s == c.expected))
				bad += NkString(" ") + c.name + " : « " + s + " » au lieu de « " + c.expected + " » ;";
		}
		Verdict(
			bad.Empty(), "dessin_table_des_usages",
			bad.Empty()
				? NkString(
					  "11 pièces : buanderie et laverie sans douche (lave-linge, évier), WC, bain, garage, dressing...")
				: NkString("écarts :") + bad);
	}

	void BenchModel() {
		// 1. une pièce seule de 4 × 5 m, murs extérieurs de 0,20 m, étage de 3 m, une porte de 0,90 m (2,10 m de haut)
		// et une fenêtre de 1,20 × 1,00 m. CALCULÉ À LA MAIN, avant la mesure (règle du 23/12 : murs extérieurs sur
		// toute la hauteur d'étage, le toit entre les murs) :
		//   union des murs = 4,20 × 5,20 - 3,80 × 4,80 = 3,60 m² ; × 3,00 = 10,80 m³ ;
		//   moins la porte 0,90 × 2,10 × 0,20 = 0,378 et la fenêtre 1,20 × 1,00 × 0,20 = 0,24 : MURS = 10,182 m³ ;
		//   dalle de sol 4 × 5 × 0,20 = 4 m³, toit entre les murs 3,80 × 4,80 × 0,20 = 3,648 m³ : TOUT = 17,83 m³.
		//   1 m³ = 8e12 demi-unités cubes : 6 × 10,182 × 8e12 = 488 736 000 000 000 ; 6 × 17,83 × 8e12 = 855 840 000
		//   000 000.
		// (Première règle, murs sous la dalle et plafond sur toute la pièce : 9,462 et 17,462 m³.)
		//   (23/12) LES MENUISERIES, dans le trou, cadre 0,05 de face sur 0,07 de profondeur :
		//   porte : 2 montants 0,05 × 0,07 × 2,10 = 0,0147, la traverse haute 0,80 × 0,05 × 0,07 = 0,0028, le vantail
		//   plein (porte vers dehors) 0,80 × 0,04 × 2,05 = 0,0656 ;
		//   fenêtre : 2 montants 0,05 × 0,07 × 1,00 = 0,007, 2 traverses 1,10 × 0,05 × 0,07 = 0,0077, le verre
		//   1,10 × 0,90 × 0,02 = 0,0198. MENUISERIES = 0,1176 m³ : 6 × 0,1176 × 8e12 = 5 644 800 000 000 ;
		//   TOUT = 17,83 + 0,1176 = 17,9476 m³ : 861 484 800 000 000.
		//   (FORMES-2) L'ACROTÈRE du toit plat, sur l'axe des quatre murs : 2 × (4 + 5) = 18 m × 0,20 × 0,50 = 1,80 m³
		//   ; TOUT = 17,9476 + 1,80 = 19,7476 m³ : 6 × 19,7476 × 8e12 = 947 884 800 000 000.
		const char *kRoom = "nkplan 1\n"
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
		NkPlanError e;
		if (!ReadText(kRoom, p, e)) {
			Verdict(false, "maquette_piece_a_la_main", e.message);
			return;
		}
		NkPlanModel mp;
		NkPlanBuildModel(p, mp);
		const NkString objP = NkPlanModelObj(p, mp);
		ReadObj op;
		NkString err;
		const bool read = ReadObjText(objP, op, err);
		static const char *const kWalls[3] = {"murs", "murets", "ouverture_"};
		const nk_int64 walls = read ? Volume6(op, NkString("b_n0_"), kWalls, 3) : -1,
					   all = read ? Volume6(op, NkString(), nullptr, 0) : -1;
		static const char *const kJoinery[3] = {"menuiserie_", "vitrage_", "vantail_"};
		const nk_int64 menu = read ? Volume6(op, NkString("b_n0_"), kJoinery, 3) : -1;
		// (avant les menuiseries : tout == 855840000000000LL ; avant l'acrotère : 861484800000000LL ; gardés pour
		// mémoire)
		const bool byHand = walls == 488736000000000LL && menu == 5644800000000LL && all == 947884800000000LL &&
							mp.openings == 2 && mp.glazings == 1;
		Verdict(byHand, "maquette_piece_a_la_main",
				byHand ? NkString("murs 10,182 m³, menuiseries 0,1176 m³ (1 vitrage), acrotère 1,80 m³, tout 19,7476 "
								  "m³, 2 ouvertures percées : égaux au calcul à la main")
					   : NkString("murs ") + Raw(walls) + ", menuiseries " + Raw(menu) + ", tout " + Raw(all) + ", " +
							 Integer(mp.openings) + " ouvertures, " + Integer(mp.glazings) + " vitrages (" + err + ")");
		// 2. la maison inventée : chaque niveau, ouvertures, fermeture
		NkPlanDocument d;
		if (!ReadText(kHouse, d, e)) {
			Verdict(false, "maquette_maison", e.message);
			return;
		}
		NkPlanModel m;
		NkPlanBuildModel(d, m);
		const char *output =
			env::GetEnvVar("NK_PLAN_MAQUETTE_EXEMPLE"); // base des fichiers : <base>.obj, .mtl, _vues.html
		const NkString mtllib = output && output[0] ? BaseName(output) + ".mtl" : NkString();
		const NkString obj = NkPlanModelObj(d, m, mtllib.CStr());
		NkString detail, materials;
		nk_int64 total6 = 0;
		const bool ok = CheckModel(d, m, obj, detail, total6);
		DistinctMaterials(m, materials);
		// (avant le 23/12 : m.ouvertures == 7, 5 portes et 2 fenêtres au rez, les étages sans fenêtre.) Aujourd'hui :
		// rez 9 (5 portes, 4 fenêtres), r1 6 (2 baies, 4 fenêtres), r2 6 (2 portes, 4 fenêtres) = 21, toutes sur un mur
		// ; vitrées : rez 4 fenêtres + la coulissante + la baie = 6, r1 6, r2 4 = 16.
		Verdict(ok && total6 > 0 && m.openings == 21 && m.glazings == 16 && m.unplacedOpenings.Empty(),
				"maquette_maison",
				ok ? NkString("murs de chaque niveau = calcul ; ") + Integer(m.openings) +
						 " ouvertures percées = plan, par niveau dans l'OBJ (" + openingsPerLevel +
						 Integer(m.glazings) + " vitrages) ; " + Integer(static_cast<nk_int64>(m.boxes.Size())) +
						 " boîtes fermées ; façades sans rainure, aucun toit ouvert ; " + materials
				   : NkString("écarts :") + detail);
		if (output && output[0]) {
			const bool e1 = WriteText((NkString(output) + ".obj").CStr(), obj);
			const bool e2 = WriteText((NkString(output) + "_vues.html").CStr(), NkPlanModelViews(d, m));
			const bool e3 = WriteText((NkString(output) + ".mtl").CStr(), NkPlanModelMtl(m));
			Verdict(e1 && e2 && e3, "maquette_exemple_ecrite", NkString(output) + ".obj, .mtl et _vues.html");
		}
		// 3. (23/12) un niveau EN RETRAIT, inventé : le rez de 8 × 6 m, l'étage sur sa moitié ouest. Attendu : la
		// moitié est du rez a son toit (première version : plafond au dernier niveau seulement, le rez restait ouvert
		// au ciel)
		const char *kTiers = "nkplan 1\n"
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
		if (!ReadText(kTiers, g, e)) {
			Verdict(false, "maquette_niveau_en_retrait", e.message);
			return;
		}
		NkPlanModel mg;
		NkPlanBuildModel(g, mg);
		NkString dg;
		nk_int64 tg = 0;
		const bool okG = CheckModel(g, mg, NkPlanModelObj(g, mg), dg, tg);
		Verdict(
			okG, "maquette_niveau_en_retrait",
			okG ? NkString("le rez en retrait a son toit là où l'étage ne pose rien ; murs = calcul ; maillage fermé")
				: NkString("écarts :") + dg);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 7. (23/12, lot 5) Les façades et les coupes, RELUES : les hauteurs écrites et dessinées = le plan et l'OBJ ;
	// les ouvertures d'une façade = celles du plan de ce côté, à leur place ; les pièces coupées = celles que le plan
	// de coupe traverse ; l'escalier dessiné marche par marche. Le banc ne lit pas le code des vues : il recalcule
	// le côté d'une ouverture en sondant les pièces de part et d'autre du mur, l'étendue du bâtiment dans l'OBJ, et
	// l'occultation par la règle du prototype (une pièce fermée du même niveau, devant, sur toute la largeur).
	// ---------------------------------------------------------------------------------------------------------------
	/// La valeur de l'attribut « nom » de l'élément qui contient la position « i » (de son « < » à son « > »).
	NkString AttributeOf(const NkString &s, nk_size i, const char *name) {
		nk_size a = i;
		while (a > 0 && s.CStr()[a] != '<')
			--a;
		const nk_size z = Find(s, ">", i);
		const NkString key = NkString(" ") + name + "=\"";
		const nk_size p = Find(s, key.CStr(), a);
		if (p >= z)
			return NkString();
		const nk_size d = p + key.Length();
		return NkString(s.CStr() + d, Find(s, "\"", d) - d);
	}

	/// Un nombre écrit (« 12.5 », « -3 ») en dix-millièmes ; une coordonnée de feuille (mm) en centièmes de mm.
	nk_int64 Read4(const NkString &t) {
		nk_int64 v = 0;
		return NkPlanParseNumber(t.CStr(), v) ? v : -999999999;
	}

	nk_int64 ReadHundredths(const NkString &t) {
		return Read4(t) / 100;
	}

	nk_int64 ReadInteger(const NkString &t) {
		return Read4(t) / 10000;
	}

	nk_int64 Gap(nk_int64 a, nk_int64 b) {
		return a > b ? a - b : b - a;
	}

	/// L'arrondi au plus proche de la feuille (son contrat écrit : une longueur réelle x 10 / échelle, arrondie).
	nk_int64 DivRoundBench(nk_int64 a, nk_int64 b) {
		return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b);
	}

	/// L'étendue des sommets de l'OBJ dont l'objet commence par « prefixe » : x, y du plan et hauteur (demi-unités).
	struct ObjExtent {
			nk_int64 x0 = 0, x1 = 0, y0 = 0, y1 = 0, z0 = 0, z1 = 0;
			bool empty = true;
	};

	ObjExtent ExtentInObj(const ReadObj &o, const NkString &prefix) {
		ObjExtent e;
		for (nk_size t = 0; t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] < 0 || Find(o.names[static_cast<nk_size>(o.objectFace[t])], prefix.CStr(), 0) != 0)
				continue;
			for (nk_size c = 0; c < 3; ++c) {
				const nk_size v = static_cast<nk_size>(o.f[3 * t + c]);
				const nk_int64 x = o.v[3 * v], z = o.v[3 * v + 1], y = -o.v[3 * v + 2]; // OBJ : x, hauteur, -y
				if (e.empty) {
					e.x0 = e.x1 = x, e.y0 = e.y1 = y, e.z0 = e.z1 = z;
					e.empty = false;
				}
				e.x0 = x < e.x0 ? x : e.x0, e.x1 = x > e.x1 ? x : e.x1;
				e.y0 = y < e.y0 ? y : e.y0, e.y1 = y > e.y1 ? y : e.y1;
				e.z0 = z < e.z0 ? z : e.z0, e.z1 = z > e.z1 ? z : e.z1;
			}
		}
		return e;
	}

	/// La pièce qui contient (x, y) strictement, -1 sinon (le banc a la sienne : il ne lit pas celle du dessin).
	nk_int32 RoomAt(const NkPlanLevel &n, nk_int64 x, nk_int64 y) {
		for (nk_size i = 0; i < n.rooms.Size(); ++i)
			for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
				const NkPlanRect &r = n.rooms[i].rects[k];
				if (r.x0 < x && x < r.x1 && r.y0 < y && y < r.y1)
					return static_cast<nk_int32>(i);
			}
		return -1;
	}

	/// Vrai si un triangle de l'OBJ posé tout entier devant « seuil » (la profondeur de la vue depuis « face ») couvre
	/// le point (pu, pz) de la vue. Les triangles vus par la tranche (aire projetée nulle) ne couvrent rien.
	bool CoveredInObj(const ReadObj &o, const ObjExtent &e, const NkString &face, nk_int64 threshold, nk_int64 pu,
					  nk_int64 pz) {
		const int f = face == "-y" ? 0 : face == "+y" ? 1 : face == "+x" ? 2 : 3;
		for (nk_size t = 0; t < o.objectFace.Size(); ++t) {
			nk_int64 u[3], z[3];
			bool front = true;
			for (nk_size c = 0; c < 3 && front; ++c) {
				const nk_size v = static_cast<nk_size>(o.f[3 * t + c]);
				const nk_int64 x = o.v[3 * v], y = -o.v[3 * v + 2];
				z[c] = o.v[3 * v + 1];
				const nk_int64 p = f == 0 ? y : f == 1 ? -y : f == 2 ? -x : x;
				u[c] = f == 0 ? x - e.x0 : f == 1 ? e.x1 - x : f == 2 ? y - e.y0 : e.y1 - y;
				front = p <= threshold;
			}
			if (!front)
				continue;
			const nk_int64 area = (u[1] - u[0]) * (z[2] - z[0]) - (z[1] - z[0]) * (u[2] - u[0]);
			if (area == 0)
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
	struct ExpectedOpening {
			NkString id, face;
			nk_int64 u0 = 0, u1 = 0, z0 = 0, z1 = 0;
			bool hidden =
				false; ///< aucun de ses 9 points n'est vu : chacun tombe sur un triangle de l'OBJ posé devant son mur
			bool hiddenProto =
				false;		   ///< la règle du prototype : une pièce fermée du même niveau devant, sur toute la largeur
			bool view = false; ///< retrouvée sur la feuille
	};

	void ExpectedOpenings(const NkPlanDocument &d, const NkPlanBuilding &b, const ReadObj &obj, const ObjExtent &e,
						  NkVector<ExpectedOpening> &A) {
		A.Clear();
		for (nk_size in = 0; in < b.levels.Size(); ++in) {
			const NkPlanLevel &n = b.levels[in];
			auto exterior = [&](nk_int32 p) {
				return p < 0 || NkPlanIsOpenType(d, n.rooms[static_cast<nk_size>(p)].type);
			};
			auto place = [&](const NkString &name, NkPlanOrientation s, nk_int64 pos, nk_int64 center, nk_int64 width,
							 nk_int64 bottom, nk_int64 top) {
				// sonder 0,30 m de part et d'autre du mur, au milieu de l'ouverture
				const nk_int32 before = s == NkPlanOrientation::NK_PlanOrientation_H ? RoomAt(n, center, pos - 3000)
																					 : RoomAt(n, pos - 3000, center);
				const nk_int32 after = s == NkPlanOrientation::NK_PlanOrientation_H ? RoomAt(n, center, pos + 3000)
																					: RoomAt(n, pos + 3000, center);
				if (exterior(before) == exterior(after))
					return;
				const bool outsideBefore = exterior(before); // on regarde depuis le côté extérieur
				ExpectedOpening a;
				a.id = n.id + "/" + name;
				a.face = s == NkPlanOrientation::NK_PlanOrientation_H ? (outsideBefore ? "-y" : "+y")
																	  : (outsideBefore ? "-x" : "+x");
				const nk_int64 g = 2 * center - width, h = 2 * center + width; // demi-unités le long du mur
				if (a.face == "-y")
					a.u0 = g - e.x0, a.u1 = h - e.x0;
				else if (a.face == "+y")
					a.u0 = e.x1 - h, a.u1 = e.x1 - g;
				else if (a.face == "+x")
					a.u0 = g - e.y0, a.u1 = h - e.y0;
				else
					a.u0 = e.y1 - h, a.u1 = e.y1 - g;
				const nk_int64 ceiling = n.h - NK_PLAN_SLAB;
				a.z0 = 2 * (n.z + bottom);
				a.z1 = 2 * (n.z + (top < ceiling ? top : ceiling));
				// la règle du prototype : une pièce fermée du même niveau, devant le mur, sur toute la largeur
				for (nk_size i = 0; i < n.rooms.Size() && !a.hiddenProto; ++i) {
					if (exterior(static_cast<nk_int32>(i)))
						continue;
					for (nk_size k = 0; k < n.rooms[i].rects.Size() && !a.hiddenProto; ++k) {
						const NkPlanRect &r = n.rooms[i].rects[k];
						const nk_int64 c0 = center - width / 2, c1 = center + width / 2;
						if (s == NkPlanOrientation::NK_PlanOrientation_H)
							a.hiddenProto = r.x0 <= c0 && c1 <= r.x1 && (outsideBefore ? r.y1 < pos : r.y0 > pos);
						else
							a.hiddenProto = r.y0 <= c0 && c1 <= r.y1 && (outsideBefore ? r.x1 < pos : r.x0 > pos);
					}
				}
				// la vérité géométrique : les triangles de l'OBJ posés devant le nu extérieur du mur (la ligne du mur
				// moins la demi-épaisseur ext, en demi-unités), aux 9 points de l'ouverture
				const nk_int64 line = a.face == "-y" || a.face == "-x" ? 2 * pos : -2 * pos;
				a.hidden = true;
				for (int i = 0; i < 3 && a.hidden; ++i)
					for (int j = 0; j < 3 && a.hidden; ++j)
						a.hidden =
							CoveredInObj(obj, e, a.face, line - d.exteriorWall, a.u0 + (a.u1 - a.u0) * (2 * i + 1) / 6,
										 a.z0 + (a.z1 - a.z0) * (2 * j + 1) / 6);
				A.PushBack(a);
			};
			for (nk_size k = 0; k < n.doors.Size(); ++k) {
				const NkPlanDoor &p = n.doors[k];
				place(NkString("porte_") + p.type + "_" + Integer(static_cast<nk_int64>(k + 1)), p.orientation, p.pos,
					  p.center, p.width, 0, NK_PLAN_DOOR_HEIGHT);
			}
			for (nk_size k = 0; k < n.windows.Size(); ++k) {
				const NkPlanWindow &w = n.windows[k];
				place(NkString("fenetre_") + Integer(static_cast<nk_int64>(k + 1)), w.orientation, w.pos, w.center,
					  w.width, w.sill, w.sill + w.height);
			}
		}
	}

	/// Les cotes de niveau d'une vue (entre « deb » et « fin ») : chaque altitude écrite = le plan, à sa place.
	void CheckDimensions(const NkString &s, nk_size start, nk_size end, const NkPlanBuilding &b, const ObjExtent &e,
						 nk_int64 scale, nk_int64 oy, const NkString &view, NkString &detail, bool &ok) {
		nk_size views = 0;
		for (nk_size i = Find(s, "data-hauteur=\"", start); i < end; i = Find(s, "data-hauteur=\"", i + 1)) {
			const NkString id = AttributeOf(s, i, "data-niveau");
			const nk_int64 z = Read4(AttributeOf(s, i, "data-hauteur")), y = ReadHundredths(AttributeOf(s, i, "y1"));
			bool known = false;
			for (nk_size in = 0; in < b.levels.Size(); ++in)
				if (b.levels[in].id == id) {
					known = true;
					const nk_int64 expected = oy - DivRoundBench(2 * b.levels[in].z * 10, 2 * scale);
					if (z != b.levels[in].z || Gap(y, expected) > 1) {
						ok = false;
						detail += NkString(" ") + view + " : niveau " + id + " écrit " + NkPlanNumberText(z) +
								  " m au lieu de " + NkPlanNumberText(b.levels[in].z) + " (trait à " + Integer(y) +
								  " au lieu de " + Integer(expected) + ") ;";
					}
				}
			ok = ok && known;
			++views;
		}
		if (views != b.levels.Size()) {
			ok = false;
			detail += NkString(" ") + view + " : " + Integer(static_cast<nk_int64>(views)) + " cotes de niveau pour " +
					  Integer(static_cast<nk_int64>(b.levels.Size())) + " niveaux ;";
		}
		const nk_size j = Find(s, "data-sommet=\"", start);
		const nk_int64 vertex = j < end ? Read4(AttributeOf(s, j, "data-sommet")) : -1;
		if (vertex != e.z1 / 2 ||
			Gap(ReadHundredths(AttributeOf(s, j, "y1")), oy - DivRoundBench(e.z1 * 10, 2 * scale)) > 1) {
			ok = false;
			detail += NkString(" ") + view + " : sommet " + NkPlanNumberText(vertex) + " m, l'OBJ dit " +
					  NkPlanNumberText(e.z1 / 2) + " ;";
		}
	}

	/// Relit les façades et les coupes de chaque bâtiment ; « releve » : ce qui a été vu.
	bool CheckViews(const NkPlanDocument &d, const NkPlanModel &m, const NkString &obj, NkString &detail,
					NkString &survey) {
		ReadObj o;
		NkString err;
		detail = survey = NkString();
		if (!ReadObjText(obj, o, err)) {
			detail = NkString(" OBJ illisible : ") + err;
			return false;
		}
		bool ok = true;
		nk_int64 views = 0, hiddenCount = 0, rooms = 0, stairs = 0, outsideProto = 0;
		for (nk_size ib = 0; ib < d.buildings.Size(); ++ib) {
			const NkPlanBuilding &b = d.buildings[ib];
			const ObjExtent e = ExtentInObj(o, b.id + "_");
			// --- les façades
			const NkString f = NkPlanSvgFacades(d, m, ib, 1, 1);
			const nk_int64 scale = ReadInteger(AttributeOf(f, Find(f, "data-echelle=\"", 0), "data-echelle"));
			NkVector<ExpectedOpening> A;
			ExpectedOpenings(d, b, o, e, A);
			nk_int32 faces = 0;
			for (nk_size g = Find(f, "<g data-face=\"", 0); g < f.Length(); g = Find(f, "<g data-face=\"", g + 1)) {
				++faces;
				const nk_size end = Find(f, "<g data-face=\"", g + 1);
				const NkString face = AttributeOf(f, g, "data-face"), view = NkString("façade ") + face;
				const nk_int64 ox = ReadHundredths(AttributeOf(f, g, "data-ox")),
							   oy = ReadHundredths(AttributeOf(f, g, "data-oy"));
				const nk_int64 length = face == "-y" || face == "+y" ? e.x1 - e.x0 : e.y1 - e.y0;
				// la silhouette : ses bords = l'étendue du bâtiment dans l'OBJ, à l'échelle
				const nk_size s0 = Find(f, "data-silhouette=\"", g), s1 = Find(f, "</g>", s0);
				nk_int64 xa = 0, xb = 0, ya = 0, yb = 0;
				bool first = true;
				for (nk_size i = Find(f, "<rect ", s0); i < s1; i = Find(f, "<rect ", i + 1)) {
					const nk_int64 x = ReadHundredths(AttributeOf(f, i, "x")),
								   y = ReadHundredths(AttributeOf(f, i, "y"));
					const nk_int64 w = ReadHundredths(AttributeOf(f, i, "width")),
								   h = ReadHundredths(AttributeOf(f, i, "height"));
					xa = first || x < xa ? x : xa, xb = first || x + w > xb ? x + w : xb;
					ya = first || y < ya ? y : ya, yb = first || y + h > yb ? y + h : yb;
					first = false;
				}
				// (FORMES-4) les solides (coques, voûtes, sphères, coupoles, tours) entrent dans la silhouette en
				// polygones : le premier essai ne lisait que les rectangles des boîtes, et un plan à formes rougissait
				// à tort
				for (nk_size i = Find(f, "<polygon ", s0); i < s1; i = Find(f, "<polygon ", i + 1)) {
					NkVector<double> pts;
					if (!PointsOf(AttributeOf(f, i + 1, "points"), pts))
						continue;
					for (nk_size k = 0; k + 1 < pts.Size(); k += 2) {
						const nk_int64 x = static_cast<nk_int64>(pts[k] * 100.0 + (pts[k] < 0.0 ? -0.5 : 0.5));
						const nk_int64 y = static_cast<nk_int64>(pts[k + 1] * 100.0 + (pts[k + 1] < 0.0 ? -0.5 : 0.5));
						xa = first || x < xa ? x : xa, xb = first || x > xb ? x : xb;
						ya = first || y < ya ? y : ya, yb = first || y > yb ? y : yb;
						first = false;
					}
				}
				const nk_int64 exa = ox, exb = ox + DivRoundBench(length * 10, 2 * scale);
				const nk_int64 eya = oy - DivRoundBench(e.z1 * 10, 2 * scale),
							   eyb = oy - DivRoundBench(e.z0 * 10, 2 * scale);
				if (first || Gap(xa, exa) > 1 || Gap(xb, exb) > 1 || Gap(ya, eya) > 1 || Gap(yb, eyb) > 1) {
					ok = false;
					detail += NkString(" ") + view + " : silhouette " + Integer(xa) + ".." + Integer(xb) + " x " +
							  Integer(ya) + ".." + Integer(yb) + " au lieu de " + Integer(exa) + ".." + Integer(exb) +
							  " x " + Integer(eya) + ".." + Integer(eyb) + " ;";
				}
				CheckDimensions(f, g, end, b, e, scale, oy, view, detail, ok);
				// les ouvertures dessinées de ce côté
				for (nk_size i = Find(f, "data-ouverture=\"", g); i < end; i = Find(f, "data-ouverture=\"", i + 1)) {
					const NkString id = AttributeOf(f, i, "data-ouverture");
					const nk_int64 u0 = ReadInteger(AttributeOf(f, i, "data-u0")),
								   u1 = ReadInteger(AttributeOf(f, i, "data-u1"));
					const nk_int64 z0 = ReadInteger(AttributeOf(f, i, "data-z0")),
								   z1 = ReadInteger(AttributeOf(f, i, "data-z1"));
					const bool hidden = !AttributeOf(f, i, "data-cachee").Empty();
					const nk_int64 x = ReadHundredths(AttributeOf(f, i, "x")),
								   y = ReadHundredths(AttributeOf(f, i, "y"));
					ExpectedOpening *a = nullptr;
					for (nk_size k = 0; k < A.Size() && !a; ++k)
						if (A[k].id == id && A[k].face == face && !A[k].view)
							a = &A[k];
					if (!a) {
						ok = false;
						detail += NkString(" ") + view + " : " + id + " dessinée, le plan ne la met pas de ce côté ;";
						continue;
					}
					a->view = true;
					const bool place = u0 == a->u0 && u1 == a->u1 && z0 == a->z0 && z1 == a->z1 &&
									   Gap(x, ox + DivRoundBench(u0 * 10, 2 * scale)) <= 1 &&
									   Gap(y, oy - DivRoundBench(z1 * 10, 2 * scale)) <= 1;
					if (!place || hidden != a->hidden) {
						ok = false;
						detail += NkString(" ") + view + " : " + id +
								  (place ? NkString()
										 : NkString(" à u ") + Integer(u0) + ".." + Integer(u1) + ", z " + Integer(z0) +
											   ".." + Integer(z1) + " au lieu de " + Integer(a->u0) + ".." +
											   Integer(a->u1) + ", " + Integer(a->z0) + ".." + Integer(a->z1)) +
								  (hidden != a->hidden ? NkString(hidden ? " dite cachée" : " dite visible") +
															 ", l'OBJ dit le contraire"
													   : NkString()) +
								  " ;";
					}
					hiddenCount += hidden ? 1 : 0;
					views += hidden ? 0 : 1;
					outsideProto += a->hidden != a->hiddenProto ? 1 : 0; // l'écart chiffré à la règle du prototype
				}
			}
			for (nk_size k = 0; k < A.Size(); ++k)
				if (!A[k].view) {
					ok = false;
					detail += NkString(" ") + A[k].id + " (côté " + A[k].face + ") manque sur les façades ;";
				}
			if (faces != 4) {
				ok = false;
				detail += NkString(" ") + b.id + " : " + Integer(faces) + " façades ;";
			}
			// --- les coupes
			const NkString c = NkPlanSvgSections(d, m, ib, 1, 1);
			const nk_int64 scaleC = ReadInteger(AttributeOf(c, Find(c, "data-echelle=\"", 0), "data-echelle"));
			nk_int32 sections = 0;
			for (nk_size g = Find(c, "<g data-coupe=\"", 0); g < c.Length(); g = Find(c, "<g data-coupe=\"", g + 1)) {
				++sections;
				const nk_size end = Find(c, "<g data-coupe=\"", g + 1);
				const bool sectionA = AttributeOf(c, g, "data-coupe") == "A";
				const NkString view = NkString("coupe ") + (sectionA ? "A" : "B");
				const nk_int64 plan = Read4(AttributeOf(c, g, "data-plan")),
							   ox = ReadHundredths(AttributeOf(c, g, "data-ox")),
							   oy = ReadHundredths(AttributeOf(c, g, "data-oy"));
				CheckDimensions(c, g, end, b, e, scaleC, oy, view, detail, ok);
				// les pièces attendues : chaque rectangle que le plan traverse
				NkVector<NkString> expected;
				NkVector<nk_int64> bounds; // u0, u1, z0, z1
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					for (nk_size i = 0; i < n.rooms.Size(); ++i)
						for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
							const NkPlanRect &r = n.rooms[i].rects[k];
							if (sectionA ? !(r.x0 < plan && plan < r.x1) : !(r.y0 < plan && plan < r.y1))
								continue;
							expected.PushBack(n.id + "/" + n.rooms[i].id);
							bounds.PushBack(sectionA ? 2 * r.y0 - e.y0 : 2 * r.x0 - e.x0);
							bounds.PushBack(sectionA ? 2 * r.y1 - e.y0 : 2 * r.x1 - e.x0);
							bounds.PushBack(2 * n.z);
							bounds.PushBack(2 * (n.z + n.h - NK_PLAN_SLAB));
						}
				}
				NkVector<nk_int32> taken;
				taken.Resize(expected.Size());
				for (nk_size k = 0; k < taken.Size(); ++k)
					taken[k] = 0;
				for (nk_size i = Find(c, "data-piece=\"", g); i < end; i = Find(c, "data-piece=\"", i + 1)) {
					const NkString id = AttributeOf(c, i, "data-piece");
					const nk_int64 u0 = ReadInteger(AttributeOf(c, i, "data-u0")),
								   u1 = ReadInteger(AttributeOf(c, i, "data-u1"));
					const nk_int64 z0 = ReadInteger(AttributeOf(c, i, "data-z0")),
								   z1 = ReadInteger(AttributeOf(c, i, "data-z1"));
					const nk_int64 x = ReadHundredths(AttributeOf(c, i, "x")),
								   y = ReadHundredths(AttributeOf(c, i, "y"));
					bool found = false;
					for (nk_size k = 0; k < expected.Size() && !found; ++k)
						if (!taken[k] && expected[k] == id && bounds[4 * k] == u0 && bounds[4 * k + 1] == u1 &&
							bounds[4 * k + 2] == z0 && bounds[4 * k + 3] == z1 &&
							Gap(x, ox + DivRoundBench(u0 * 10, 2 * scaleC)) <= 1 &&
							Gap(y, oy - DivRoundBench(z1 * 10, 2 * scaleC)) <= 1)
							taken[k] = 1, found = true;
					if (!found) {
						ok = false;
						detail += NkString(" ") + view + " : " + id + " dessinée à u " + Integer(u0) + ".." +
								  Integer(u1) + ", z " + Integer(z0) + ".." + Integer(z1) +
								  ", le plan ne la coupe pas là ;";
					}
					++rooms;
				}
				for (nk_size k = 0; k < expected.Size(); ++k)
					if (!taken[k]) {
						ok = false;
						detail += NkString(" ") + view + " : " + expected[k] +
								  " traversée par le plan, absente de la coupe ;";
					}
				// l'escalier : 2 x marches + 1 points, du sol de son niveau au suivant, sur toute sa longueur
				for (nk_size i = Find(c, "data-escalier=\"", g); i < end; i = Find(c, "data-escalier=\"", i + 1)) {
					const NkString id = AttributeOf(c, i, "data-escalier");
					const nk_int64 steps = ReadInteger(AttributeOf(c, i, "data-marches"));
					const NkString pts = AttributeOf(c, i, "points");
					NkVector<nk_int64> v; // x, y, x, y...
					NkString count;
					for (nk_size k = 0; k <= pts.Length(); ++k) {
						const char ch = k < pts.Length() ? pts.CStr()[k] : ' ';
						if (ch == ',' || ch == ' ') {
							if (!count.Empty())
								v.PushBack(ReadHundredths(count));
							count = NkString();
						} else
							count.Append(ch);
					}
					bool good = false;
					for (nk_size in = 0; in < b.levels.Size() && !good; ++in) {
						const NkPlanLevel &n = b.levels[in];
						for (nk_size p = 0; p < n.rooms.Size() && !good; ++p) {
							const NkPlanRoom &q = n.rooms[p];
							if (!(n.id + "/" + q.id == id) || q.rects.Empty())
								continue;
							const NkPlanRect &r = q.rects[0];
							const nk_int64 expectedM = (n.h + 1799) / 1800 > 8 ? (n.h + 1799) / 1800 : 8;
							const nk_int64 la = sectionA ? 2 * r.y0 - e.y0 : 2 * r.x0 - e.x0,
										   lb = sectionA ? 2 * r.y1 - e.y0 : 2 * r.x1 - e.x0;
							const bool ascending = q.riseDirection == "+x" || q.riseDirection == "+y";
							const nk_int64 xd = ox + DivRoundBench((ascending ? la : lb) * 10, 2 * scaleC),
										   xf = ox + DivRoundBench((ascending ? lb : la) * 10, 2 * scaleC);
							const nk_size np = v.Size() / 2;
							good = steps == expectedM && np == static_cast<nk_size>(2 * expectedM + 1) &&
								   Gap(v[0], xd) <= 1 && Gap(v[1], oy - DivRoundBench(2 * n.z * 10, 2 * scaleC)) <= 1 &&
								   Gap(v[2 * np - 2], xf) <= 1 &&
								   Gap(v[2 * np - 1], oy - DivRoundBench(2 * (n.z + n.h) * 10, 2 * scaleC)) <= 1;
						}
					}
					if (!good) {
						ok = false;
						detail += NkString(" ") + view + " : l'escalier " + id + " (" + Integer(steps) + " marches, " +
								  Integer(static_cast<nk_int64>(v.Size() / 2)) +
								  " points) ne va pas de son sol au niveau suivant ;";
					}
					++stairs;
				}
			}
			if (sections != 2) {
				ok = false;
				detail += NkString(" ") + b.id + " : " + Integer(sections) + " coupes ;";
			}
		}
		survey = Integer(views) + " ouvertures vues et " + Integer(hiddenCount) + " cachées sur les façades (" +
				 Integer(outsideProto) + " jugées autrement par la règle du prototype), " + Integer(rooms) +
				 " pièces coupées, " + Integer(stairs) + " escaliers marche par marche";
		return ok;
	}

	/// Une cour et un escalier, INVENTÉS : deux fenêtres cachées par une aile posée devant, un escalier qui monte
	/// dans le plan de la coupe A.
	const char *kCourtyard = "nkplan 2\n"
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

	void BenchViews() {
		NkPlanError e;
		// 1. la maison inventée : ses quatre façades et ses deux coupes
		NkPlanDocument d;
		if (!ReadText(kHouse, d, e)) {
			Verdict(false, "vues_maison", e.message);
			return;
		}
		NkPlanModel m;
		NkPlanBuildModel(d, m);
		NkString detail, survey;
		const bool ok = CheckViews(d, m, NkPlanModelObj(d, m), detail, survey);
		Verdict(ok, "vues_maison",
				ok ? NkString("façades et coupes relues : hauteurs = plan et OBJ, ouvertures de chaque côté = plan, à "
							  "leur place ; ") +
						 survey
				   : NkString("écarts :") + detail);
		// 2. la cour : l'occultation et l'escalier
		NkPlanDocument c;
		if (!ReadText(kCourtyard, c, e)) {
			Verdict(false, "vues_cour_et_escalier", e.message);
			return;
		}
		NkPlanModel mc;
		NkPlanBuildModel(c, mc);
		const bool okC = CheckViews(c, mc, NkPlanModelObj(c, mc), detail, survey);
		const bool sees =
			Find(survey, " 3 cachées", 0) < survey.Length() && Find(survey, " 1 escaliers", 0) < survey.Length();
		Verdict(okC && sees, "vues_cour_et_escalier",
				okC ? survey + (sees ? NkString(" : les fenêtres derrière l'aile est et l'escalier sont vus")
									 : NkString(" : ATTENDU 3 cachées et 1 escalier"))
					: NkString("écarts :") + detail);
		const char *output = env::GetEnvVar("NK_PLAN_VUES_EXEMPLE"); // base : <base>_maison.html et <base>_cour.html
		if (output && output[0]) {
			const bool e1 = WriteText((NkString(output) + "_maison.html").CStr(), NkPlanHtmlDrawingSet(d));
			const bool e2 = WriteText((NkString(output) + "_cour.html").CStr(), NkPlanHtmlDrawingSet(c));
			// le plan lui-même, pour le harnais qui chiffre l'écart au prototype Python (et ses outils)
			const bool e3 = WriteText((NkString(output) + "_maison.nkplan").CStr(), NkPlanWrite(d));
			Verdict(e1 && e2 && e3, "vues_exemple_ecrit",
					NkString(output) + "_maison.html, _cour.html et _maison.nkplan");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// 8. (23/12, version 3) LES FORMES. Demande de Rodolf : « des formes pas seulement rectangulaires [...] on doit le
	// rendre complet ». Une maison INVENTÉE (rien d'un plan réel) : une tour ronde de trois niveaux, ses deux escaliers
	// tournants (l'un horaire, l'autre trigonométrique), sa porte et ses fenêtres dans le mur courbe, sa coupole ; la
	// maison, son toit à quatre pans et son escalier droit ; un kiosque octogonal, deux colonnes, un mur en arc percé,
	// un garage et son toit à deux pans. Chaque forme est MESURÉE sur l'OBJ relu et sur les feuilles relues, contre les
	// formules de la géométrie calculées ICI (π r², (2/3) π (R³ - r³), demi-portée × tangente de la pente, polygone
	// rentré : A - P d + d² Σ tan(φ/2)...), avec une racine et un sinus propres au banc : aucun code commun avec le
	// module. Les tolérances : 1 % pour ce que le module découpe en 48 segments par tour (il reste 0,3 % sous le
	// cercle), 3 % pour la coupole (48 x 12 cellules), 0,2 % pour ce qui est exact aux arrondis près (polygones,
	// toits).
	// ---------------------------------------------------------------------------------------------------------------
	const char *kShapes =
		"nkplan 3\n"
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
	double SqrtB(double x) {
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

	double Meter(nk_int64 units) {
		return static_cast<double>(units) / 10000.0;
	}

	double RadB(nk_int64 tenThousandthsOfDegree) {
		return static_cast<double>(tenThousandthsOfDegree) / 10000.0 * kPiB / 180.0;
	}

	/// (FORMES-4) L'aire couverte par l'UNION de polygones (x, y à la suite), par bandes verticales RÉGULIÈRES de
	/// largeur « pas » lues en leur milieu : aucun croisement calculé (le produit, lui, borne ses tranches aux sommets
	/// et aux croisements). Erreur : de l'ordre de pas² par sommet, sans commune mesure avec un demi-mur oublié.
	double BandsUnionArea(const NkVector<NkVector<double>> &polys, double step) {
		double xa = 1e30, xz = -1e30;
		for (nk_size i = 0; i < polys.Size(); ++i)
			for (nk_size k = 0; k + 1 < polys[i].Size(); k += 2) {
				xa = polys[i][k] < xa ? polys[i][k] : xa;
				xz = polys[i][k] > xz ? polys[i][k] : xz;
			}
		if (xz <= xa)
			return 0.0;
		auto insert = [](NkVector<double> &a, NkVector<double> &b) { // trie a, b suit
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
		const nk_int64 count = static_cast<nk_int64>((xz - xa) / step) + 1;
		const double h = (xz - xa) / static_cast<double>(count);
		double area = 0.0;
		NkVector<double> ys, nothing, start, end;
		for (nk_int64 s = 0; s < count; ++s) {
			const double xm = xa + (static_cast<double>(s) + 0.5) * h;
			start.Clear();
			end.Clear();
			for (nk_size i = 0; i < polys.Size(); ++i) {
				const NkVector<double> &p = polys[i];
				const nk_size np = p.Size() / 2;
				ys.Clear();
				nothing.Clear();
				for (nk_size k = 0; k < np; ++k) {
					const double ax = p[2 * k], ay = p[2 * k + 1], bx = p[2 * ((k + 1) % np)],
								 by = p[2 * ((k + 1) % np) + 1];
					if ((ax < xm) != (bx < xm)) {
						ys.PushBack(ay + (xm - ax) * (by - ay) / (bx - ax));
						nothing.PushBack(0.0);
					}
				}
				insert(ys, nothing);
				for (nk_size m = 0; m + 1 < ys.Size(); m += 2) {
					start.PushBack(ys[m]);
					end.PushBack(ys[m + 1]);
				}
			}
			insert(start, end);
			double top = -1e30, length = 0.0;
			for (nk_size i = 0; i < start.Size(); ++i) {
				const double a = start[i] > top ? start[i] : top; // la part de [deb, fin] pas encore couverte
				if (end[i] > a)
					length += end[i] - a;
				top = end[i] > top ? end[i] : top;
			}
			area += length * h;
		}
		return area;
	}

	bool Near(double measure, double expected, double tolRel) {
		const double gap = measure - expected, bound = tolRel * (expected < 0.0 ? -expected : expected);
		return gap <= bound && -gap <= bound;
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
		s += Integer(a / p);
		if (n > 0) {
			NkString fr = Integer(a % p);
			while (fr.Length() < static_cast<nk_size>(n))
				fr = NkString("0") + fr;
			s += NkString(",") + fr;
		}
		return s;
	}

	/// Les mesures d'un objet de l'OBJ relu (en mètres) : son volume (flux de la hauteur), l'aire vue de dessus des
	/// faces tournées vers le haut et leur aire vraie (les pentes), l'aire des faces verticales, ses hauteurs extrêmes
	/// (demi-unités) et le centre de ses sommets (plan, mètres).
	struct ObjMeasure {
			bool present = false;
			double volume = 0.0, topArea = 0.0, trueTopArea = 0.0, verticalArea = 0.0, cx = 0.0, cy = 0.0;
			nk_int64 zMin = 0, zMax = 0;
			/// (FORMES-2) le centre de gravité du VOLUME (plan, mètres) : les faces entre deux cellules s'y annulent,
			/// il ne dépend pas du découpage (la moyenne des sommets, si : un méridien de plus d'un côté la fait
			/// pencher)
			double gx = 0.0, gy = 0.0;
	};

	nk_int32 NamedObject(const ReadObj &o, const NkString &name) {
		for (nk_size i = 0; i < o.names.Size(); ++i)
			if (o.names[i] == name)
				return static_cast<nk_int32>(i);
		return -1;
	}

	ObjMeasure Measure(const ReadObj &o, const NkString &name) {
		ObjMeasure r;
		const nk_int32 ob = NamedObject(o, name);
		if (ob < 0)
			return r;
		const double d = 1.0 / 20000.0; // une demi-unité, en mètres
		double sx = 0.0, sy = 0.0;
		nk_int64 nv = 0;
		nk_int64 ref[3] = {0, 0, 0};
		double gv = 0.0, gxs = 0.0, gzs = 0.0; // (FORMES-2) 6 × le volume, et ses moments en x et en z de l'OBJ
		for (nk_size t = 0; t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] != ob)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3],
						   *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
						   *p2 = &o.v[static_cast<nk_size>(o.f[3 * t + 2]) * 3];
			const nk_int64 ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2], bx = p2[0] - p0[0],
						   by = p2[1] - p0[1], bz = p2[2] - p0[2];
			const nk_int64 nx = ay * bz - az * by, ny = az * bx - ax * bz,
						   nz = ax * by - ay * bx; // axes de l'OBJ : Y monte
			const double fx = static_cast<double>(nx), fy = static_cast<double>(ny), fz = static_cast<double>(nz);
			const double area = SqrtB(fx * fx + fy * fy + fz * fz) / 2.0 * d * d;
			r.volume += static_cast<double>(p0[1] + p1[1] + p2[1]) * fy / 6.0 * d * d * d;
			if (ny > 0) {
				r.topArea += fy / 2.0 * d * d;
				r.trueTopArea += area;
			} else if (ny == 0)
				r.verticalArea += area;
			const nk_int64 *p[3] = {p0, p1, p2};
			// (FORMES-2) le centre de gravité du volume : chaque triangle et un point de référence (le premier sommet
			// lu) forment un tétraèdre de volume signé, dont le centre pèse ce volume
			if (!r.present)
				ref[0] = p0[0], ref[1] = p0[1], ref[2] = p0[2];
			{
				double q[3][3];
				for (int k = 0; k < 3; ++k)
					for (int c = 0; c < 3; ++c)
						q[k][c] = static_cast<double>(p[k][c] - ref[c]);
				const double v6 = q[0][0] * (q[1][1] * q[2][2] - q[1][2] * q[2][1]) -
								  q[0][1] * (q[1][0] * q[2][2] - q[1][2] * q[2][0]) +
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
	bool TopCenter(const ReadObj &o, const NkString &name, nk_int64 z, double &x, double &y) {
		const nk_int32 ob = NamedObject(o, name);
		double s = 0.0, sx = 0.0, sy = 0.0;
		for (nk_size t = 0; ob >= 0 && t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] != ob)
				continue;
			const nk_int64 *p0 = &o.v[static_cast<nk_size>(o.f[3 * t]) * 3],
						   *p1 = &o.v[static_cast<nk_size>(o.f[3 * t + 1]) * 3],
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

	/// (FORMES-2) L'étendue en plan (mètres) des sommets d'un objet posés à la hauteur « z » (demi-unités) : le
	/// faîtage.
	bool ExtentA(const ReadObj &o, const NkString &name, nk_int64 z, double &x0, double &x1, double &y0, double &y1) {
		const nk_int32 ob = NamedObject(o, name);
		bool seen = false;
		x0 = x1 = y0 = y1 = 0.0;
		for (nk_size t = 0; ob >= 0 && t < o.objectFace.Size(); ++t) {
			if (o.objectFace[t] != ob)
				continue;
			for (nk_size k = 0; k < 3; ++k) {
				const nk_int64 *p = &o.v[static_cast<nk_size>(o.f[3 * t + k]) * 3];
				if (p[1] != z)
					continue;
				const double x = static_cast<double>(p[0]) / 20000.0, y = -static_cast<double>(p[2]) / 20000.0;
				if (!seen || x < x0)
					x0 = x;
				if (!seen || x > x1)
					x1 = x;
				if (!seen || y < y0)
					y0 = y;
				if (!seen || y > y1)
					y1 = y;
				seen = true;
			}
		}
		return seen;
	}

	/// Le nombre de hauteurs distinctes des sommets d'un objet (une marche : son dessous et son dessus).
	nk_size DistinctHeights(const ReadObj &o, const NkString &name) {
		const nk_int32 ob = NamedObject(o, name);
		NkVector<nk_uint64> z;
		for (nk_size t = 0; ob >= 0 && t < o.objectFace.Size(); ++t)
			if (o.objectFace[t] == ob)
				for (nk_size k = 0; k < 3; ++k)
					z.PushBack(static_cast<nk_uint64>(o.v[static_cast<nk_size>(o.f[3 * t + k]) * 3 + 1] +
													  (static_cast<nk_int64>(1) << 40)));
		SortU64(z);
		nk_size n = 0;
		for (nk_size i = 0; i < z.Size(); ++i)
			if (i == 0 || z[i] != z[i - 1])
				++n;
		return n;
	}

	/// La direction (x, y) est-elle celle de l'angle « a » (radians), à « tolDeg » degrés près ?
	bool InDirection(double x, double y, double a, double tolDeg) {
		double s, c, st, ct;
		SinCosB(a, s, c);
		SinCosB(tolDeg * kPiB / 180.0, st, ct);
		const double n = SqrtB(x * x + y * y);
		if (n <= 0.0)
			return false;
		const double cross = (x * s - y * c) / n, point = (x * c + y * s) / n;
		return point > 0.0 && cross <= st && -cross <= st;
	}

	/// Les points « x,y x,y ... » d'un polygone de feuille (mm) : les valeurs, dans l'ordre.
	bool PointsOf(const NkString &pts, NkVector<double> &xy) {
		const char *c = pts.CStr();
		while (*c) {
			while (*c == ' ' || *c == ',')
				++c;
			if (!*c)
				break;
			char buffer[40];
			nk_size n = 0;
			while (*c && *c != ' ' && *c != ',' && n + 1 < 40)
				buffer[n++] = *c++;
			buffer[n] = 0;
			nk_int64 v = 0;
			if (!NkPlanParseNumber(buffer, v))
				return false;
			xy.PushBack(static_cast<double>(v) / 10000.0);
		}
		return xy.Size() >= 6 && xy.Size() % 2 == 0;
	}

	/// L'aire (mm² de feuille) d'un polygone, par la formule du lacet ; -1 s'il est illisible.
	double AreaMm2(const NkString &pts) {
		NkVector<double> xy;
		if (!PointsOf(pts, xy))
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
	/// périmètre, par les formules A - P d + d² Σ tan(φ/2) et P - 2 d Σ tan(φ/2) (φ : l'angle extérieur à chaque
	/// sommet).
	void InsetPolygon(const NkVector<NkPlanPoint> &pts, double d, double &area, double &perimeter, double &areaAxis,
					  double &perimeterAxis) {
		const nk_size n = pts.Size();
		double A = 0.0, P = 0.0, T = 0.0;
		for (nk_size i = 0; i < n; ++i) {
			const NkPlanPoint &a = pts[(i + n - 1) % n], &b = pts[i], &c = pts[(i + 1) % n];
			A += Meter(b.x) * Meter(c.y) - Meter(c.x) * Meter(b.y);
			const double ux = Meter(b.x - a.x), uy = Meter(b.y - a.y), vx = Meter(c.x - b.x), vy = Meter(c.y - b.y);
			const double read = SqrtB(ux * ux + uy * uy), lv = SqrtB(vx * vx + vy * vy);
			P += lv;
			const double sinPhi = (ux * vy - uy * vx) / (read * lv), cosPhi = (ux * vx + uy * vy) / (read * lv);
			T += (sinPhi < 0.0 ? -sinPhi : sinPhi) / (1.0 + cosPhi);
		}
		areaAxis = A < 0.0 ? -A / 2.0 : A / 2.0;
		perimeterAxis = P;
		area = areaAxis - P * d + d * d * T;
		perimeter = P - 2.0 * d * T;
	}

	/// La demi-épaisseur (mètres) du mur d'une forme : la sienne, sinon celle des murs extérieurs.
	double HalfThickness(const NkPlanDocument &doc, const NkPlanShape &f) {
		return Meter(f.thickness > 0 ? f.thickness : doc.exteriorWall) / 2.0;
	}

	/// (FORMES-4) La surface nette d'une salle (m²), recalculée par le banc : un cercle, le 48-gone de rayon r - d
	/// (sommets sur le cercle) ; un polygone, ses côtés rentrés de d (sommet + d (n1 + n2) / (1 + n1.n2), n : les
	/// normales intérieures), puis le lacet. -1 pour une forme qui n'est pas une salle.
	double HallSurfaceBench(const NkPlanDocument &doc, const NkPlanShape &f) {
		const double dE = HalfThickness(doc, f);
		double s, c;
		SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN), s, c);
		if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) {
			const double rho = Meter(f.r) - dE;
			return static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN) / 2.0 * rho * rho * s;
		}
		if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall || f.points.Size() < 3)
			return -1.0;
		const nk_size np = f.points.Size();
		double A = 0.0;
		for (nk_size k = 0; k < np; ++k)
			A += Meter(f.points[k].x) * Meter(f.points[(k + 1) % np].y) -
				 Meter(f.points[(k + 1) % np].x) * Meter(f.points[k].y);
		const double sg = A > 0.0 ? 1.0 : -1.0; // sens trigonométrique : la normale intérieure est (-ey, ex)
		NkVector<double> x, y;
		for (nk_size k = 0; k < np; ++k) {
			const NkPlanPoint &pa = f.points[(k + np - 1) % np], &pb = f.points[k], &pc = f.points[(k + 1) % np];
			const double e1x = Meter(pb.x - pa.x), e1y = Meter(pb.y - pa.y), e2x = Meter(pc.x - pb.x),
						 e2y = Meter(pc.y - pb.y);
			const double l1 = SqrtB(e1x * e1x + e1y * e1y), l2 = SqrtB(e2x * e2x + e2y * e2y);
			const double n1x = -sg * e1y / l1, n1y = sg * e1x / l1, n2x = -sg * e2y / l2, n2y = sg * e2x / l2;
			const double kk = dE / (1.0 + n1x * n2x + n1y * n2y);
			x.PushBack(Meter(pb.x) + kk * (n1x + n2x));
			y.PushBack(Meter(pb.y) + kk * (n1y + n2y));
		}
		double a = 0.0;
		for (nk_size k = 0; k < np; ++k)
			a += x[k] * y[(k + 1) % np] - x[(k + 1) % np] * y[k];
		return a < 0.0 ? -a / 2.0 : a / 2.0;
	}

	/// Le début d'une page de la feuille (« data-niveau » d'un plan, « data-facades » ou « data-coupes ») et sa fin.
	bool Page(const NkString &h, const NkString &key, nk_size &start, nk_size &end, double &scale) {
		start = Find(h, key.CStr(), 0);
		end = start;
		scale = 0.0;
		if (start >= h.Length())
			return false;
		end = Find(h, "</svg>", start);
		scale = static_cast<double>(ReadInteger(AttributeOf(h, start, "data-echelle")));
		return scale > 0.0;
	}

	void BenchShapes() {
		NkPlanDocument d, d2;
		NkPlanError e;
		if (!ReadText(kShapes, d, e)) {
			Verdict(false, "formes_aller_retour", NkString("la maison des formes est refusée : ") + e.message);
			return;
		}
		// 1. le format : relu, réécrit À L'IDENTIQUE du texte d'origine (aller-retour exact), et la v2 refuse « forme »
		{
			const NkString t = NkPlanWrite(d);
			NkString ou;
			const bool reread =
				NkPlanRead(t.CStr(), t.Length(), d2, e) && NkPlanEqual(d, d2, ou) && NkPlanWrite(d2) == t;
			const bool identical = t == NkString(kShapes);
			nk_size i = 0;
			while (i < t.Length() && kShapes[i] && t.CStr()[i] == kShapes[i])
				++i;
			NkString t2 = NkString("nkplan 2") + NkString(kShapes + 8);
			NkPlanDocument x;
			NkPlanError e2;
			const bool rejectionV2 = !ReadText(t2.CStr(), x, e2) && Contains(e2.message, "demande la version 3");
			nk_size nf = 0, no = 0;
			for (nk_size b = 0; b < d.buildings.Size(); ++b)
				for (nk_size n = 0; n < d.buildings[b].levels.Size(); ++n)
					nf += d.buildings[b].levels[n].shapes.Size(), no += d.buildings[b].levels[n].curvedOpenings.Size();
			const bool ok = reread && identical && rejectionV2 && d.version == 3;
			Verdict(ok, "formes_aller_retour",
					ok ? NkString("« nkplan 3 », ") + Integer(static_cast<nk_int64>(nf)) + " formes et " +
							 Integer(static_cast<nk_int64>(no)) +
							 " ouvertures courbes : réécrit à l'identique, relu égal ; en version 2 : « " + e2.message +
							 " »"
					   : NkString("relu ") + (reread ? NkString("égal") : NkString("différent : ") + ou) +
							 " ; identique au texte : " +
							 (identical
								  ? NkString("oui")
								  : NkString("non, dès « ") +
										NkString(t.CStr() + i, t.Length() - i < 60 ? t.Length() - i : 60) + " »") +
							 " ; v2 : « " + e2.message + " »");
		}
		NkPlanModel m;
		NkPlanBuildModel(d, m);
		const NkString objText = NkPlanModelObj(d, m);
		ReadObj o;
		NkString err;
		if (!ReadObjText(objText, o, err)) {
			Verdict(false, "formes_maquette_fermee", NkString("OBJ illisible : ") + err);
			return;
		}
		// 2. la maquette : fermée, chaque triangle tourné vers le dehors
		{
			nk_size edges, doubles, degenerate;
			Closure(o, edges, doubles, degenerate);
			const nk_size badly = BadlyTurned(o);
			const bool ok = edges == 0 && doubles == 0 && degenerate == 0 && badly == 0 && m.solids.Size() > 0;
			Verdict(ok, "formes_maquette_fermee",
					NkString("") + Integer(static_cast<nk_int64>(m.solids.Size())) + " solides, " +
						Integer(static_cast<nk_int64>(o.f.Size() / 3)) + " triangles : " +
						Integer(static_cast<nk_int64>(edges)) + " bord(s), " + Integer(static_cast<nk_int64>(doubles)) +
						" arête(s) doublée(s), " + Integer(static_cast<nk_int64>(degenerate)) + " dégénéré(s), " +
						Integer(static_cast<nk_int64>(badly)) + " mal tourné(s)");
		}
		const NkString folder = NkPlanHtmlDrawingSet(d);
		// 3. chaque forme, mesurée sur l'OBJ ; les salles et leurs ouvertures, les escaliers, les toits...
		NkString bad[8];
		nk_int32 seen[8] = {0, 0, 0, 0, 0, 0, 0, 0};

		enum { HALL_ROUND, HALL_POLY, ARC_OPENINGS, COLUMN, DOME, ROOF, STAIR_STRAIGHT, STAIR_WINDING };

		auto gap = [&](int quoi, const NkString &who, const char *measure, double read, double expected, double tol) {
			++seen[quoi];
			if (!Near(read, expected, tol))
				bad[quoi] +=
					NkString(" ") + who + " " + measure + " " + Dec(read, 4) + " au lieu de " + Dec(expected, 4) + " ;";
		};
		auto required = [&](int quoi, bool ok, const NkString &sentence) {
			++seen[quoi];
			if (!ok)
				bad[quoi] += NkString(" ") + sentence + " ;";
		};
		// (FORMES-2) les côtés d'une salle polygonale, écrite dans un sens puis dans l'autre : un carré de 4 m, mur de
		// demi-épaisseur 0,05 m (1000 demi-unités) ; le côté 1 va du 1er sommet au 2e, quel que soit le sens
		// d'écriture. Coins attendus (demi-unités) : dehors en A, dehors en B, dedans en B, dedans en A ; zone sans
		// onglet [e, L - e].
		for (int direction = 0; direction < 2; ++direction) {
			NkPlanShape square;
			square.kind = NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall;
			const nk_int64 L = 40000; // 4 m
			if (direction ==
				0) { // trigonométrique : (0,0) (4,0) (4,4) (0,4) ; le côté 1 est au sud, son dehors vers -y
				square.points.PushBack(NkPlanPoint{0, 0});
				square.points.PushBack(NkPlanPoint{L, 0});
				square.points.PushBack(NkPlanPoint{L, L});
				square.points.PushBack(NkPlanPoint{0, L});
			} else { // horaire : (0,0) (0,4) (4,4) (4,0) ; le côté 1 est à l'ouest, son dehors vers -x
				square.points.PushBack(NkPlanPoint{0, 0});
				square.points.PushBack(NkPlanPoint{0, L});
				square.points.PushBack(NkPlanPoint{L, L});
				square.points.PushBack(NkPlanPoint{L, 0});
			}
			NkPlanPolySide c;
			const bool read = NkPlanPolySideAt(square, 1, 1000, c);
			const NkPlanPoint dehA{-1000, -1000}, dedA{1000, 1000};
			const NkPlanPoint dehB =
				direction == 0 ? NkPlanPoint{2 * L + 1000, -1000} : NkPlanPoint{-1000, 2 * L + 1000};
			const NkPlanPoint dedB = direction == 0 ? NkPlanPoint{2 * L - 1000, 1000} : NkPlanPoint{1000, 2 * L - 1000};
			auto isNear = [](const NkPlanPoint &p, const NkPlanPoint &q) {
				return p.x - q.x <= 1 && q.x - p.x <= 1 && p.y - q.y <= 1 && q.y - p.y <= 1;
			};
			const double enx = direction == 0 ? 0.0 : -1.0,
						 eny = direction == 0 ? -1.0 : 0.0; // la normale vers le dehors
			const bool exact = read && isNear(c.corners[0], dehA) && isNear(c.corners[1], dehB) &&
							   isNear(c.corners[2], dedB) && isNear(c.corners[3], dedA) &&
							   Near(c.sMin, 1000.0, 0.001) && Near(c.sMax, 2.0 * L - 1000.0, 0.001) &&
							   (c.nx - enx) * (c.nx - enx) + (c.ny - eny) * (c.ny - eny) < 1e-6;
			required(HALL_POLY, exact,
					 NkString("côté 1 d'un carré écrit ") +
						 (direction == 0 ? "dans le sens trigonométrique" : "dans le sens horaire") + " : coins (" +
						 Integer(c.corners[0].x) + "," + Integer(c.corners[0].y) + ") (" + Integer(c.corners[1].x) +
						 "," + Integer(c.corners[1].y) + ") (" + Integer(c.corners[2].x) + "," +
						 Integer(c.corners[2].y) + ") (" + Integer(c.corners[3].x) + "," + Integer(c.corners[3].y) +
						 "), zone " + Dec(c.sMin, 0) + " à " + Dec(c.sMax, 0));
		}
		for (nk_size ib = 0; ib < d.buildings.Size(); ++ib) {
			const NkPlanBuilding &b = d.buildings[ib];
			for (nk_size in = 0; in < b.levels.Size(); ++in) {
				const NkPlanLevel &n = b.levels[in];
				const NkString pre = b.id + "_" + n.id + "_";
				const nk_int64 zb = 2 * n.z, H = 2 * n.h; // demi-unités
				const double h = Meter(n.h);
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanShape &f = n.shapes[i];
					const NkString who = n.id + "/" + f.id;
					const ObjMeasure mf = Measure(o, pre + "forme_" + f.id);
					const double r = Meter(f.r), dE = HalfThickness(d, f);
					// les ouvertures de cette forme : leur trou (largeur x hauteur x épaisseur), leur menuiserie à sa
					// place
					double holes = 0.0, holesSphere = 0.0;
					nk_int32 rank = 0;
					for (nk_size k = 0; k < n.curvedOpenings.Size(); ++k) {
						const NkPlanCurvedOpening &q = n.curvedOpenings[k];
						if (!(q.shape == f.id))
							continue;
						++rank;
						const nk_int64 bottom = q.door ? 0 : 2 * q.sill,
									   top = q.door ? 2 * (q.height > 0 ? q.height : NK_PLAN_DOOR_HEIGHT)
													: 2 * (q.sill + q.height);
						holes += Meter(q.width) * static_cast<double>(top - bottom) / 20000.0;
						const bool leaf = q.door && !(q.type == "baie") && !(q.type == "coulissante");
						const NkString nameM = pre + (leaf ? "courbe_vantail_" : "courbe_vitrage_") + f.id +
											   (q.door ? "_porte_" : "_fenetre_") + Integer(rank);
						const ObjMeasure mm = Measure(o, nameM);
						const nk_int64 t = 2 * NK_PLAN_FRAME;
						// (FORMES-2) une salle sphérique : la tranche de coque de l'ouverture ; la menuiserie, sur la
						// sphère, monte à (haut - t) × (rayon + demi-épaisseur du verre ou du vantail) / rayon (le
						// parallèle passe à « haut - t » sur l'axe), à 0,1 mm près (avant : les hauteurs d'un mur
						// droit, seules) const bool exactZ = mm.present && mm.zMin == zb + bas + (q.porte ? 0 : t) &&
						// mm.zMax == zb + haut - t;
						bool exactZ =
							mm.present && mm.zMin == zb + bottom + (q.door ? 0 : t) && mm.zMax == zb + top - t;
						if (f.sphere) {
							const double ro = r + dE, rr = r - dE,
										 ra = 2.0 * static_cast<double>(f.r); // ra : le rayon d'axe, demi-unités
							holesSphere += (ro * ro * ro - rr * rr * rr) / 3.0 * (Meter(q.width) / r) *
										   (static_cast<double>(top - bottom) / ra);
							const double dm =
								static_cast<double>(leaf ? NK_PLAN_DOOR_LEAF : NK_PLAN_GLASS) < 2.0 * dE * 10000.0
									? static_cast<double>(leaf ? NK_PLAN_DOOR_LEAF : NK_PLAN_GLASS)
									: 2.0 * dE * 10000.0;
							const double topExpected =
								static_cast<double>(zb) + static_cast<double>(top - t) * (ra + dm) / ra;
							const double bottomExpected =
								q.door ? static_cast<double>(zb)
									   : static_cast<double>(zb) + static_cast<double>(bottom + t) * (ra - dm) / ra;
							exactZ = mm.present && static_cast<double>(mm.zMax) - topExpected < 2.0 &&
									 topExpected - static_cast<double>(mm.zMax) < 2.0 &&
									 static_cast<double>(mm.zMin) - bottomExpected < 2.0 &&
									 bottomExpected - static_cast<double>(mm.zMin) < 2.0;
						}
						// le centre de son dessus, pondéré par l'aire (la moyenne des sommets pencherait vers les
						// cellules coupées)
						double mx = 0.0, my = 0.0;
						// (FORMES-2) sur un côté de salle polygonale : le point du côté à « centre » de son premier
						// sommet, à 1 cm près (avant : la direction de son angle depuis le centre, seule) const bool
						// aSaPlace = mm.present && TopCenter(o, nomM, mm.zMax, mx, my) && InDirection(mx - Metre(f.cx),
						// my - Metre(f.cy), RadB(q.angle), 1.0); (FORMES-2) sur une sphère, la menuiserie n'a pas de
						// dessus horizontal : le centre de gravité de son volume, dont la direction depuis le centre
						// suffit (l'ouverture est symétrique autour de son angle)
						bool inPlace = mm.present && (f.sphere ? true : TopCenter(o, nameM, mm.zMax, mx, my));
						if (f.sphere) { // (le centre de gravité du volume : la moyenne des sommets penchait de plus
										// d'un degré)
							mx = mm.gx;
							my = mm.gy;
						}
						if (inPlace && q.side > 0) {
							const NkPlanPoint &A = f.points[static_cast<nk_size>(q.side - 1)],
											  &B = f.points[static_cast<nk_size>(q.side) % f.points.Size()];
							const double lx = Meter(B.x - A.x), ly = Meter(B.y - A.y), lc = SqrtB(lx * lx + ly * ly);
							const double ex = Meter(A.x) + lx / lc * Meter(q.center),
										 ey = Meter(A.y) + ly / lc * Meter(q.center);
							inPlace = (mx - ex) * (mx - ex) + (my - ey) * (my - ey) < 0.01 * 0.01;
						} else if (inPlace)
							inPlace = InDirection(mx - Meter(f.cx), my - Meter(f.cy), RadB(q.angle), 1.0);
						required(q.side > 0 ? HALL_POLY : ARC_OPENINGS, exactZ && inPlace,
								 who + " : « " + nameM + " » " +
									 (!mm.present ? NkString("absent")
												  : NkString("de ") + Dec(static_cast<double>(mm.zMin) / 20000.0, 3) +
														" à " + Dec(static_cast<double>(mm.zMax) / 20000.0, 3) +
														" m, " + (inPlace ? "à sa place" : "HORS de son angle")));
					}
					switch (f.kind) {
						case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall: {
							const double rs = r - dE;
							// le mur : l'anneau sur toute la hauteur, moins les trous
							// (FORMES-2) une salle sphérique : la demi-sphère creuse (2/3) pi (R³ - r³), R et r = rayon
							// d'axe ± demi-mur, moins ses trous (le volume de coque au-dessus de chaque ouverture :
							// (1/3)(R³ - r³) × sa largeur angulaire l / rayon × (haut - bas) / rayon, une tranche de
							// sphère entre deux parallèles) ; son sommet à R au-dessus du sol ; pas de dalle de toit :
							// la demi-sphère la couvre
							if (f.sphere) {
								const double R3 = (r + dE) * (r + dE) * (r + dE) - (r - dE) * (r - dE) * (r - dE);
								gap(HALL_ROUND, who, "volume de la demi-sphère", mf.volume,
									2.0 / 3.0 * kPiB * R3 - holesSphere, 0.01);
								gap(HALL_ROUND, who, "sommet de la demi-sphère",
									static_cast<double>(mf.zMax - zb) / 20000.0, r + dE, 0.001);
								required(HALL_ROUND, mf.zMin == zb && !Measure(o, pre + "toit_" + f.id).present,
										 who + " : posée au sol et sans dalle de toit (de " +
											 Dec(static_cast<double>(mf.zMin) / 20000.0, 3) + " m)");
							} else
								gap(HALL_ROUND, who, "volume du mur", mf.volume,
									2.0 * dE * (2.0 * kPiB * r * h - holes), 0.01);
							// le sol au nu intérieur, percé de la trémie d'un escalier tournant du niveau du dessous
							// (même centre)
							double stairwell = 0.0;
							for (nk_size j = 0; j < b.levels.Size(); ++j) {
								const NkPlanLevel &v = b.levels[j];
								if (j == in || v.z + v.h != n.z)
									continue;
								for (nk_size k = 0; k < v.shapes.Size(); ++k) {
									const NkPlanShape &s = v.shapes[k];
									if (s.kind != NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair || s.cx != f.cx ||
										s.cy != f.cy)
										continue;
									// dégagées : les marches dont le dessus monte à moins de 2,30 m sous ce sol
									nk_int32 k0 = s.steps;
									for (nk_int32 q = 0; q < s.steps && k0 == s.steps; ++q)
										if (static_cast<double>(v.h) * static_cast<double>(q + 1) /
												static_cast<double>(s.steps) >
											static_cast<double>(v.h - 23000))
											k0 = q;
									double sweeps = RadB(s.a1 < 0 ? -s.a1 : s.a1) * static_cast<double>(s.steps - k0) /
													static_cast<double>(s.steps);
									if (sweeps > 2.0 * kPiB)
										sweeps = 2.0 * kPiB;
									const double rt = Meter(s.r2);
									stairwell = sweeps / 2.0 * rt * rt;
								}
							}
							const ObjMeasure ms = Measure(o, pre + "sol_" + f.id);
							gap(HALL_ROUND, who, "aire du sol", ms.topArea, kPiB * rs * rs - stairwell, 0.01);
							if (stairwell == 0.0)
								gap(HALL_ROUND, who, "périmètre du sol", ms.verticalArea / Meter(NK_PLAN_SLAB),
									2.0 * kPiB * rs, 0.01);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall: {
							double area, perimeter, areaAxis, perimeterAxis;
							InsetPolygon(f.points, dE, area, perimeter, areaAxis, perimeterAxis);
							const ObjMeasure ms = Measure(o, pre + "sol_" + f.id);
							gap(HALL_POLY, who, "aire du sol", ms.topArea, area, 0.002);
							gap(HALL_POLY, who, "périmètre du sol", ms.verticalArea / Meter(NK_PLAN_SLAB), perimeter,
								0.002);
							// (FORMES-2) moins les trous de ses portes et fenêtres (avant : côtés pleins, ligne en
							// commentaire) ecart(HALL_POLY, qui, "volume du mur", mf.volume, 2.0 * dE * perimeterAxis *
							// h, 0.002);
							gap(HALL_POLY, who, "volume du mur", mf.volume, 2.0 * dE * (perimeterAxis * h - holes),
								0.002);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall:
							gap(ARC_OPENINGS, who, "volume du mur", mf.volume,
								2.0 * dE * (r * (RadB(f.a1) - RadB(f.a0)) * h - holes), 0.01);
							required(ARC_OPENINGS, rank > 0, who + " sans ouverture");
							break;
						case NkPlanShapeKind::NK_PlanShapeKind_Column: {
							const double top = static_cast<double>(mf.zMax - mf.zMin) / 20000.0;
							required(COLUMN, mf.present && mf.zMin == zb && mf.zMax == zb + H - 2 * NK_PLAN_SLAB,
									 who + " : pas du sol au-dessous de la dalle");
							gap(COLUMN, who, "volume", mf.volume, kPiB * r * r * top, 0.01);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Dome: {
							const double ri = r - 2.0 * dE;
							gap(DOME, who, "volume", mf.volume, 2.0 / 3.0 * kPiB * (r * r * r - ri * ri * ri), 0.03);
							required(DOME, mf.present && mf.zMin == zb + H && mf.zMax == zb + H + 2 * f.r,
									 who + " : du haut du niveau à " + Dec(static_cast<double>(mf.zMax) / 20000.0, 3) +
										 " m au lieu de " + Dec(static_cast<double>(zb + H + 2 * f.r) / 20000.0, 3));
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
						case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof: {
							const double L = Meter(f.rect.x1 - f.rect.x0 + 2 * f.overhang),
										 W = Meter(f.rect.y1 - f.rect.y0 + 2 * f.overhang);
							const bool four = f.kind == NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof;
							const bool alongX =
								four ? L >= W
									 : f.ridge ==
										   NkPlanOrientation::NK_PlanOrientation_H; // le faîtage : parallèle à x ?
							const double span = alongX ? W : L, length = alongX ? L : W;
							double s, c;
							SinCosB(RadB(f.pitch), s, c);
							const double tp = s / c;
							// (FORMES-2) LE TOIT EN COQUE. Le dessous des pans passe au haut du mur (z0) sur le nu
							// extérieur (le rectangle élargi de la demi-épaisseur des murs, « g » en deçà du bord du
							// débord) ; chaque pan est une dalle d'épaisseur ep (0,20 m par défaut), « dz = ep / cos »
							// à la verticale. Attendu : volume = emprise × dz (une dalle de faces verticales entre deux
							// plans parallèles) ; bas du débord = z0 - tan × g ; du bas du débord au faîtage : tan ×
							// portée / 2 + dz ; le faîtage long de « longueur - portée » (quatre pans) ou de toute la
							// longueur (deux pans) ; deux pignons de la matière des murs, triangles de base « portée -
							// 2 g » sur l'épaisseur du mur. Avant (le toit plein) : volume du prisme, faîtage =
							// demi-portée × tan au-dessus de z0, posé sur z0.
							const double eM = Meter(d.exteriorWall) / 2.0, g = Meter(f.overhang) - eM,
										 dz = Meter(f.thickness > 0 ? f.thickness : NK_PLAN_SLAB) / c;
							const double z0 = static_cast<double>(zb + H) / 20000.0;
							gap(ROOF, who, "volume de la coque", mf.volume, L * W * dz, 0.002);
							gap(ROOF, who, "bas du débord", static_cast<double>(mf.zMin) / 20000.0, z0 - tp * g,
								0.0002);
							gap(ROOF, who, "hauteur du faîtage", static_cast<double>(mf.zMax - mf.zMin) / 20000.0,
								tp * span / 2.0 + dz, 0.002);
							gap(ROOF, who, "emprise", mf.topArea, L * W, 0.002);
							gap(ROOF, who, "aire des pans", mf.trueTopArea, L * W / c, 0.002);
							double fx0, fx1, fy0, fy1;
							const bool ridge = ExtentA(o, pre + "forme_" + f.id, mf.zMax, fx0, fx1, fy0, fy1);
							gap(ROOF, who, "longueur du faîtage", ridge ? (alongX ? fx1 - fx0 : fy1 - fy0) : -1.0,
								four ? length - span : length, 0.002);
							const ObjMeasure pg = Measure(o, pre + "pignon_" + f.id);
							if (four)
								required(ROOF, !pg.present, who + " : un toit à quatre pans n'a pas de pignon");
							else {
								const double base = span - 2.0 * g;
								gap(ROOF, who, "volume des pignons", pg.volume,
									2.0 * (2.0 * eM) * (base * (tp * base / 2.0) / 2.0), 0.005);
								// leur matière : celle des murs du niveau
								NkString mp, mm;
								for (nk_size k = 0; k < m.objects.Size(); ++k) {
									if (m.objects[k] == pre + "pignon_" + f.id)
										mp = m.materials[k];
									if (m.objects[k] == pre + "murs")
										mm = m.materials[k];
								}
								required(ROOF, !mp.Empty() && mp == mm,
										 who + " : pignons en « " + mp + " », murs en « " + mm + " »");
							}
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: {
							// (FORMES-2) LA VOÛTE EN BERCEAU. Extrados de rayon la demi-portée hors tout (portée d'axe
							// + 2 demi-murs), intrados « ep » plus bas ; longueur : celle du rectangle + 2 ×
							// max(débord, demi-mur). Le demi-cercle est un demi-polygone de nh = 24 côtés : l'aire d'un
							// demi-anneau y vaut k (R² - r²) avec k = (nh / 2) sin(pi / nh) (nh triangles de sommet le
							// centre). Attendu : volume = k (R² - r²) × longueur ; clé à R au-dessus du haut des murs ;
							// deux tympans demi-disques de rayon r sur l'épaisseur des murs de bout : 2 × k r² × 2
							// demi-murs, de la matière des murs.
							const double eM = Meter(d.exteriorWall) / 2.0,
										 ep = Meter(f.thickness > 0 ? f.thickness : NK_PLAN_SLAB);
							const bool alongX = f.ridge == NkPlanOrientation::NK_PlanOrientation_H;
							const double span =
								Meter(alongX ? f.rect.y1 - f.rect.y0 : f.rect.x1 - f.rect.x0) + 2.0 * eM;
							const double extends = Meter(f.overhang) > eM ? Meter(f.overhang) : eM;
							const double length =
								Meter(alongX ? f.rect.x1 - f.rect.x0 : f.rect.y1 - f.rect.y0) + 2.0 * extends;
							const double R = span / 2.0, ri = R - ep;
							const double nh = static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN / 2);
							double s, c;
							SinCosB(kPiB / nh, s, c);
							const double k = nh / 2.0 * s;
							gap(ROOF, who, "volume de la voûte", mf.volume, k * (R * R - ri * ri) * length, 0.002);
							gap(ROOF, who, "hauteur de la clé", static_cast<double>(mf.zMax - (zb + H)) / 20000.0, R,
								0.0005);
							required(ROOF, mf.zMin == zb + H,
									 who + " : la voûte naît à " + Dec(static_cast<double>(mf.zMin) / 20000.0, 3) +
										 " m, pas au haut des murs");
							// l'emprise : l'étendue des sommets à la naissance (topArea compterait aussi les faces
							// entre deux cellules, tournées vers le haut d'un côté : 46,5 m² au lieu de 27,7 au premier
							// essai)
							double vx0, vx1, vy0, vy1;
							const bool springing = ExtentA(o, pre + "forme_" + f.id, mf.zMin, vx0, vx1, vy0, vy1);
							gap(ROOF, who, "emprise de la voûte", springing ? (vx1 - vx0) * (vy1 - vy0) : -1.0,
								span * length, 0.002);
							const ObjMeasure pg = Measure(o, pre + "pignon_" + f.id);
							gap(ROOF, who, "volume des tympans", pg.volume, 2.0 * k * ri * ri * (2.0 * eM), 0.002);
							NkString mp, mm;
							for (nk_size j = 0; j < m.objects.Size(); ++j) {
								if (m.objects[j] == pre + "pignon_" + f.id)
									mp = m.materials[j];
								if (m.objects[j] == pre + "murs")
									mm = m.materials[j];
							}
							required(ROOF, !mp.Empty() && mp == mm,
									 who + " : tympans en « " + mp + " », murs en « " + mm + " »");
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair: {
							required(STAIR_WINDING,
									 DistinctHeights(o, pre + "forme_" + f.id) == static_cast<nk_size>(f.steps) + 1 &&
										 mf.zMin == zb && mf.zMax == zb + H,
									 who + " : " +
										 Integer(static_cast<nk_int64>(DistinctHeights(o, pre + "forme_" + f.id))) +
										 " hauteurs au lieu de " + Integer(f.steps + 1));
							// le sens : la première marche, celle du milieu et la dernière, chacune sur sa fraction du
							// tour
							const nk_int32 ks[3] = {0, f.steps / 2, f.steps - 1};
							for (int j = 0; j < 3; ++j) {
								const nk_int32 k = ks[j];
								double x = 0.0, y = 0.0;
								const bool read = TopCenter(o, pre + "forme_" + f.id, zb + H * (k + 1) / f.steps, x, y);
								const double a = RadB(f.a0) + RadB(f.a1) * (static_cast<double>(k) + 0.5) /
																  static_cast<double>(f.steps);
								required(STAIR_WINDING, read && InDirection(x - Meter(f.cx), y - Meter(f.cy), a, 1.5),
										 who + " : la marche " + Integer(k + 1) + " n'est pas à " +
											 Dec(a * 180.0 / kPiB, 1) + " degrés");
							}
							const ObjMeasure newel = Measure(o, pre + "noyau_" + f.id);
							gap(STAIR_WINDING, who, "volume du noyau", newel.volume, kPiB * r * r * h, 0.01);
							break;
						}
					}
				}
				// les escaliers droits : une marche par hauteur de marche, du sol au niveau du dessus
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					const NkPlanRoom &q = n.rooms[i];
					if (!(q.type == "escalier"))
						continue;
					nk_int64 nm = (n.h + 1799) / 1800; // 18 cm au plus par marche
					if (nm < 8)
						nm = 8;
					const ObjMeasure ma = Measure(o, pre + "marches_" + q.id);
					required(
						STAIR_STRAIGHT,
						ma.present && DistinctHeights(o, pre + "marches_" + q.id) == static_cast<nk_size>(nm + 1) &&
							ma.zMin == zb && ma.zMax == zb + H,
						n.id + "/" + q.id + " : " +
							(ma.present ? Integer(static_cast<nk_int64>(DistinctHeights(o, pre + "marches_" + q.id))) +
											  " hauteurs au lieu de " + Integer(nm + 1)
										: NkString("aucune marche")));
					// la trémie, s'il y a un niveau au-dessus : au-dessus du milieu de chaque marche dont le dessus
					// monte à moins de 2,30 m sous le sol du dessus, ce sol est OUVERT ; au-dessus des autres, il est
					// plein
					bool above = false;
					for (nk_size j = 0; j < b.levels.Size(); ++j)
						above = above || b.levels[j].z == n.z + n.h;
					nk_int32 openCount = 0, solidCount = 0;
					for (nk_int64 k = 0; above && ma.present && k < nm; ++k) {
						double x = 0.0, y = 0.0;
						if (!TopCenter(o, pre + "marches_" + q.id, zb + H * (k + 1) / nm, x, y)) {
							required(STAIR_STRAIGHT, false,
									 n.id + "/" + q.id + " : le dessus de la marche " + Integer(k + 1) +
										 " est introuvable");
							continue;
						}
						const bool isHigh = n.h * (k + 1) > (n.h - 23000) * nm;
						const nk_int64 px = static_cast<nk_int64>(x * 20000.0 + 0.5) | 1,
									   py = static_cast<nk_int64>(y * 20000.0 + 0.5) | 1;
						// la dalle du dessus seule (une boîte « sol ») : la dernière marche monte jusqu'à elle et la «
						// couvrirait »
						bool covered = false;
						for (nk_size ib2 = 0; ib2 < m.boxes.Size(); ++ib2) {
							const NkPlanBox &x2 = m.boxes[ib2];
							if (x2.kind == NkPlanBoxKind::NK_PlanBoxKind_Floor && x2.x0 < px && px < x2.x1 &&
								x2.y0 < py && py < x2.y1 && x2.z0 <= zb + H - 2 * NK_PLAN_SLAB && x2.z1 >= zb + H)
								covered = true;
						}
						if (covered != isHigh)
							++(isHigh ? openCount : solidCount);
						required(STAIR_STRAIGHT, covered != isHigh,
								 n.id + "/" + q.id + " : au-dessus de la marche " + Integer(k + 1) +
									 ", le sol du dessus est " + (covered ? "plein" : "ouvert"));
					}
					// les deux côtés de la règle sont vus (une trémie partout ou nulle part ne passerait pas)
					required(STAIR_STRAIGHT, !above || (openCount > 0 && solidCount > 0),
							 n.id + "/" + q.id + " : " + Integer(openCount) + " marche(s) sous la trémie, " +
								 Integer(solidCount) + " sous le sol plein");
				}
			}
		}
		const char *namesV[8] = {"formes_salle_ronde",
								 "formes_salle_polygonale",
								 "formes_murs_courbes_et_ouvertures",
								 "formes_colonnes",
								 "formes_coupole",
								 "formes_toits",
								 "formes_escalier_droit",
								 "formes_escaliers_tournants"};
		const char *sentences[8] = {
			"murs (anneau moins les ouvertures), sols (π r², moins la trémie au-dessus d'un escalier tournant) et "
			"périmètre : = calcul",
			"sol rentré (A - P d + d² Σ tan φ/2), son périmètre et le mur : = calcul",
			"mur en arc moins ses trous ; chaque menuiserie courbe à son angle et à sa hauteur",
			"π r² × hauteur, du sol au-dessous de la dalle",
			"(2/3) π (R³ - r³), posée sur le haut du niveau, sommet à R",
			"en coque : volume (emprise × ep / cos), bas du débord, faîtage (tan × demi-portée + dz) et sa longueur, "
			"emprise, aire des pans (emprise / cos), pignons maçonnés (volume, matière des murs) : = calcul",
			"une marche par hauteur (18 cm au plus), du sol à l'étage ; trémie au-dessus des marches à moins de 2,30 m "
			"du sol du dessus, plein ailleurs",
			"une hauteur par marche, chaque marche à sa fraction du tour (sens compris), noyau π r² h"};
		for (int k = 0; k < 8; ++k)
			Verdict(bad[k].Empty() && seen[k] > 0, namesV[k],
					bad[k].Empty() ? NkString(sentences[k]) + " (" + Integer(seen[k]) + " mesures)"
								   : NkString("écarts :") + bad[k]);

		// 4. le plan relu : l'aire de chaque polygone mesuré (« data-mesure ») = le calcul
		{
			NkString falseP;
			nk_int32 readValues = 0;
			for (nk_size ib = 0; ib < d.buildings.Size(); ++ib)
				for (nk_size in = 0; in < d.buildings[ib].levels.Size(); ++in) {
					const NkPlanLevel &n = d.buildings[ib].levels[in];
					if (n.shapes.Size() == 0)
						continue;
					nk_size p0, p1;
					double scale;
					if (!Page(folder, NkString("data-niveau=\"") + n.id + "\" data-echelle=", p0, p1, scale)) {
						falseP += NkString(" pas de page pour ") + n.id + " ;";
						continue;
					}
					const double k2 = (scale / 1000.0) * (scale / 1000.0); // mm² de feuille -> m²
					for (nk_size i = 0; i < n.shapes.Size(); ++i) {
						const NkPlanShape &f = n.shapes[i];
						const nk_size g = Find(folder, (NkString("<g data-forme=\"") + f.id + "\"").CStr(), p0);
						nk_size gf = g < p1 ? Find(folder, "<g data-forme=\"", g + 1) : p1;
						gf = gf < p1 ? gf : p1;
						auto area = [&](const char *measure) {
							const nk_size j = Find(folder, (NkString("data-mesure=\"") + measure + "\"").CStr(), g);
							return g < p1 && j < gf ? AreaMm2(AttributeOf(folder, j, "points")) * k2 : -1.0;
						};
						auto compare = [&](const char *measure, double expected, double tol) {
							const double a = area(measure);
							++readValues;
							if (!Near(a, expected, tol))
								falseP += NkString(" ") + n.id + "/" + f.id + " " + measure + " " + Dec(a, 3) +
										  " au lieu de " + Dec(expected, 3) + " ;";
						};
						const double r = Meter(f.r), dE = HalfThickness(d, f);
						switch (f.kind) {
							case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall:
								compare("sol", kPiB * (r - dE) * (r - dE), 0.01);
								compare("nu-exterieur", kPiB * (r + dE) * (r + dE), 0.01);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall: {
								double a, p, aA, pA;
								InsetPolygon(f.points, dE, a, p, aA, pA);
								compare("sol", a, 0.005);
								compare("nu-exterieur", aA + pA * dE + (a - aA + pA * dE),
										0.005); // A + P d + d² Σ tan(φ/2)
								// (FORMES-2) chaque ouverture d'un côté : son segment d'axe a la largeur écrite et suit
								// son côté
								nk_int32 rankO = 0;
								for (nk_size k = 0; k < n.curvedOpenings.Size(); ++k) {
									const NkPlanCurvedOpening &q = n.curvedOpenings[k];
									if (!(q.shape == f.id))
										continue;
									++rankO;
									++readValues;
									const nk_size j =
										Find(folder,
											 (NkString("data-ouverture-courbe=\"") + f.id + "/" + Integer(rankO) + "\"")
												 .CStr(),
											 g);
									NkVector<double> xy;
									// PointsOf veut un polygone (trois points au moins) : un segment se lit, son refus
									// est ignoré
									if (g < p1 && j < gf)
										(void)PointsOf(AttributeOf(folder, j, "points"), xy);
									if (!(g < p1 && j < gf) || xy.Size() != 4) {
										falseP += NkString(" ") + n.id + "/" + f.id + " ouverture " + Integer(rankO) +
												  " absente du plan ;";
										continue;
									}
									const double vx = (xy[2] - xy[0]) * scale / 1000.0,
												 vy = -(xy[3] - xy[1]) * scale / 1000.0; // m, y vers le haut
									const double read = SqrtB(vx * vx + vy * vy);
									const NkPlanPoint &A = f.points[static_cast<nk_size>(q.side - 1)],
													  &B = f.points[static_cast<nk_size>(q.side) % f.points.Size()];
									const double sx = Meter(B.x - A.x), sy = Meter(B.y - A.y),
												 sl = SqrtB(sx * sx + sy * sy);
									const double across = read > 0.0 ? (vx * sy - vy * sx) / (read * sl)
																	 : 1.0; // le sinus de l'écart au côté
									if (!Near(read, Meter(q.width), 0.01) || across > 0.01 || across < -0.01 ||
										vx * sx + vy * sy <= 0.0)
										falseP += NkString(" ") + n.id + "/" + f.id + " ouverture " + Integer(rankO) +
												  " longue de " + Dec(read, 3) + " m au lieu de " +
												  Dec(Meter(q.width), 3) + ", écart au côté " + Dec(across, 3) + " ;";
								}
								break;
							}
							case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall:
								compare("mur", 2.0 * dE * r * (RadB(f.a1) - RadB(f.a0)), 0.01);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Column:
								compare("colonne", kPiB * r * r, 0.01);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Dome:
								compare("coupole", kPiB * r * r, 0.01);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
							case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof:
								compare("toit",
										Meter(f.rect.x1 - f.rect.x0 + 2 * f.overhang) *
											Meter(f.rect.y1 - f.rect.y0 + 2 * f.overhang),
										0.002);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: {
								// (FORMES-2) l'emprise de la voûte : portée hors tout × (longueur + 2 max(débord,
								// demi-mur))
								const double eM = Meter(d.exteriorWall) / 2.0,
											 pro = Meter(f.overhang) > eM ? Meter(f.overhang) : eM;
								const bool alongX = f.ridge == NkPlanOrientation::NK_PlanOrientation_H;
								compare("toit",
										(Meter(alongX ? f.rect.y1 - f.rect.y0 : f.rect.x1 - f.rect.x0) + 2.0 * eM) *
											(Meter(alongX ? f.rect.x1 - f.rect.x0 : f.rect.y1 - f.rect.y0) + 2.0 * pro),
										0.002);
								break;
							}
							case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair: {
								nk_int32 steps = 0;
								for (nk_size j = Find(folder, "data-marche=\"", g); g < p1 && j < gf;
									 j = Find(folder, "data-marche=\"", j + 1))
									++steps;
								++readValues;
								if (steps != f.steps)
									falseP += NkString(" ") + n.id + "/" + f.id + " " + Integer(steps) +
											  " marches dessinées au lieu de " + Integer(f.steps) + " ;";
								break;
							}
						}
					}
				}
			Verdict(falseP.Empty() && readValues > 0, "formes_plan_relu",
					falseP.Empty() ? NkString("") + Integer(readValues) +
										 " polygones relus sur les feuilles des niveaux : sols, nus extérieurs, mur en "
										 "arc, colonnes, coupole, toits, marches = calcul"
								   : NkString("écarts :") + falseP);
		}
		// 5. la coupe relue : la section de la coupole (somme des polygones « data-objet ») = ½ π ((R² - δ²) - (r² -
		// δ²)), δ : la distance du plan au centre ; les salles rondes traversées : leur corde (nu intérieur) et leurs
		// hauteurs
		{
			NkString falseC;
			nk_int32 sectionsDome = 0, chords = 0;
			const NkPlanBuilding &b = d.buildings[0];
			const NkPlanShape *dome = nullptr;
			NkString nameDome;
			for (nk_size in = 0; in < b.levels.Size(); ++in)
				for (nk_size i = 0; i < b.levels[in].shapes.Size(); ++i)
					if (b.levels[in].shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Dome)
						dome = &b.levels[in].shapes[i],
						nameDome = b.id + "_" + b.levels[in].id + "_forme_" + b.levels[in].shapes[i].id;
			nk_size p0, p1;
			double scale;
			if (!dome || !Page(folder, NkString("data-coupes=\"") + b.id + "\"", p0, p1, scale))
				falseC = " pas de coupole ou pas de feuille de coupes ;";
			else {
				const double k2 = (scale / 1000.0) * (scale / 1000.0);
				for (nk_size g = Find(folder, "<g data-coupe=\"", p0); g < p1;
					 g = Find(folder, "<g data-coupe=\"", g + 1)) {
					nk_size gf = Find(folder, "<g data-coupe=\"", g + 1);
					gf = gf < p1 ? gf : p1;
					const bool A = AttributeOf(folder, g, "data-coupe") == "A";
					const nk_int64 plan = Read4(AttributeOf(folder, g, "data-plan"));
					double sec = 0.0;
					const NkString key = NkString("data-objet=\"") + nameDome + "\"";
					for (nk_size j = Find(folder, key.CStr(), g); j < gf; j = Find(folder, key.CStr(), j + 1))
						sec += AreaMm2(AttributeOf(folder, j, "points")) * k2;
					const double dl = Meter(plan - (A ? dome->cx : dome->cy)), R = Meter(dome->r),
								 ri = R - 2.0 * HalfThickness(d, *dome);
					const double ext = R * R - dl * dl, inte = ri * ri - dl * dl;
					const double expected = 0.5 * kPiB * ((ext > 0.0 ? ext : 0.0) - (inte > 0.0 ? inte : 0.0));
					if (expected > 0.0)
						++sectionsDome;
					if (expected > 0.0 ? !Near(sec, expected, 0.03) : sec != 0.0)
						falseC += NkString(" coupe ") + (A ? "A" : "B") + " : section de la coupole " + Dec(sec, 3) +
								  " m² au lieu de " + Dec(expected, 3) + " ;";
					// les salles rondes coupées
					for (nk_size j = Find(folder, "data-salle=\"", g); j < gf;
						 j = Find(folder, "data-salle=\"", j + 1)) {
						const NkString s = AttributeOf(folder, j, "data-salle");
						for (nk_size in = 0; in < b.levels.Size(); ++in)
							for (nk_size i = 0; i < b.levels[in].shapes.Size(); ++i) {
								const NkPlanLevel &n = b.levels[in];
								const NkPlanShape &f = n.shapes[i];
								if (!(s == n.id + "/" + f.id) || f.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall)
									continue;
								++chords;
								const double rs = Meter(f.r) - HalfThickness(d, f),
											 dc = Meter(plan - (A ? f.cx : f.cy));
								// data-u0, data-u1 : des demi-unités entières (Lu4 les rend en dix-millièmes)
								const double chord = static_cast<double>(Read4(AttributeOf(folder, j, "data-u1")) -
																		 Read4(AttributeOf(folder, j, "data-u0"))) /
													 10000.0 / 20000.0;
								const bool heights =
									Read4(AttributeOf(folder, j, "data-z0")) / 10000 == 2 * n.z &&
									Read4(AttributeOf(folder, j, "data-z1")) / 10000 == 2 * (n.z + n.h - NK_PLAN_SLAB);
								if (!heights || !Near(chord, 2.0 * SqrtB(rs * rs - dc * dc), 0.01))
									falseC += NkString(" ") + s + " : corde " + Dec(chord, 3) + " m au lieu de " +
											  Dec(2.0 * SqrtB(rs * rs - dc * dc), 3) +
											  (heights ? "" : ", hauteurs fausses") + " ;";
							}
					}
				}
			}
			const bool ok = falseC.Empty() && sectionsDome > 0 && chords > 0;
			Verdict(ok, "formes_coupe_relue",
					ok ? NkString("la section de la coupole, relue dans ") + Integer(sectionsDome) +
							 " coupe(s) = ½ π (R² - r²) ; " + Integer(chords) +
							 " salle(s) ronde(s) coupée(s) : corde 2 √(r² - δ²) et hauteurs = calcul"
					   : NkString("écarts :") + falseC + " (" + Integer(sectionsDome) + " coupe(s) de la coupole, " +
							 Integer(chords) + " corde(s))");
		}
		// 6. les façades relues : le haut de la silhouette dessinée = la cote du sommet = le haut de la coupole
		{
			NkString falseF;
			nk_int32 faces = 0;
			const NkPlanBuilding &b = d.buildings[0];
			nk_int64 vertex = 0; // unités : le haut de la coupole, depuis le plan
			for (nk_size in = 0; in < b.levels.Size(); ++in)
				for (nk_size i = 0; i < b.levels[in].shapes.Size(); ++i)
					if (b.levels[in].shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Dome)
						vertex = b.levels[in].z + b.levels[in].h + b.levels[in].shapes[i].r;
			nk_size p0, p1;
			double scale;
			if (!Page(folder, NkString("data-facades=\"") + b.id + "\"", p0, p1, scale))
				falseF = " pas de feuille de façades ;";
			for (nk_size g = p0 < folder.Length() ? Find(folder, "<g data-face=\"", p0) : p1; g < p1;
				 g = Find(folder, "<g data-face=\"", g + 1)) {
				nk_size gf = Find(folder, "<g data-face=\"", g + 1);
				gf = gf < p1 ? gf : p1;
				++faces;
				const nk_size sil = Find(folder, "data-silhouette=\"1\"", g), silF = Find(folder, "</g>", sil);
				nk_int64 top = 999999999;
				for (nk_size j = Find(folder, "<rect ", sil); j < silF; j = Find(folder, "<rect ", j + 1)) {
					const nk_int64 y = ReadHundredths(AttributeOf(folder, j + 1, "y"));
					top = y < top ? y : top;
				}
				for (nk_size j = Find(folder, "<polygon ", sil); j < silF; j = Find(folder, "<polygon ", j + 1)) {
					NkVector<double> xy;
					if (PointsOf(AttributeOf(folder, j + 1, "points"), xy))
						for (nk_size k = 1; k < xy.Size(); k += 2) {
							const nk_int64 y = static_cast<nk_int64>(xy[k] * 100.0 + (xy[k] >= 0.0 ? 0.5 : -0.5));
							top = y < top ? y : top;
						}
				}
				const nk_size js = Find(folder, "data-sommet=\"", g);
				const nk_int64 yVertex = js < gf ? ReadHundredths(AttributeOf(folder, js, "y1")) : -1;
				const nk_int64 read = js < gf ? Read4(AttributeOf(folder, js, "data-sommet")) : -1;
				if (sil >= gf || Gap(top, yVertex) > 1 || read != vertex)
					falseF += NkString(" façade ") + AttributeOf(folder, g, "data-face") + " : silhouette en haut à " +
							  Dec(static_cast<double>(top) / 100.0, 2) + " mm, sommet coté " + Dec(Meter(read), 2) +
							  " m à " + Dec(static_cast<double>(yVertex) / 100.0, 2) + " mm (attendu " +
							  Dec(Meter(vertex), 2) + " m) ;";
			}
			const bool ok = falseF.Empty() && faces == 4;
			Verdict(ok, "formes_facades_relues",
					ok ? NkString("4 façades : le haut de la silhouette = la cote du sommet = ") +
							 Dec(Meter(vertex), 2) + " m, le haut de la coupole"
					   : NkString("écarts :") + falseF);
		}
		// 7. (FORMES-2) LES GARDE-CORPS ET LES ACROTÈRES, mesurés sur l'OBJ. Le banc retrouve lui-même les bords libres
		// de chaque pièce en ÉCHANTILLONNANT son contour (pas de 5 cm, au milieu de chaque pas) : un pas est libre si
		// le point pris 0,1 mm dehors n'est dans aucune pièce du niveau et, pour un acrotère, si le point pris une
		// épaisseur de mur en dedans n'est sous aucune pièce du niveau posé dessus. Attendu : longueur libre ×
		// épaisseur × hauteur. Garde-corps (0,05 × 1,00 m, du sol) : pièce ouverte dont le sol est à 1 m au moins, sans
		// muret vers dehors. Acrotère (épaisseur des murs extérieurs × 0,50 m, sur le haut des murs, en matière des
		// murs) : pièce fermée hors de tout toit en pente ou voûte du niveau. Sinon, l'objet est ABSENT ; les deux
		// côtés de chaque règle sont vus.
		{
			NkString falseB;
			nk_int32 guards = 0, parapets = 0, without = 0;
			double lG = 0.0, lA = 0.0;
			for (nk_size ib = 0; ib < d.buildings.Size(); ++ib) {
				const NkPlanBuilding &b = d.buildings[ib];
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					const NkString pre = b.id + "_" + n.id + "_";
					const nk_int64 zb = 2 * n.z, H = 2 * n.h;
					auto isInside = [](const NkPlanLevel &v, double x, double y) { // unités
						for (nk_size i = 0; i < v.rooms.Size(); ++i)
							for (nk_size k = 0; k < v.rooms[i].rects.Size(); ++k) {
								const NkPlanRect &r = v.rooms[i].rects[k];
								if (static_cast<double>(r.x0) < x && x < static_cast<double>(r.x1) &&
									static_cast<double>(r.y0) < y && y < static_cast<double>(r.y1))
									return true;
							}
						return false;
					};
					auto below = [&](double x, double y) {
						for (nk_size j = 0; j < b.levels.Size(); ++j)
							if (j != in && b.levels[j].z == n.z + n.h && isInside(b.levels[j], x, y))
								return true;
						return false;
					};
					NkString matWalls;
					for (nk_size j = 0; j < m.objects.Size(); ++j)
						if (m.objects[j] == pre + "murs")
							matWalls = m.materials[j];
					for (nk_size k = 0; k < n.rooms.Size(); ++k) {
						const NkPlanRoom &q = n.rooms[k];
						if (q.type == "vide")
							continue;
						const bool isOpen = NkPlanIsOpenType(d, q.type);
						bool lowWall = false, underRoof = false;
						for (nk_size i = 0; i < n.lowWalls.Size(); ++i)
							lowWall = lowWall || (n.lowWalls[i].a == q.id && n.lowWalls[i].b == "dehors") ||
									  (n.lowWalls[i].b == q.id && n.lowWalls[i].a == "dehors");
						for (nk_size i = 0; i < n.shapes.Size(); ++i) {
							const NkPlanShape &t = n.shapes[i];
							if (t.kind != NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof &&
								t.kind != NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof &&
								t.kind != NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof)
								continue;
							for (nk_size r = 0; r < q.rects.Size(); ++r) {
								const double x = static_cast<double>(q.rects[r].x0 + q.rects[r].x1) / 2.0,
											 y = static_cast<double>(q.rects[r].y0 + q.rects[r].y1) / 2.0;
								underRoof = underRoof ||
											(static_cast<double>(t.rect.x0) < x && x < static_cast<double>(t.rect.x1) &&
											 static_cast<double>(t.rect.y0) < y && y < static_cast<double>(t.rect.y1));
							}
						}
						const bool guard = isOpen && n.z >= NK_PLAN_RAILING_DROP && !lowWall,
								   parapet = !isOpen && !underRoof;
						double free = 0.0; // mètres
						const double step = 500.0, ep = static_cast<double>(d.exteriorWall);
						for (nk_size r = 0; r < q.rects.Size(); ++r)
							for (int side = 0; side < 4; ++side) { // sud, nord, ouest, est
								const NkPlanRect &R = q.rects[r];
								const bool alongX = side < 2;
								const double line = static_cast<double>(
									side == 0 ? R.y0 : (side == 1 ? R.y1 : (side == 2 ? R.x0 : R.x1)));
								const double dir = side == 0 || side == 2 ? -1.0 : 1.0;
								const double a0 = static_cast<double>(alongX ? R.x0 : R.y0),
											 a1 = static_cast<double>(alongX ? R.x1 : R.y1);
								for (double t = a0; t < a1; t += step) {
									const double u = t + step < a1 ? step : a1 - t, mi = t + u / 2.0;
									const double xo = alongX ? mi : line + dir, yo = alongX ? line + dir : mi;
									const double xi = alongX ? mi : line - dir * ep, yi = alongX ? line - dir * ep : mi;
									if (!isInside(n, xo, yo) && !(parapet && below(xi, yi)))
										free += u / 10000.0;
								}
							}
						const ObjMeasure g = Measure(o, pre + "garde_corps_" + q.id),
										 a = Measure(o, pre + "acrotere_" + q.id);
						const NkString who = b.id + "/" + n.id + "/" + q.id;
						if (guard && free > 0.0) {
							++guards;
							lG += free;
							// le garde-corps est EN DEDANS du bord (sa face extérieure sur le bord) : chaque angle
							// saillant où deux bords libres se rejoignent compte une fois l'épaisseur de moins (les
							// angles rentrants, d'une pièce en plusieurs rectangles, ne sont pas dans la maison du
							// banc)
							nk_int32 protruding = 0;
							for (nk_size r = 0; r < q.rects.Size(); ++r)
								for (int c = 0; c < 4; ++c) {
									const double sx = c % 2 == 0 ? -1.0 : 1.0, sy = c < 2 ? -1.0 : 1.0;
									const double x = static_cast<double>(sx < 0.0 ? q.rects[r].x0 : q.rects[r].x1),
												 y = static_cast<double>(sy < 0.0 ? q.rects[r].y0 : q.rects[r].y1);
									if (!isInside(n, x - sx * 100.0, y + sy) && !isInside(n, x + sx, y - sy * 100.0))
										++protruding;
								}
							const double t = Meter(NK_PLAN_RAILING_THICKNESS);
							const double expected =
								(free - t * static_cast<double>(protruding)) * t * Meter(NK_PLAN_RAILING_HEIGHT);
							// (premier essai, sur l'axe du bord : libre × t × hauteur)
							if (!g.present || !Near(g.volume, expected, 0.002) || g.zMin != zb ||
								g.zMax != zb + 2 * NK_PLAN_RAILING_HEIGHT)
								falseB += NkString(" ") + who + " : garde-corps " +
										  (g.present ? Dec(g.volume, 4) + " m³ de " +
														   Dec(static_cast<double>(g.zMin) / 20000.0, 3) + " à " +
														   Dec(static_cast<double>(g.zMax) / 20000.0, 3) + " m"
													 : NkString("absent")) +
										  " au lieu de " + Dec(expected, 4) + " m³ (" + Dec(free, 2) + " m libres) ;";
							// rien ne dépasse le bord de la pièce (une pièce d'un seul rectangle)
							double vx0 = 0.0, vx1 = 0.0, vy0 = 0.0, vy1 = 0.0;
							if (g.present && q.rects.Size() == 1 &&
								ExtentA(o, pre + "garde_corps_" + q.id, g.zMin, vx0, vx1, vy0, vy1) &&
								(vx0 < Meter(q.rects[0].x0) - 1e-6 || vx1 > Meter(q.rects[0].x1) + 1e-6 ||
								 vy0 < Meter(q.rects[0].y0) - 1e-6 || vy1 > Meter(q.rects[0].y1) + 1e-6))
								falseB += NkString(" ") + who + " : le garde-corps dépasse le bord de sa pièce ;";
						} else if (g.present)
							falseB += NkString(" ") + who + " : un garde-corps inattendu ;";
						if (parapet && free > 0.0) {
							++parapets;
							lA += free;
							const double expected = free * Meter(d.exteriorWall) * Meter(NK_PLAN_PARAPET_HEIGHT);
							NkString mat;
							for (nk_size j = 0; j < m.objects.Size(); ++j)
								if (m.objects[j] == pre + "acrotere_" + q.id)
									mat = m.materials[j];
							if (!a.present || !Near(a.volume, expected, 0.002) || a.zMin != zb + H ||
								a.zMax != zb + H + 2 * NK_PLAN_PARAPET_HEIGHT || mat.Empty() || !(mat == matWalls))
								falseB += NkString(" ") + who + " : acrotère " +
										  (a.present ? Dec(a.volume, 4) + " m³ de " +
														   Dec(static_cast<double>(a.zMin) / 20000.0, 3) + " à " +
														   Dec(static_cast<double>(a.zMax) / 20000.0, 3) + " m, en « " +
														   mat + " »"
													 : NkString("absent")) +
										  " au lieu de " + Dec(expected, 4) + " m³ (" + Dec(free, 2) +
										  " m libres), en « " + matWalls + " » ;";
						} else if (a.present)
							falseB += NkString(" ") + who + " : un acrotère inattendu ;";
						if (!(guard && free > 0.0) && !(parapet && free > 0.0) && !g.present && !a.present)
							++without;
					}
				}
			}
			const bool ok = falseB.Empty() && guards > 0 && parapets > 0 && without > 0;
			Verdict(ok, "formes_garde_corps_acroteres",
					ok ? NkString("") + Integer(guards) + " garde-corps (" + Dec(lG, 2) + " m libres) et " +
							 Integer(parapets) + " acrotère(s) (" + Dec(lA, 2) +
							 " m) : volume = (longueur libre - épaisseur × angles saillants, pour le garde-corps posé "
							 "en dedans) × épaisseur × hauteur, au bon niveau, matière des murs pour l'acrotère ; " +
							 Integer(without) + " pièces couvertes ou sous un toit : sans"
					   : NkString("écarts :") + falseB + " (" + Integer(guards) + " garde-corps, " + Integer(parapets) +
							 " acrotère(s), " + Integer(without) + " sans)");
		}
		// 8. (FORMES-2) LES TRAITS DE COUPE relus sur chaque plan de niveau de la maison : les deux traits (A vertical,
		// B horizontal) portent le plan de la feuille des coupes, et passent, sur la feuille, à la place que ce plan
		// donne par rapport au centre dessiné de la salle ronde du niveau : x = xc + (plan - cx) × 1000 / échelle
		{
			NkString falseT;
			nk_int32 strokes = 0;
			const NkPlanBuilding &b = d.buildings[0];
			nk_int64 planC[2] = {-1, -1};
			nk_size c0, c1;
			double scaleC;
			if (Page(folder, NkString("data-coupes=\"") + b.id + "\"", c0, c1, scaleC))
				for (nk_size g = Find(folder, "<g data-coupe=\"", c0); g < c1;
					 g = Find(folder, "<g data-coupe=\"", g + 1))
					planC[AttributeOf(folder, g, "data-coupe") == "A" ? 0 : 1] =
						Read4(AttributeOf(folder, g, "data-plan"));
			for (nk_size in = 0; in < b.levels.Size(); ++in) {
				const NkPlanLevel &n = b.levels[in];
				nk_size p0, p1;
				double scale;
				if (!Page(folder, NkString("data-niveau=\"") + n.id + "\" data-echelle=", p0, p1, scale)) {
					falseT += NkString(" pas de page pour ") + n.id + " ;";
					continue;
				}
				const NkPlanShape *ref = nullptr;
				for (nk_size i = 0; i < n.shapes.Size() && !ref; ++i)
					if (n.shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall)
						ref = &n.shapes[i];
				double rx = 0.0, ry = 0.0;
				bool refRead = false;
				if (ref) {
					const nk_size gF = Find(folder, (NkString("<g data-forme=\"") + ref->id + "\"").CStr(), p0);
					const nk_size j = Find(folder, "data-mesure=\"nu-exterieur\"", gF);
					NkVector<double> xy;
					if (gF < p1 && j < p1 && PointsOf(AttributeOf(folder, j, "points"), xy)) {
						for (nk_size k = 0; k < xy.Size(); k += 2)
							rx += xy[k], ry += xy[k + 1];
						rx /= static_cast<double>(xy.Size() / 2);
						ry /= static_cast<double>(xy.Size() / 2);
						refRead = true;
					}
				}
				for (int k = 0; k < 2; ++k) {
					const char *name = k == 0 ? "A" : "B";
					const nk_size g = Find(folder, (NkString("<g data-trait-coupe=\"") + name + "\"").CStr(), p0);
					if (g >= p1) {
						falseT += NkString(" ") + n.id + " : pas de trait " + name + " ;";
						continue;
					}
					++strokes;
					const nk_int64 plan = Read4(AttributeOf(folder, g, "data-plan"));
					const nk_size l = Find(folder, "<line ", g);
					const double x1 = static_cast<double>(Read4(AttributeOf(folder, l + 1, "x1"))) / 10000.0,
								 y1 = static_cast<double>(Read4(AttributeOf(folder, l + 1, "y1"))) / 10000.0;
					const double x2 = static_cast<double>(Read4(AttributeOf(folder, l + 1, "x2"))) / 10000.0,
								 y2 = static_cast<double>(Read4(AttributeOf(folder, l + 1, "y2"))) / 10000.0;
					// data-plan : des UNITÉS, comme sur la feuille des coupes (premier essai : / 20000, l'erreur du
					// dessin partagée : le trait à la moitié de sa coordonnée passait ; vu sur la feuille)
					const double pm = Meter(plan);
					const double expected = !ref ? -1.0
												 : (k == 0 ? rx + (pm - Meter(ref->cx)) * 1000.0 / scale
														   : ry - (pm - Meter(ref->cy)) * 1000.0 / scale);
					const double read = k == 0 ? x1 : y1, gapMm = read > expected ? read - expected : expected - read;
					const bool straight = k == 0 ? x1 == x2 : y1 == y2;
					if (plan != planC[k] || !straight || !refRead || gapMm > 0.03)
						falseT += NkString(" ") + n.id + " trait " + name + " : plan " + Dec(pm, 3) +
								  " m (feuille des coupes : " + Dec(Meter(planC[k]), 3) + "), à " + Dec(read, 2) +
								  " mm au lieu de " + Dec(expected, 2) + (straight ? "" : ", pas droit") + " ;";
				}
			}
			const bool ok = falseT.Empty() && strokes == 2 * static_cast<nk_int32>(b.levels.Size());
			Verdict(ok, "formes_traits_de_coupe",
					ok ? NkString("") + Integer(strokes) + " traits sur les " +
							 Integer(static_cast<nk_int64>(b.levels.Size())) +
							 " plans de niveau : le plan de la feuille des coupes, à sa place (xc + (plan - cx) × 1000 "
							 "/ échelle)"
					   : NkString("écarts :") + falseT);
		}
		// 9. (FORMES-2) LE PLAN DE MASSE relu : l'aire du terrain ; l'emprise de chaque bâtiment (pièces fermées et
		// salles de son niveau le plus bas, à l'axe : rectangles, polygones à 48 côtés (N/2) r² sin(2π/N), lacet des
		// salles polygonales), écrite ET dessinée ; ses quatre reculs aux limites ; le CES = Σ emprises / aire du
		// terrain. (FORMES-4, arbitrage du coordinateur : la pratique des règlements) l'emprise écrite et le CES se
		// prennent AU NU EXTÉRIEUR (l'union des contours élargis) ; l'aire à l'axe reste vérifiée sur les pièces
		// dessinées.
		{
			NkString falseM;
			nk_int32 bldgs = 0;
			double sum = 0.0, ces = -1.0;
			nk_size p0, p1;
			double scale;
			if (!d.hasTerrain || !Page(folder, "data-masse=\"1\"", p0, p1, scale))
				falseM = " pas de plan de masse ;";
			else {
				const double k2 = (scale / 1000.0) * (scale / 1000.0);
				const double L = Meter(d.terrain.width), P = Meter(d.terrain.depth);
				const nk_size jt = Find(folder, "data-mesure=\"terrain\"", p0);
				const double at = jt < p1 ? AreaMm2(AttributeOf(folder, jt, "points")) * k2 : -1.0;
				if (!Near(at, L * P, 0.001))
					falseM += NkString(" terrain ") + Dec(at, 2) + " m² au lieu de " + Dec(L * P, 2) + " ;";
				double s, c;
				SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN), s, c);
				for (nk_size ib = 0; ib < d.buildings.Size(); ++ib) {
					const NkPlanBuilding &b = d.buildings[ib];
					if (b.levels.Size() == 0)
						continue;
					nk_size bottom = 0;
					for (nk_size in = 1; in < b.levels.Size(); ++in)
						if (b.levels[in].z < b.levels[bottom].z)
							bottom = in;
					const NkPlanLevel &n = b.levels[bottom];
					double E = 0.0, x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
					auto extend = [&](double x, double y) {
						x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
					};
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						if (q.type == "vide" || NkPlanIsOpenType(d, q.type))
							continue;
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &r = q.rects[k];
							E += Meter(r.x1 - r.x0) * Meter(r.y1 - r.y0);
							extend(Meter(r.x0), Meter(r.y0));
							extend(Meter(r.x1), Meter(r.y1));
						}
					}
					for (nk_size i = 0; i < n.shapes.Size(); ++i) {
						const NkPlanShape &f = n.shapes[i];
						if (NkPlanIsOpenType(d, f.type))
							continue;
						if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) {
							const double r = Meter(f.r);
							E += static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN) / 2.0 * r * r * s;
							extend(Meter(f.cx) - r, Meter(f.cy) - r);
							extend(Meter(f.cx) + r, Meter(f.cy) + r);
						} else if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) {
							double a = 0.0;
							for (nk_size k = 0; k < f.points.Size(); ++k) {
								const NkPlanPoint &u = f.points[k], &v = f.points[(k + 1) % f.points.Size()];
								a += Meter(u.x) * Meter(v.y) - Meter(v.x) * Meter(u.y);
								extend(Meter(u.x), Meter(u.y));
							}
							E += a < 0.0 ? -a / 2.0 : a / 2.0;
						}
					}
					if (E <= 0.0)
						continue;
					++bldgs;
					const nk_size g =
						Find(folder, (NkString("<g data-batiment=\"") + b.id + "\" data-emprise=").CStr(), p0);
					if (g >= p1) {
						falseM += NkString(" ") + b.id + " : pas d'emprise ;";
						continue;
					}
					const double written = static_cast<double>(Read4(AttributeOf(folder, g, "data-emprise"))) / 10000.0;
					// (FORMES-2 : écrite et dessinée = E, l'aire à l'axe, toutes les pièces du groupe sommées)
					// (FORMES-4) les pièces et salles dessinées à l'axe (sans `data-nu`) font toujours E ; l'union des
					// contours `data-nu` fait l'emprise au nu extérieur, comparée plus bas à celle du banc
					double drawn = 0.0;
					NkVector<NkVector<double>> drawingBare; // mm de feuille
					const nk_size gf = Find(folder, "</g>", g);
					for (nk_size j = Find(folder, "<polygon ", g); j < gf; j = Find(folder, "<polygon ", j + 1)) {
						if (AttributeOf(folder, j + 1, "data-nu").Empty()) {
							drawn += AreaMm2(AttributeOf(folder, j + 1, "points")) * k2;
							continue;
						}
						NkVector<double> pts;
						(void)PointsOf(AttributeOf(folder, j + 1, "points"), pts);
						drawingBare.PushBack(pts);
					}
					if (!Near(drawn, E, 0.01))
						falseM += NkString(" ") + b.id + " : pièces dessinées à l'axe " + Dec(drawn, 3) +
								  " m² au lieu de " + Dec(E, 3) + " ;";
					const char *names[4] = {"ouest", "est", "sud", "nord"};

					// (FORMES-2 : les reculs depuis l'englobant à l'axe des murs, att = {x0, L - x1, y0, P - y1})
					// (FORMES-3) LE VRAI CONTOUR, au nu extérieur : pièces élargies du demi-mur extérieur, cercles de
					// rayon r + d, polygones décalés de d vers le dehors (sommet + d (n1 + n2) / (1 + n1.n2), n : les
					// normales sortantes des deux côtés) ; recul = l'écart de la limite au contour ; la cote PART DU
					// CONTOUR
					struct Seg {
							double ax, ay, bx, by;
					};

					NkVector<Seg> segs;
					NkVector<NkVector<double>> nu; // (FORMES-4) les mêmes contours en polygones (m), pour l'emprise
					NkVector<double> circles;	   // cx, cy, R
					double ox0 = 1e30, ox1 = -1e30, oy0 = 1e30, oy1 = -1e30;
					auto extendO = [&](double x, double y) {
						ox0 = x < ox0 ? x : ox0;
						ox1 = x > ox1 ? x : ox1;
						oy0 = y < oy0 ? y : oy0;
						oy1 = y > oy1 ? y : oy1;
					};
					const double eM = Meter(d.exteriorWall) / 2.0;
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						if (q.type == "vide" || NkPlanIsOpenType(d, q.type))
							continue;
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const double ax = Meter(q.rects[k].x0) - eM, ay = Meter(q.rects[k].y0) - eM,
										 bx = Meter(q.rects[k].x1) + eM, by = Meter(q.rects[k].y1) + eM;
							segs.PushBack(Seg{ax, ay, bx, ay});
							segs.PushBack(Seg{bx, ay, bx, by});
							segs.PushBack(Seg{bx, by, ax, by});
							segs.PushBack(Seg{ax, by, ax, ay});
							extendO(ax, ay);
							extendO(bx, by);
							const double r4[8] = {ax, ay, bx, ay, bx, by, ax, by};
							NkVector<double> v4;
							for (int im = 0; im < 8; ++im)
								v4.PushBack(r4[im]);
							nu.PushBack(v4);
						}
					}
					for (nk_size i = 0; i < n.shapes.Size(); ++i) {
						const NkPlanShape &f = n.shapes[i];
						if (NkPlanIsOpenType(d, f.type))
							continue;
						const double dE = HalfThickness(d, f);
						if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) {
							const double R = Meter(f.r) + dE;
							circles.PushBack(Meter(f.cx));
							circles.PushBack(Meter(f.cy));
							circles.PushBack(R);
							extendO(Meter(f.cx) - R, Meter(f.cy) - R);
							extendO(Meter(f.cx) + R, Meter(f.cy) + R);
							// l'emprise : le 48-gone de la salle au nu extérieur, sommets sur le cercle de rayon r + d
							NkVector<double> c48;
							for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k) {
								double sk, ck;
								SinCosB(2.0 * kPiB * static_cast<double>(k) /
											static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN),
										sk, ck);
								c48.PushBack(Meter(f.cx) + R * ck);
								c48.PushBack(Meter(f.cy) + R * sk);
							}
							nu.PushBack(c48);
						} else if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) {
							const nk_size np = f.points.Size();
							double A = 0.0;
							for (nk_size k = 0; k < np; ++k)
								A += Meter(f.points[k].x) * Meter(f.points[(k + 1) % np].y) -
									 Meter(f.points[(k + 1) % np].x) * Meter(f.points[k].y);
							NkVector<double> ox, oy;
							for (nk_size k = 0; k < np; ++k) {
								const NkPlanPoint &pa = f.points[(k + np - 1) % np], &pb = f.points[k],
												  &pc = f.points[(k + 1) % np];
								const double e1x = Meter(pb.x - pa.x), e1y = Meter(pb.y - pa.y),
											 e2x = Meter(pc.x - pb.x), e2y = Meter(pc.y - pb.y);
								const double l1 = SqrtB(e1x * e1x + e1y * e1y), l2 = SqrtB(e2x * e2x + e2y * e2y);
								const double sg =
									A > 0.0 ? 1.0 : -1.0; // sens trigonométrique : la normale sortante est (ey, -ex)
								const double n1x = sg * e1y / l1, n1y = -sg * e1x / l1, n2x = sg * e2y / l2,
											 n2y = -sg * e2x / l2;
								const double kk = dE / (1.0 + n1x * n2x + n1y * n2y);
								ox.PushBack(Meter(pb.x) + kk * (n1x + n2x));
								oy.PushBack(Meter(pb.y) + kk * (n1y + n2y));
								extendO(ox[k], oy[k]);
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
					// (FORMES-4) L'EMPRISE AU NU EXTÉRIEUR : l'union de ces contours, par bandes régulières de 0,5 mm
					// (le produit : tranches exactes) ; écrite à 0,002 m² près (les sommets du 48-gone arrondis à la
					// demi-unité), dessinée (union des polygones `data-nu`, ramenée en m²) à 1 % ; le CES la suit
					const double Enu = BandsUnionArea(nu, 0.0005);
					const double drawnBare = BandsUnionArea(drawingBare, 0.005) * k2;
					sum += Enu;
					if ((written > Enu ? written - Enu : Enu - written) > 0.002 || !Near(drawnBare, Enu, 0.01))
						falseM += NkString(" ") + b.id + " : emprise écrite " + Dec(written, 3) + " m², dessinée " +
								  Dec(drawnBare, 3) + " au lieu de " + Dec(Enu, 3) +
								  " (au nu extérieur ; à l'axe : " + Dec(E, 3) + ") ;";
					auto onOutline = [&](double px, double py) { // l'écart (m) du point au contour le plus proche
						double best = 1e30;
						for (nk_size i = 0; i < segs.Size(); ++i) {
							const Seg &sg = segs[i];
							const double vx = sg.bx - sg.ax, vy = sg.by - sg.ay, l2 = vx * vx + vy * vy;
							double u = l2 > 0.0 ? ((px - sg.ax) * vx + (py - sg.ay) * vy) / l2 : 0.0;
							u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
							const double dx = px - (sg.ax + u * vx), dy = py - (sg.ay + u * vy),
										 dd = SqrtB(dx * dx + dy * dy);
							best = dd < best ? dd : best;
						}
						for (nk_size i = 0; i + 2 < circles.Size(); i += 3) {
							const double dx = px - circles[i], dy = py - circles[i + 1],
										 r = SqrtB(dx * dx + dy * dy) - circles[i + 2];
							best = (r < 0.0 ? -r : r) < best ? (r < 0.0 ? -r : r) : best;
						}
						return best;
					};
					// l'origine de la feuille : le premier sommet du polygone du terrain est son coin (0, 0)
					NkVector<double> txy;
					(void)PointsOf(AttributeOf(folder, jt, "points"), txy);
					const double att[4] = {ox0, L - ox1, oy0, P - oy1};
					for (int k = 0; k < 4; ++k) {
						const nk_size j = Find(
							folder,
							(NkString("<g data-recul=\"") + names[k] + "\" data-batiment=\"" + b.id + "\"").CStr(), p0);
						const double read =
							j < p1 ? static_cast<double>(Read4(AttributeOf(folder, j, "data-valeur"))) / 10000.0 : -1.0;
						if ((read > att[k] ? read - att[k] : att[k] - read) > 0.0002)
							falseM += NkString(" ") + b.id + " : recul " + names[k] + " " + Dec(read, 3) +
									  " m au lieu de " + Dec(att[k], 3) + " ;";
						// le bout de la cote côté bâtiment (ouest, sud : le second ; est, nord : le premier), ramené au
						// plan
						const nk_size l = j < p1 ? Find(folder, "<line ", j) : p1;
						if (l >= p1 || txy.Size() < 2) {
							falseM += NkString(" ") + b.id + " : cote du recul " + names[k] + " absente ;";
							continue;
						}
						const bool second = k == 0 || k == 2;
						const double mx =
							static_cast<double>(Read4(AttributeOf(folder, l + 1, second ? "x2" : "x1"))) / 10000.0;
						const double my =
							static_cast<double>(Read4(AttributeOf(folder, l + 1, second ? "y2" : "y1"))) / 10000.0;
						const double px = (mx - txy[0]) * scale / 1000.0, py = (txy[1] - my) * scale / 1000.0;
						const double gapC = onOutline(px, py);
						if (gapC > 0.01)
							falseM += NkString(" ") + b.id + " : la cote du recul " + names[k] + " part de (" +
									  Dec(px, 2) + ", " + Dec(py, 2) + "), à " + Dec(gapC, 3) + " m du contour ;";
					}
				}
				const nk_size jc = Find(folder, "data-ces=\"", p0);
				ces = jc < p1 ? static_cast<double>(Read4(AttributeOf(folder, jc, "data-ces"))) / 10000.0 : -1.0;
				const double theseA = sum / (L * P);
				if ((ces > theseA ? ces - theseA : theseA - ces) > 0.0001)
					falseM += NkString(" CES ") + Dec(ces, 4) + " au lieu de " + Dec(theseA, 4) + " ;";
			}
			const bool ok = falseM.Empty() && bldgs > 0;
			Verdict(ok, "formes_plan_de_masse",
					ok ? NkString("terrain = largeur × profondeur ; ") + Integer(bldgs) + " emprises (" + Dec(sum, 2) +
							 " m² au nu extérieur, écrites et dessinées = union des contours élargis par bandes "
							 "régulières ; à l'axe : rectangles + (N/2) r² sin(2π/N) + lacet) ; reculs aux quatre "
							 "limites depuis le contour au nu extérieur (cercles r + d, polygones décalés), chaque "
							 "cote partant du contour ; CES " +
							 Dec(ces, 4) + " = Σ emprises / terrain"
					   : NkString("écarts :") + falseM);
		}
		// 10. (FORMES-3) LE CÔTÉ DE LA RUE : le polygone `data-rue` du plan de masse, ramené au plan par le coin (0, 0)
		// du terrain, couvre exactement la bande attendue (côté, largeur « rue », segment « de a a b » ou toute la
		// limite). Sur la maison des formes (sud par défaut, rien d'écrit) puis sur la même avec « cote_rue est de 4 a
		// 20 » : relue, réécrite à l'identique, la rue à l'est sur 16 m.
		{
			NkString falseR;
			nk_int32 streets = 0;
			auto checkStreet = [&](const NkPlanDocument &doc, const NkString &back, const char *quoi) {
				nk_size q0, q1;
				double eh;
				if (!Page(back, "data-masse=\"1\"", q0, q1, eh)) {
					falseR += NkString(" ") + quoi + " : pas de plan de masse ;";
					return;
				}
				const NkPlanTerrain &t = doc.terrain;
				const NkString side = t.streetSide.Empty() ? NkString("sud") : t.streetSide;
				const bool alongX = side == "sud" || side == "nord";
				const double a = t.hasStreetSegment ? Meter(t.streetFrom) : 0.0,
							 z = t.hasStreetSegment ? Meter(t.streetTo) : Meter(alongX ? t.width : t.depth);
				const double w = Meter(t.street), L = Meter(t.width), P = Meter(t.depth);
				const double ax = side == "sud" || side == "nord" ? a : (side == "ouest" ? -w : L),
							 bx = side == "sud" || side == "nord" ? z : (side == "ouest" ? 0.0 : L + w);
				const double ay = alongX ? (side == "sud" ? -w : P) : a,
							 by = alongX ? (side == "sud" ? 0.0 : P + w) : z;
				NkVector<double> txy, rxy;
				const nk_size jt = Find(back, "data-mesure=\"terrain\"", q0),
							  jr = Find(back, (NkString("data-rue=\"") + side + "\"").CStr(), q0);
				if (jt >= q1 || jr >= q1 || !PointsOf(AttributeOf(back, jt, "points"), txy) ||
					!PointsOf(AttributeOf(back, jr, "points"), rxy)) {
					falseR += NkString(" ") + quoi + " : pas de rue « " + side + " » sur le plan de masse ;";
					return;
				}
				++streets;
				double x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
				for (nk_size k = 0; k + 1 < rxy.Size(); k += 2) {
					const double px = (rxy[k] - txy[0]) * eh / 1000.0, py = (txy[1] - rxy[k + 1]) * eh / 1000.0;
					x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
				}
				const double tol = 0.02;
				auto isFar = [tol](double u, double v) {
					// Deux valeurs sont loin si leur écart dépasse la tolérance.
					return (u > v ? u - v : v - u) > tol;
				};
				if (isFar(x0, ax) || isFar(x1, bx) || isFar(y0, ay) || isFar(y1, by))
					falseR += NkString(" ") + quoi + " : rue de (" + Dec(x0, 2) + ", " + Dec(y0, 2) + ") à (" +
							  Dec(x1, 2) + ", " + Dec(y1, 2) + ") au lieu de (" + Dec(ax, 2) + ", " + Dec(ay, 2) +
							  ") à (" + Dec(bx, 2) + ", " + Dec(by, 2) + ") ;";
			};
			checkStreet(d, folder, "la maison des formes");
			// la même, la rue à l'est sur un segment
			const NkString base(kShapes);
			const nk_size j = Find(base, "rue 6 nord 0\n", 0);
			NkString variant =
				NkString(base.CStr(), j) + "rue 6 nord 0 cote_rue est de 4 a 20\n" + NkString(base.CStr() + j + 13);
			NkPlanDocument dv, dv2;
			NkPlanError ev;
			if (j >= base.Length() || !ReadText(variant.CStr(), dv, ev))
				falseR += NkString(" la variante est refusée : ") + ev.message + " ;";
			else {
				NkString ou;
				const NkString tv = NkPlanWrite(dv);
				if (!(tv == variant) || !NkPlanRead(tv.CStr(), tv.Length(), dv2, ev) || !NkPlanEqual(dv, dv2, ou))
					falseR += NkString(" la variante n'est pas réécrite à l'identique ") + ou + " ;";
				checkStreet(dv, NkPlanHtmlDrawingSet(dv), "la variante à l'est");
			}
			const bool ok = falseR.Empty() && streets == 2;
			Verdict(ok, "formes_cote_de_la_rue",
					ok ? NkString("la rue au sud par défaut (rien d'écrit), puis « cote_rue est de 4 a 20 » : relue, "
								  "réécrite à l'identique, la bande dessinée = côté, largeur et segment")
					   : NkString("écarts :") + falseR);
		}
		// 11. (FORMES-3) LA HAUTEUR DES ACROTÈRES réglée par le plan : une pièce seule de 4 × 5 m (murs de 0,20 m) avec
		// « acrotere 1.2 » : acrotère = 2 (4 + 5) × 0,20 × 1,20 = 4,32 m³, du haut des murs à 1,20 m au-dessus ; avec
		// « acrotere 0 » : aucun ; sans la ligne : le défaut, 2 (4 + 5) × 0,20 × 0,50 = 1,80 m³. Chacun réécrit à
		// l'identique.
		{
			NkString falseA;
			const char *kHead = "nkplan 3\nmurs ext 0.2 int 0.12\n";
			const char *kBody = "batiment b \"Le cube\"\n  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n    piece p sejour "
								"\"Pièce\" rect 0 0 4 5\n";
			const char *lines[3] = {"acrotere 1.2\n", "acrotere 0\n", ""};
			const char *namesL[3] = {"acrotere 1.2", "acrotere 0", "sans la ligne"};
			const double expectedValues[3] = {2.0 * (4.0 + 5.0) * 0.2 * 1.2, 0.0, 2.0 * (4.0 + 5.0) * 0.2 * 0.5};
			const nk_int64 topHeights[3] = {12000, 0, NK_PLAN_PARAPET_HEIGHT};
			double readValues[3] = {-1.0, -1.0, -1.0};
			for (int k = 0; k < 3; ++k) {
				const NkString text = NkString(kHead) + lines[k] + kBody;
				NkPlanDocument da;
				NkPlanError ea;
				if (!ReadText(text.CStr(), da, ea)) {
					falseA += NkString(" « ") + namesL[k] + " » refusé : " + ea.message + " ;";
					continue;
				}
				if (!(NkPlanWrite(da) == text))
					falseA += NkString(" « ") + namesL[k] + " » n'est pas réécrit à l'identique ;";
				NkPlanModel ma;
				NkPlanBuildModel(da, ma);
				ReadObj oa;
				NkString erra;
				if (!ReadObjText(NkPlanModelObj(da, ma), oa, erra)) {
					falseA += NkString(" OBJ illisible ;");
					continue;
				}
				const ObjMeasure ac = Measure(oa, "b_n0_acrotere_p");
				readValues[k] = ac.present ? ac.volume : 0.0;
				const bool good = expectedValues[k] == 0.0
									  ? !ac.present
									  : ac.present && Near(ac.volume, expectedValues[k], 0.001) &&
											ac.zMin == 2 * 30000 && ac.zMax == 2 * 30000 + 2 * topHeights[k];
				if (!good)
					falseA += NkString(" « ") + namesL[k] + " » : acrotère " +
							  (ac.present ? Dec(ac.volume, 4) + " m³" : NkString("absent")) + " au lieu de " +
							  Dec(expectedValues[k], 4) + " m³ ;";
			}
			const bool ok = falseA.Empty();
			Verdict(ok, "formes_hauteur_acrotere",
					ok ? NkString("« acrotere 1.2 » : ") + Dec(readValues[0], 2) +
							 " m³ ; « acrotere 0 » : aucun ; sans la ligne : " + Dec(readValues[2], 2) +
							 " m³ (le défaut) = 2 (a + b) × épaisseur × hauteur ; réécrits à l'identique"
					   : NkString("écarts :") + falseA);
		}
		// 12. (FORMES-4) L'EMPRISE AU NU EXTÉRIEUR, À LA MAIN (sans le calcul par bandes de la section 9) : un terrain
		// de 30 × 20 m ; deux pièces voisines 2..6 et 6..10 × 2..6, une salle carrée 2..8 × 6..10 collée au nord, une
		// salle ronde de rayon 3 à l'écart ; murs extérieurs de 0,20 m (demi-mur d = 0,10). Au nu extérieur : la bande
		// des pièces 8,2 × 4,2 = 34,44, la salle 6,2 × 4,2 = 26,04 moins leur recouvrement sur le mur commun 6,2 × 0,2
		// = 1,24, la ronde (48/2) 3,1² sin(2π/48) ; le CES = emprise / 600. À l'axe on aurait 32 + 24 + (48/2) 3²
		// sin(2π/48).
		{
			NkString falseE;
			const char *kText = "nkplan 3\n"
								"terrain largeur 30 profondeur 20 rue 5 nord 0\n"
								"murs ext 0.2 int 0.12\n"
								"batiment b \"Deux pièces et deux salles\"\n"
								"  niveau n0 \"Rez\" court \"Rez\" z 0 h 3\n"
								"    piece a sejour \"A\" rect 2 2 6 6\n"
								"    piece c bureau \"C\" rect 6 2 10 6\n"
								"    forme k salle sejour \"Carrée\" poly 2 6 8 6 8 10 2 10\n"
								"    forme r salle bureau \"Ronde\" cercle 20 10 3\n";
			double s48, c48;
			SinCosB(2.0 * kPiB / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN), s48, c48);
			const double round = static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN) / 2.0 * 3.1 * 3.1 * s48;
			const double expected = 8.2 * 4.2 + 6.2 * 4.2 - 6.2 * 0.2 + round;
			const double axis = 32.0 + 24.0 + static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN) / 2.0 * 9.0 * s48;
			double readValue = -1.0, ces = -1.0;
			NkPlanDocument de;
			NkPlanError ee;
			if (!ReadText(kText, de, ee))
				falseE = NkString(" plan refusé : ") + ee.message + " ;";
			else {
				const NkString back = NkPlanHtmlDrawingSet(de);
				nk_size q0, q1;
				double eh;
				if (!Page(back, "data-masse=\"1\"", q0, q1, eh))
					falseE = " pas de plan de masse ;";
				else {
					const nk_size g = Find(back, "<g data-batiment=\"b\" data-emprise=", q0);
					const nk_size jc = Find(back, "data-ces=\"", q0);
					readValue =
						g < q1 ? static_cast<double>(Read4(AttributeOf(back, g, "data-emprise"))) / 10000.0 : -1.0;
					ces = jc < q1 ? static_cast<double>(Read4(AttributeOf(back, jc, "data-ces"))) / 10000.0 : -1.0;
					if ((readValue > expected ? readValue - expected : expected - readValue) > 0.002)
						falseE += NkString(" emprise ") + Dec(readValue, 4) + " m² au lieu de " + Dec(expected, 4) +
								  " (à l'axe : " + Dec(axis, 4) + ") ;";
					if ((ces > expected / 600.0 ? ces - expected / 600.0 : expected / 600.0 - ces) > 0.0001)
						falseE += NkString(" CES ") + Dec(ces, 4) + " au lieu de " + Dec(expected / 600.0, 4) + " ;";
				}
			}
			const bool ok = falseE.Empty();
			Verdict(ok, "formes_emprise_au_nu",
					ok ? NkString("emprise ") + Dec(readValue, 4) +
							 " m² = 8,2 × 4,2 + 6,2 × 4,2 - 6,2 × 0,2 (le mur commun compté une fois) + (48/2) 3,1² "
							 "sin(2π/48) ; à l'axe : " +
							 Dec(axis, 4) + " ; CES " + Dec(ces, 4) + " = emprise / 600"
					   : NkString("écarts :") + falseE);
		}
		// 13. (FORMES-4) LES CONTRÔLES DU MODE --fichier CONNAISSENT LES FORMES : ceux que lance « --fichier ...
		// --dessin » (CheckDrawing, CheckViews), passés sur la maison des formes, passent ; une forme que le plan ne
		// dessine pas (« forme_plan_ignore ») ou que les façades oublient (« forme_facade_ignoree ») les fait rougir.
		{
			NkString detailD, detailV, survey;
			nk_size readCount = 0;
			const bool okD = CheckDrawing(d, detailD, readCount);
			NkPlanModel mv;
			NkPlanBuildModel(d, mv);
			const bool okV = CheckViews(d, mv, NkPlanModelObj(d, mv), detailV, survey);
			const bool ok = okD && okV && readCount > 0;
			Verdict(ok, "formes_controles_du_mode_fichier",
					ok ? NkString("DESSIN : ") + Integer(static_cast<nk_int64>(readCount)) +
							 " surfaces relues (pièces et salles), formes, ouvertures courbes et portes comptées ; "
							 "VUES : " +
							 survey
					   : NkString("écarts :") + (okD ? NkString() : NkString(" DESSIN") + detailD) +
							 (okV ? NkString() : NkString(" VUES") + detailV));
		}
		const char *output = env::GetEnvVar("NK_PLAN_FORMES_EXEMPLE"); // base : <base>.nkplan, .html, .obj, .mtl
		if (output && output[0]) {
			const NkString mtllib = BaseName(output) + ".mtl";
			const bool e1 = WriteText((NkString(output) + ".nkplan").CStr(), NkPlanWrite(d));
			const bool e2 = WriteText((NkString(output) + ".html").CStr(), folder);
			const bool e3 = WriteText((NkString(output) + ".obj").CStr(), NkPlanModelObj(d, m, mtllib.CStr()));
			const bool e4 = WriteText((NkString(output) + ".mtl").CStr(), NkPlanModelMtl(m));
			Verdict(e1 && e2 && e3 && e4, "formes_exemple_ecrit", NkString(output) + ".nkplan, .html, .obj et .mtl");
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// Le mode fichier : un plan réel, relu, réécrit, mesuré (ses chiffres ne vont dans aucun banc livré)
	// ---------------------------------------------------------------------------------------------------------------
	int FileMode(const char *path, const char *output, const char *drawing, const char *model) {
		NkPlanDocument d, d2;
		NkPlanError e;
		if (!NkPlanReadFile(path, d, e)) {
			Say(NkString("REFUS ") + e.message);
			return 2;
		}
		int rc = 0;
		const NkString t1 = NkPlanWrite(d);
		NkString ou;
		const bool reread = NkPlanRead(t1.CStr(), t1.Length(), d2, e);
		const bool equal = reread && NkPlanEqual(d, d2, ou);
		const bool stable = reread && NkPlanWrite(d2) == t1;
		Say(NkString(equal && stable ? "ALLER-RETOUR OK" : "ALLER-RETOUR ROUGE") +
			(ou.Empty() ? NkString() : NkString(" (") + ou + ")"));
		if (!(equal && stable))
			rc = 1;
		// le texte canonique est-il celui du fichier ?
		const NkVector<nk_uint8> raw = NkFile::ReadAllBytes(path);
		bool identical = raw.Size() == t1.Length();
		for (nk_size i = 0; identical && i < raw.Size(); ++i)
			identical = static_cast<char>(raw[i]) == t1.CStr()[i];
		Say(NkString("FORME CANONIQUE ") + (identical ? "oui (le fichier est exactement ce que NKPlan écrit)" : "non"));
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			for (nk_size in = 0; in < d.buildings[b].levels.Size(); ++in) {
				const NkPlanLevel &n = d.buildings[b].levels[in];
				NkVector<nk_int64> S;
				NkPlanSurfaces(d, n, S);
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					Say(NkString("surface ") + n.id + " " + n.rooms[i].id + " " + NkPlanQuartersText(S[i]));
			}
		NkVector<NkPlanDeviation> E;
		NkString summary;
		NkPlanCheckRooms(d, E, summary);
		for (nk_size i = 0; i < E.Size(); ++i)
			Say(NkString("ECART ") + E[i].rule + " " + E[i].sentence);
		Say(NkString(E.Empty() ? "REGLES OK " : "REGLES ROUGE ") + summary);
		if (output) {
			const bool ok = NkPlanWriteFile(output, d);
			Say(NkString(ok ? "ECRIT " : "ECRITURE IMPOSSIBLE ") + output);
			if (!ok)
				rc = 1;
		}
		if (drawing) {
			NkString detail;
			nk_size read = 0;
			const bool ok = CheckDrawing(d, detail, read);
			Say(NkString(ok ? "DESSIN OK " : "DESSIN ROUGE ") + Integer(static_cast<nk_int64>(read)) +
				" surfaces écrites relues" +
				(ok ? NkString(", égales aux surfaces calculées") : NkString(" ; écarts :") + detail));
			// (23/12) les façades et les coupes du dossier, relues
			NkPlanModel mv;
			NkPlanBuildModel(d, mv);
			NkString dv, survey;
			const bool okV = CheckViews(d, mv, NkPlanModelObj(d, mv), dv, survey);
			Say(NkString(okV ? "VUES OK " : "VUES ROUGE ") + survey +
				(okV ? NkString(" ; hauteurs = plan et OBJ, ouvertures = plan") : NkString(" ; écarts :") + dv));
			if (!okV)
				rc = 1;
			const NkString h = NkPlanHtmlDrawingSet(d);
			NkVector<nk_uint8> o;
			o.Resize(h.Length());
			for (nk_size i = 0; i < h.Length(); ++i)
				o[i] = static_cast<nk_uint8>(h.CStr()[i]);
			const bool writes = NkFile::WriteAllBytes(drawing, o);
			Say(NkString(writes ? "DOSSIER HTML " : "DOSSIER HTML IMPOSSIBLE ") + drawing);
			if (!ok || !writes)
				rc = 1;
		}
		if (model) {
			NkPlanModel m;
			NkPlanBuildModel(d, m);
			const NkString obj = NkPlanModelObj(d, m, (BaseName(model) + ".mtl").CStr());
			NkString detail, materials;
			nk_int64 total6 = 0;
			const bool ok = CheckModel(d, m, obj, detail, total6);
			DistinctMaterials(m, materials);
			Say(NkString(ok ? "MAQUETTE OK " : "MAQUETTE ROUGE ") + Integer(static_cast<nk_int64>(m.boxes.Size())) +
				" boîtes, " + Integer(m.openings) + " ouvertures percées (par niveau dans l'OBJ : " + openingsPerLevel +
				Integer(m.glazings) + " vitrages)" +
				(ok ? NkString(" ; murs = calcul à chaque niveau ; maillage fermé ; façades sans rainure, aucun toit "
							   "ouvert ; ") +
						  materials
					: NkString(" ; écarts :") + detail));
			for (nk_size i = 0; i < m.unplacedOpenings.Size(); ++i)
				Say(NkString("SANS MUR ") + m.unplacedOpenings[i]);
			const bool e1 = WriteText((NkString(model) + ".obj").CStr(), obj);
			const bool e2 = WriteText((NkString(model) + "_vues.html").CStr(), NkPlanModelViews(d, m));
			const bool e3 = WriteText((NkString(model) + ".mtl").CStr(), NkPlanModelMtl(m));
			Say(NkString(e1 && e2 && e3 ? "MAQUETTE ECRITE " : "MAQUETTE IMPOSSIBLE ") + model + ".obj (et .mtl)");
			if (!ok || !e1 || !e2 || !e3)
				rc = 1;
		}
		return rc;
	}
} // namespace

int main(int argc, char **argv) {
	const char *file = nullptr, *output = nullptr, *drawing = nullptr, *model = nullptr;
	for (int i = 1; i + 1 < argc; ++i) {
		const NkString a(argv[i]);
		if (a == "--fichier")
			file = argv[++i];
		else if (a == "--ecrire")
			output = argv[++i];
		else if (a == "--dessin")
			drawing = argv[++i];
		else if (a == "--maquette") // `--maquette <base>` : <base>.obj et <base>_vues.html
			model = argv[++i];
	}
	if (file)
		return FileMode(file, output, drawing, model);
	Say("NKPlanBanc : le format .nkplan, les surfaces nettes, le contrôle « pieces » (maison inventée)");
	BenchRoundTrip();
	BenchRejections();
	BenchSurfaces();
	BenchRules();
	BenchDrawing();
	BenchModel();
	BenchViews();
	BenchVersion2();
	BenchWallHeight();
	BenchUses();
	BenchShapes();
	Say(NkString("BILAN : ") + Integer(gOk) + " OK, " + Integer(gRed) + " ROUGE");
	return gRed == 0 ? 0 : 1;
}
