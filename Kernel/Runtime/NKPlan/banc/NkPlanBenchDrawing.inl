/**
 * @file NkPlanBenchDrawing.inl
 * @brief Le banc 5 de NKPlanBanc : la feuille du dessin 2D, RELUE, dit-elle les surfaces calculées, et tous les
 *        murs, portes et fenêtres ?
 * @note Morceau de banc/main.cpp, inclus DANS son espace de noms anonyme : il ne se compile pas seul.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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

