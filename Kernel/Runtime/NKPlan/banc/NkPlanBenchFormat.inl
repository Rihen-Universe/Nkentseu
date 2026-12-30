/**
 * @file NkPlanBenchFormat.inl
 * @brief Les bancs 1 à 4 de NKPlanBanc : l'aller-retour exact du format, les fichiers abîmés refusés (avec la
 *        bonne ligne), les surfaces nettes contre le calcul à la main, le contrôle « pieces ».
 * @note Morceau de banc/main.cpp, inclus DANS son espace de noms anonyme : il ne se compile pas seul.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
	struct NkDamaged {
			const char *name, *text;
			nk_int32 line;
			const char *sentence;
	};

	const char *kStart = "nkplan 1\nbatiment b \"B\"\nniveau n \"N\" court \"N\" z 0 h 3\n";

	void BenchRejections() {
		const NkDamaged testCase[] = {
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
		for (const NkDamaged &c : testCase) {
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
		for (const NkExpected &a : kExpected) {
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

