/**
 * @file NkPlanBenchShapes.inl
 * @brief Le banc 8 de NKPlanBanc (les formes), deuxième partie : BenchShapes, la tour ronde, ses escaliers
 *        tournants, ses ouvertures dans le mur courbe, sa coupole, mesurés sur le plan, le dessin et l'OBJ.
 * @note Morceau de banc/main.cpp, inclus DANS son espace de noms anonyme, après NkPlanBenchShapeMeasures.inl :
 *       il ne se compile pas seul.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
		NkReadObj o;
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

		auto gap = [&](int what, const NkString &who, const char *measure, double read, double expected, double tol) {
			++seen[what];
			if (!Near(read, expected, tol))
				bad[what] +=
					NkString(" ") + who + " " + measure + " " + Dec(read, 4) + " au lieu de " + Dec(expected, 4) + " ;";
		};
		auto required = [&](int what, bool ok, const NkString &sentence) {
			++seen[what];
			if (!ok)
				bad[what] += NkString(" ") + sentence + " ;";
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
					const NkObjMeasure mf = Measure(o, pre + "forme_" + f.id);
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
						const NkObjMeasure mm = Measure(o, nameM);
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
							const NkObjMeasure ms = Measure(o, pre + "sol_" + f.id);
							gap(HALL_ROUND, who, "aire du sol", ms.topArea, kPiB * rs * rs - stairwell, 0.01);
							if (stairwell == 0.0)
								gap(HALL_ROUND, who, "périmètre du sol", ms.verticalArea / Meter(NK_PLAN_SLAB),
									2.0 * kPiB * rs, 0.01);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall: {
							double area, perimeter, areaAxis, perimeterAxis;
							InsetPolygon(f.points, dE, area, perimeter, areaAxis, perimeterAxis);
							const NkObjMeasure ms = Measure(o, pre + "sol_" + f.id);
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
							const NkObjMeasure pg = Measure(o, pre + "pignon_" + f.id);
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
							const NkObjMeasure pg = Measure(o, pre + "pignon_" + f.id);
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
							const NkObjMeasure newel = Measure(o, pre + "noyau_" + f.id);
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
					const NkObjMeasure ma = Measure(o, pre + "marches_" + q.id);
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
						const NkObjMeasure g = Measure(o, pre + "garde_corps_" + q.id),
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
			auto checkStreet = [&](const NkPlanDocument &doc, const NkString &back, const char *what) {
				nk_size q0, q1;
				double eh;
				if (!Page(back, "data-masse=\"1\"", q0, q1, eh)) {
					falseR += NkString(" ") + what + " : pas de plan de masse ;";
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
					falseR += NkString(" ") + what + " : pas de rue « " + side + " » sur le plan de masse ;";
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
					falseR += NkString(" ") + what + " : rue de (" + Dec(x0, 2) + ", " + Dec(y0, 2) + ") à (" +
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
				NkReadObj oa;
				NkString erra;
				if (!ReadObjText(NkPlanModelObj(da, ma), oa, erra)) {
					falseA += NkString(" OBJ illisible ;");
					continue;
				}
				const NkObjMeasure ac = Measure(oa, "b_n0_acrotere_p");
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

