// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlan/NkPlanShapes.cpp — la géométrie des formes (version 3) et la volée des escaliers droits (voir l'en-tête).
// =============================================================================
#include "NKPlan/NkPlanShapes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace plan {

		double NkPlanSin(double a) {
			return math::NkSin(a);
		}

		double NkPlanCos(double a) {
			return math::NkCos(a);
		}

		double NkPlanSqrt(double v) {
			return v <= 0.0 ? 0.0 : math::NkSqrt(v);
		}

		double NkPlanAsin(double v) {
			return math::NkAsin(v < -1.0 ? -1.0 : (v > 1.0 ? 1.0 : v));
		}

		nk_int32 NkPlanSegments(double sweep) {
			const double step = 2.0 * NK_PLAN_PI / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN);
			const double b = sweep < 0.0 ? -sweep : sweep;
			nk_int32 n = static_cast<nk_int32>(b / step - 1e-9) + 1;
			return n < 2 ? 2 : n;
		}

		nk_int64 NkPlanShapeThickness(const NkPlanDocument &doc, const NkPlanShape &f) {
			return f.thickness > 0 ? f.thickness : doc.exteriorWall;
		}

		nk_int64 NkPlanShapeRadius(const NkPlanShape &f) {
			return NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Circle_Diameter ? f.r / 2 : f.r;
		}

		double NkPlanAreaHalfUnits(const NkVector<NkPlanPoint> &p) {
			double s = 0.0;
			for (nk_size i = 0; i < p.Size(); ++i) {
				const NkPlanPoint &a = p[i], &b = p[(i + 1) % p.Size()];
				s += static_cast<double>(a.x) * static_cast<double>(b.y) -
					 static_cast<double>(b.x) * static_cast<double>(a.y);
			}
			return s / 2.0 * 0.25e-8; // une demi-unité² = (0,5e-4 m)²
		}

		void NkPlanShapeOutline(const NkPlanShape &f, nk_int64 insetHalf, NkVector<NkPlanPoint> &output) {
			output.Clear();
			if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) {
				const double rho = static_cast<double>(2 * NkPlanShapeRadius(f) - insetHalf);
				for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k) {
					const double t =
						2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN);
					output.PushBack(NkPlanPoint{NkPlanRound(static_cast<double>(2 * f.cx) + rho * NkPlanCos(t)),
												NkPlanRound(static_cast<double>(2 * f.cy) + rho * NkPlanSin(t))});
				}
				return;
			}
			if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
				return;
			// les sommets en demi-unités, remis dans le sens trigonométrique
			NkVector<NkPlanPoint> p;
			for (nk_size i = 0; i < f.points.Size(); ++i)
				p.PushBack(NkPlanPoint{2 * f.points[i].x, 2 * f.points[i].y});
			if (NkPlanAreaHalfUnits(p) < 0.0)
				for (nk_size i = 0, j = p.Size() - 1; i < j; ++i, --j) {
					const NkPlanPoint t = p[i];
					p[i] = p[j];
					p[j] = t;
				}
			const nk_size n = p.Size();
			const double d = static_cast<double>(insetHalf);
			for (nk_size i = 0; i < n; ++i) {
				const NkPlanPoint &a = p[(i + n - 1) % n], &b = p[i], &c = p[(i + 1) % n];
				// les normales intérieures (à gauche, sens trigonométrique) des deux côtés qui se rencontrent en b
				double ux = static_cast<double>(b.x - a.x), uy = static_cast<double>(b.y - a.y);
				double vx = static_cast<double>(c.x - b.x), vy = static_cast<double>(c.y - b.y);
				const double read = NkPlanSqrt(ux * ux + uy * uy), lv = NkPlanSqrt(vx * vx + vy * vy);
				const double n1x = -uy / read, n1y = ux / read, n2x = -vy / lv, n2y = vx / lv;
				const double k = d / (1.0 + n1x * n2x + n1y * n2y); // l'onglet : les deux côtés décalés se coupent là
				output.PushBack(NkPlanPoint{NkPlanRound(static_cast<double>(b.x) + k * (n1x + n2x)),
											NkPlanRound(static_cast<double>(b.y) + k * (n1y + n2y))});
			}
		}

		double NkPlanUnionAreaHalfUnits(const NkVector<NkVector<NkPlanPoint>> &polys) {
			// (FORMES-4) les côtés en réels (des entiers exacts : les produits restent sous 2^53), polygone par
			// polygone
			struct Edge {
					double ax, ay, bx, by;
			};

			NkVector<Edge> edges;
			NkVector<nk_size> firstSide; // le premier côté de chaque polygone ; debut[i + 1] : la fin du polygone i
			NkVector<double> xs;		 // les bornes des tranches
			for (nk_size i = 0; i < polys.Size(); ++i) {
				firstSide.PushBack(edges.Size());
				const NkVector<NkPlanPoint> &p = polys[i];
				if (p.Size() < 3)
					continue;
				for (nk_size k = 0; k < p.Size(); ++k) {
					const NkPlanPoint &a = p[k], &b = p[(k + 1) % p.Size()];
					edges.PushBack(Edge{static_cast<double>(a.x), static_cast<double>(a.y), static_cast<double>(b.x),
										static_cast<double>(b.y)});
					xs.PushBack(static_cast<double>(a.x));
				}
			}
			firstSide.PushBack(edges.Size());
			// les croisements de deux côtés, strictement à l'intérieur des deux (aux bouts : déjà des sommets)
			for (nk_size i = 0; i < edges.Size(); ++i)
				for (nk_size j = i + 1; j < edges.Size(); ++j) {
					const Edge &u = edges[i], &v = edges[j];
					const double rx = u.bx - u.ax, ry = u.by - u.ay, sx = v.bx - v.ax, sy = v.by - v.ay;
					const double den = rx * sy - ry * sx;
					if (den > -0.5 && den < 0.5) // parallèles (entiers : le déterminant est entier)
						continue;
					const double qx = v.ax - u.ax, qy = v.ay - u.ay;
					const double tu = (qx * sy - qy * sx) / den, tv = (qx * ry - qy * rx) / den;
					if (tu > 0.0 && tu < 1.0 && tv > 0.0 && tv < 1.0)
						xs.PushBack(u.ax + tu * rx);
				}
			auto sort = [](NkVector<double> &t) { // par insertion : quelques centaines de valeurs
				for (nk_size i = 1; i < t.Size(); ++i) {
					const double x = t[i];
					nk_size j = i;
					while (j > 0 && t[j - 1] > x) {
						t[j] = t[j - 1];
						--j;
					}
					t[j] = x;
				}
			};
			sort(xs);
			double area = 0.0;
			NkVector<double> ys, starts, end;
			for (nk_size k = 0; k + 1 < xs.Size(); ++k) {
				const double x0 = xs[k], x1 = xs[k + 1];
				if (x1 - x0 < 1e-9)
					continue;
				// au milieu de la tranche : aucun sommet, aucun croisement ; chaque polygone y coupe des segments
				// (pair-impair)
				const double xm = (x0 + x1) / 2.0;
				starts.Clear();
				end.Clear();
				for (nk_size i = 0; i + 1 < firstSide.Size(); ++i) {
					ys.Clear();
					for (nk_size c = firstSide[i]; c < firstSide[i + 1]; ++c) {
						const Edge &s = edges[c];
						if ((s.ax < xm) != (s.bx < xm))
							ys.PushBack(s.ay + (xm - s.ax) * (s.by - s.ay) / (s.bx - s.ax));
					}
					sort(ys);
					for (nk_size m = 0; m + 1 < ys.Size(); m += 2) {
						starts.PushBack(ys[m]);
						end.PushBack(ys[m + 1]);
					}
				}
				// l'union des segments : triés par leur début, fusionnés
				for (nk_size i = 1; i < starts.Size(); ++i) {
					const double a = starts[i], z = end[i];
					nk_size j = i;
					while (j > 0 && starts[j - 1] > a) {
						starts[j] = starts[j - 1];
						end[j] = end[j - 1];
						--j;
					}
					starts[j] = a;
					end[j] = z;
				}
				double length = 0.0;
				for (nk_size i = 0; i < starts.Size();) {
					const double a = starts[i];
					double z = end[i];
					nk_size j = i + 1;
					while (j < starts.Size() && starts[j] <= z) {
						z = end[j] > z ? end[j] : z;
						++j;
					}
					length += z - a;
					i = j;
				}
				area += length * (x1 - x0);
			}
			return area;
		}

		void NkPlanShapeFloor(const NkPlanDocument &doc, const NkPlanShape &f, NkVector<NkPlanPoint> &output) {
			const bool raw = f.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall &&
							 NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Inset;
			// la demi-épaisseur du mur, en coordonnées doublées, vaut l'épaisseur en unités
			NkPlanShapeOutline(f, raw ? 0 : NkPlanShapeThickness(doc, f), output);
		}

		nk_int64 NkPlanStraightStairSteps(const NkPlanLevel &n) {
			return (n.h + 1799) / 1800 > 8 ? (n.h + 1799) / 1800 : 8; // 18 cm au plus, 8 au moins
		}

		bool NkPlanStraightFlight(const NkPlanDocument &doc, const NkPlanLevel &n, const NkVector<NkPlanDerivedWall> &M,
								  const NkPlanRoom &q, NkPlanRect &R, bool &longY, bool &towardPlus) {
			// (23/12, soir) déplacé tel quel du dessin (NkPlanDrawing.cpp, « 4 bis »), pour que la maquette pose ses
			// marches sur la même volée que le dessin
			const bool withoutGuard =
				NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Drawing_Unguarded_Furniture;
			const nk_int64 inset =
				withoutGuard ? 0
							 : (doc.exteriorWall > doc.interiorWall ? doc.exteriorWall : doc.interiorWall) / 2 + 300;
			if (q.rects.Empty())
				return false;
			NkVector<NkPlanRect> doorsZ; // la zone de chaque porte
			for (nk_size i = 0; i < n.doors.Size(); ++i) {
				const NkPlanDoor &d = n.doors[i];
				const nk_int64 a = d.center - d.width / 2, z = d.center + d.width / 2;
				doorsZ.PushBack(d.orientation == NkPlanOrientation::NK_PlanOrientation_V
									? NkPlanRect{d.pos - d.width, a, d.pos + d.width, z}
									: NkPlanRect{a, d.pos - d.width, z, d.pos + d.width});
			}
			auto section = [](const NkPlanRect &a, const NkPlanRect &b) {
				return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1;
			};
			// le plus grand rectangle de la pièce, rentré du demi-mur et d'une marge
			nk_size g = 0;
			for (nk_size k = 1; k < q.rects.Size(); ++k)
				if ((q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0) >
					(q.rects[g].x1 - q.rects[g].x0) * (q.rects[g].y1 - q.rects[g].y0))
					g = k;
			R = NkPlanRect{q.rects[g].x0 + inset, q.rects[g].y0 + inset, q.rects[g].x1 - inset, q.rects[g].y1 - inset};
			if (R.x1 <= R.x0 || R.y1 <= R.y0)
				return false;
			// le sens de montée : écrit dans le plan (version 2, « monte ») ou, sans lui, le long du grand côté
			// vers +x ou +y (première version : toujours ainsi, le format ne le disait pas)
			const NkString directionM = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Stair_Rise_Ignored
											? NkString()
											: q.riseDirection;
			longY = directionM.Empty() ? R.y1 - R.y0 >= R.x1 - R.x0 : (directionM == "+y" || directionM == "-y");
			towardPlus = !(directionM == "-x" || directionM == "-y");
			// le palier : la volée s'arrête avant la zone d'une porte, par le bout le plus proche
			for (nk_size k = 0; k < doorsZ.Size() && !withoutGuard; ++k) {
				if (!section(R, doorsZ[k]))
					continue;
				if (longY) {
					if (doorsZ[k].y0 + doorsZ[k].y1 < R.y0 + R.y1)
						R.y0 = doorsZ[k].y1 > R.y0 ? doorsZ[k].y1 : R.y0;
					else
						R.y1 = doorsZ[k].y0 < R.y1 ? doorsZ[k].y0 : R.y1;
				} else {
					if (doorsZ[k].x0 + doorsZ[k].x1 < R.x0 + R.x1)
						R.x0 = doorsZ[k].x1 > R.x0 ? doorsZ[k].x1 : R.x0;
					else
						R.x1 = doorsZ[k].x0 < R.x1 ? doorsZ[k].x0 : R.x1;
				}
			}
			const nk_int64 tread = 2800; // 0,28 m
			if ((longY ? R.y1 - R.y0 : R.x1 - R.x0) < 2 * tread)
				return false;
			if (!withoutGuard) { // la volée ne touche ni une porte ni un mur
				for (nk_size i = 0; i < doorsZ.Size(); ++i)
					if (section(R, doorsZ[i]))
						return false;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (section(NkPlanRect{2 * R.x0, 2 * R.y0, 2 * R.x1, 2 * R.y1}, M[i].r2))
						return false;
			}
			return true;
		}

		void NkPlanOpeningBounds(const NkPlanShape &f, const NkPlanCurvedOpening &o, double &t0, double &t1) {
			const nk_int64 r = f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ? NkPlanShapeRadius(f) : f.r;
			const double half = static_cast<double>(o.width) / (2.0 * static_cast<double>(r));
			const double tc = NkPlanRadians(o.angle);
			t0 = tc - half;
			t1 = tc + half;
		}

		bool NkPlanPolySideAt(const NkPlanShape &f, nk_int32 side, nk_int64 e, NkPlanPolySide &c) {
			const nk_size n = f.points.Size();
			if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall || side < 1 ||
				static_cast<nk_size>(side) > n || n < 3)
				return false;
			const nk_size ia = static_cast<nk_size>(side - 1), ib = static_cast<nk_size>(side) % n;
			c.ax = static_cast<double>(2 * f.points[ia].x), c.ay = static_cast<double>(2 * f.points[ia].y);
			c.bx = static_cast<double>(2 * f.points[ib].x), c.by = static_cast<double>(2 * f.points[ib].y);
			c.length = NkPlanSqrt((c.bx - c.ax) * (c.bx - c.ax) + (c.by - c.ay) * (c.by - c.ay));
			c.ux = (c.bx - c.ax) / c.length, c.uy = (c.by - c.ay) / c.length;
			// la normale vers le dehors : à l'opposé du centre des sommets
			double gx = 0.0, gy = 0.0;
			for (nk_size i = 0; i < n; ++i)
				gx += static_cast<double>(2 * f.points[i].x), gy += static_cast<double>(2 * f.points[i].y);
			gx /= static_cast<double>(n), gy /= static_cast<double>(n);
			c.nx = c.uy, c.ny = -c.ux;
			if (c.nx * (gx - c.ax) + c.ny * (gy - c.ay) > 0.0)
				c.nx = -c.nx, c.ny = -c.ny;
			// les coins : les contours décalés sont dans le sens trigonométrique ; le sommet écrit j y est le j-ième,
			// ou le (n - 1 - j)-ième si les sommets sont écrits dans le sens horaire
			NkVector<NkPlanPoint> outside, inside, p;
			NkPlanShapeOutline(f, -e, outside);
			NkPlanShapeOutline(f, e, inside);
			for (nk_size i = 0; i < n; ++i)
				p.PushBack(NkPlanPoint{2 * f.points[i].x, 2 * f.points[i].y});
			const bool inverse = NkPlanAreaHalfUnits(p) < 0.0;
			const nk_size ja = inverse ? n - 1 - ia : ia, jb = inverse ? n - 1 - ib : ib;
			c.corners[0] = outside[ja], c.corners[1] = outside[jb], c.corners[2] = inside[jb],
			c.corners[3] = inside[ja];
			auto s = [&](const NkPlanPoint &q) {
				return (static_cast<double>(q.x) - c.ax) * c.ux + (static_cast<double>(q.y) - c.ay) * c.uy;
			};
			const double a0 = s(c.corners[0]), a1 = s(c.corners[3]), b0 = s(c.corners[1]), b1 = s(c.corners[2]);
			c.sMin = a0 > a1 ? a0 : a1;
			c.sMax = b0 < b1 ? b0 : b1;
			return true;
		}

		NkPlanPoint NkPlanSidePoint(const NkPlanPolySide &c, double s, double d) {
			return NkPlanPoint{NkPlanRound(c.ax + c.ux * s + c.nx * d), NkPlanRound(c.ay + c.uy * s + c.ny * d)};
		}

	} // namespace plan
} // namespace nkentseu
