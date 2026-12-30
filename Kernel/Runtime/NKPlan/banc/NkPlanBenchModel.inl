/**
 * @file NkPlanBenchModel.inl
 * @brief Le banc de la maquette 3D de NKPlanBanc : l'OBJ écrit est relu puis mesuré (fermeture, volumes,
 *        enveloppe, matériaux) ; la version 2 du format, la hauteur des murs, la table des usages.
 * @note Morceau de banc/main.cpp, inclus DANS son espace de noms anonyme : il ne se compile pas seul.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// ---------------------------------------------------------------------------------------------------------------
	// La maquette 3D : l'OBJ écrit est RELU ici (pas la structure en mémoire), puis mesuré
	// ---------------------------------------------------------------------------------------------------------------
	struct NkReadObj {
			NkVector<NkString> names;	   ///< les objets « o »
			NkVector<nk_int64> v;		   ///< x, y, z de chaque sommet, en demi-unités (0,05 mm)
			NkVector<nk_int64> f;		   ///< a, b, c de chaque triangle (indices à partir de 0)
			NkVector<nk_int32> objectFace; ///< l'objet de chaque triangle
			NkVector<nk_int64> vn;		   ///< les normales (demi-unités : seul leur sens compte)
			NkVector<nk_int64> fn;		   ///< la normale de chaque coin (-1 : aucune)
	};

	/// Les triangles dont la normale « main droite » ne suit pas leurs `vn` (ou sans `vn`) : le lecteur de NKCraft
	/// lit l'ordre sur `vn` (NkRenduRealiste::LireObj) ; un triangle sans `vn` ou à contresens y serait vu de dos.
	nk_size BadlyTurned(const NkReadObj &o) {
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

	bool ReadObjText(const NkString &t, NkReadObj &o, NkString &err) {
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
	nk_int64 Volume6(const NkReadObj &o, const NkString &prefix, const char *const *kinds, int nKinds) {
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
	void Closure(const NkReadObj &o, nk_size &edges, nk_size &doubles, nk_size &degenerate) {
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
						 const char *what) {
			for (nk_size i = 0; i < v.Size(); ++i) {
				for (nk_size j = 0; j < a.Size(); ++j)
					if (a[j] == v[i]) {
						ok = false;
						detail += NkString(" ") + what + " partage « " + v[i] + " » ;";
					}
				for (nk_size j = 0; j < b.Size(); ++j)
					if (b[j] == v[i]) {
						ok = false;
						detail += NkString(" ") + what + " partage « " + v[i] + " » ;";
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
	nk_int32 ObjectsWithPrefix(const NkReadObj &o, const NkString &prefix) {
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
		NkReadObj o;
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
		h.from = 0;
		h.to = 40000;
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
		NkReadObj op;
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

