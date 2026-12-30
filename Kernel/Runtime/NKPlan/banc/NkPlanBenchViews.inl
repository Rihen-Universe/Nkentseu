/**
 * @file NkPlanBenchViews.inl
 * @brief Le banc 7 de NKPlanBanc : les façades et les coupes, relues (hauteurs, ouvertures de chaque côté,
 *        pièces coupées, escalier marche par marche).
 * @note Morceau de banc/main.cpp, inclus DANS son espace de noms anonyme : il ne se compile pas seul.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
	struct NkObjExtent {
			nk_int64 x0 = 0, x1 = 0, y0 = 0, y1 = 0, z0 = 0, z1 = 0;
			bool empty = true;
	};

	NkObjExtent ExtentInObj(const NkReadObj &o, const NkString &prefix) {
		NkObjExtent e;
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
	bool CoveredInObj(const NkReadObj &o, const NkObjExtent &e, const NkString &face, nk_int64 threshold, nk_int64 pu,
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
	struct NkExpectedOpening {
			NkString id, face;
			nk_int64 u0 = 0, u1 = 0, z0 = 0, z1 = 0;
			bool hidden =
				false; ///< aucun de ses 9 points n'est vu : chacun tombe sur un triangle de l'OBJ posé devant son mur
			bool hiddenProto =
				false;		   ///< la règle du prototype : une pièce fermée du même niveau devant, sur toute la largeur
			bool view = false; ///< retrouvée sur la feuille
	};

	void ExpectedOpenings(const NkPlanDocument &d, const NkPlanBuilding &b, const NkReadObj &obj, const NkObjExtent &e,
						  NkVector<NkExpectedOpening> &A) {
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
				NkExpectedOpening a;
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
	void CheckDimensions(const NkString &s, nk_size start, nk_size end, const NkPlanBuilding &b, const NkObjExtent &e,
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
		NkReadObj o;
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
			const NkObjExtent e = ExtentInObj(o, b.id + "_");
			// --- les façades
			const NkString f = NkPlanSvgFacades(d, m, ib, 1, 1);
			const nk_int64 scale = ReadInteger(AttributeOf(f, Find(f, "data-echelle=\"", 0), "data-echelle"));
			NkVector<NkExpectedOpening> A;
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
					NkExpectedOpening *a = nullptr;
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

