// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlan/NkPlanDrawing.cpp — le dessin 2D (voir l'en-tête). Tout est en entiers : les longueurs réelles en
// dix-millièmes de mètre, la feuille en centièmes de millimètre ; le SVG écrit des millimètres à deux décimales.
// La feuille reprend la charte du prototype Python des maisons (feuille.py, 22/12/2026) : A3 paysage, cadre,
// titre bleu pétrole, cartouche « RIHEN », nord, échelle graphique.
// =============================================================================
#include "NKPlan/NkPlanDrawing.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanSheet.h"
#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanShapes.h"

namespace nkentseu {
	namespace plan {
		// (23/12/2026) La feuille, ses unités, les usages, le repère et le cartouche vivaient ici dans un espace
		// anonyme : déplacés tels quels dans NkPlanSheet.h, pour que les façades et les coupes dessinent sur la même
		// feuille.
		using namespace sheet;

		namespace {
			// ---------------- (23/12, soir, version 3) LES FORMES sur le plan d'un niveau
			const char *KindName(NkPlanShapeKind g) {
				switch (g) {
					case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall:
						return "salle_ronde";
					case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall:
						return "salle_polygonale";
					case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall:
						return "mur_arc";
					case NkPlanShapeKind::NK_PlanShapeKind_Column:
						return "colonne";
					case NkPlanShapeKind::NK_PlanShapeKind_Dome:
						return "coupole";
					case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
						return "toit_deux_pans";
					case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof:
						return "toit_quatre_pans";
					case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair:
						return "escalier_tournant";
					case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof:
						return "toit_voute";
				}
				return "forme";
			}

			NkPlanPoint PolarD(double cx2, double cy2, double r, double t) {
				return NkPlanPoint{NkPlanRound(cx2 + r * NkPlanCos(t)), NkPlanRound(cy2 + r * NkPlanSin(t))};
			}

			/// Les points d'un arc (demi-unités) de t0 à t1 (dans ce sens), au prorata d'un tour.
			void ArcD(NkVector<NkPlanPoint> &p, double cx2, double cy2, double r, double t0, double t1) {
				const nk_int32 ns = NkPlanSegments(t1 - t0);
				for (nk_int32 k = 0; k <= ns; ++k)
					p.PushBack(PolarD(cx2, cy2, r, t0 + (t1 - t0) * static_cast<double>(k) / static_cast<double>(ns)));
			}

			/// Un secteur de couronne (demi-unités) : l'arc extérieur de t0 à t1, puis l'intérieur en revenant.
			void SecteurD(NkVector<NkPlanPoint> &p, double cx2, double cy2, double r0, double r1, double t0,
						  double t1) {
				p.Clear();
				ArcD(p, cx2, cy2, r1, t0, t1);
				NkVector<NkPlanPoint> q;
				if (r0 > 0.0)
					ArcD(q, cx2, cy2, r0, t0, t1);
				else
					q.PushBack(NkPlanPoint{NkPlanRound(cx2), NkPlanRound(cy2)});
				for (nk_size i = q.Size(); i-- > 0;)
					p.PushBack(q[i]);
			}

			/// Une polyligne réelle (demi-unités).
			void PolylineD(Sheet &f, const NkVector<NkPlanPoint> &p, const char *stroke, const char *thickness,
						   const NkString &extra) {
				NkString &o = f.o;
				o += "<polyline points=\"";
				for (nk_size i = 0; i < p.Size(); ++i) {
					if (i)
						o += " ";
					o += C(f.ox + DivRound(p[i].x * 10, 2 * f.scale)) + "," +
						 C(f.oy - DivRound(p[i].y * 10, 2 * f.scale));
				}
				o += NkString("\" fill=\"none\" stroke=\"") + stroke + "\" stroke-width=\"" + thickness + "\"" + extra +
					 "/>\n";
			}

			/// Les ouvertures d'un mur courbe : le mur blanchi sur leur largeur, puis le verre (une fenêtre) ou le
			/// seuil (une porte) sur l'axe. `data-ouverture-courbe` : « forme/rang » ; le banc relit leurs angles sur
			/// la feuille.
			void CurvedOpenings(Sheet &f, const NkPlanLevel &n, const NkPlanShape &fo, double rAxis, double e) {
				const double cx2 = static_cast<double>(2 * fo.cx), cy2 = static_cast<double>(2 * fo.cy);
				nk_int32 rankO = 0;
				for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
					const NkPlanCurvedOpening &q = n.curvedOpenings[i];
					if (!(q.shape == fo.id))
						continue;
					++rankO;
					if (q.side > 0) {
						// (FORMES-2) un côté de salle polygonale : un trapèze blanc sur l'épaisseur, puis le segment
						// d'axe (contre-épreuve « forme_poly_sans_ouverture » : rien n'est dessiné, comme rien n'est
						// percé)
						NkPlanPolySide c;
						if (NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Opening ||
							!NkPlanPolySideAt(fo, q.side, static_cast<nk_int64>(e), c))
							continue;
						const double s0 = 2.0 * static_cast<double>(q.center) - static_cast<double>(q.width);
						const double s1 = 2.0 * static_cast<double>(q.center) + static_cast<double>(q.width);
						NkVector<NkPlanPoint> p, axis;
						p.PushBack(NkPlanSidePoint(c, s0, e + 20.0));
						p.PushBack(NkPlanSidePoint(c, s1, e + 20.0));
						p.PushBack(NkPlanSidePoint(c, s1, -e - 20.0));
						p.PushBack(NkPlanSidePoint(c, s0, -e - 20.0));
						f.PolyHalfUnits(p, "#FFFFFF");
						axis.PushBack(NkPlanSidePoint(c, s0, 0.0));
						axis.PushBack(NkPlanSidePoint(c, s1, 0.0));
						PolylineD(f, axis, q.door ? "#8A6A4A" : "#3B6E99", "0.3",
								  NkString(" data-ouverture-courbe=\"") + fo.id + "/" + IntText(rankO) +
									  "\" data-porte=\"" + (q.door ? "1" : "0") + "\"");
						continue;
					}
					double t0, t1;
					NkPlanOpeningBounds(fo, q, t0, t1);
					NkVector<NkPlanPoint> p;
					SecteurD(p, cx2, cy2, rAxis - e - 20.0, rAxis + e + 20.0, t0, t1);
					f.PolyHalfUnits(p, "#FFFFFF");
					NkVector<NkPlanPoint> axis;
					ArcD(axis, cx2, cy2, rAxis, t0, t1);
					PolylineD(f, axis, q.door ? "#8A6A4A" : "#3B6E99", "0.3",
							  NkString(" data-ouverture-courbe=\"") + fo.id + "/" + IntText(rankO) +
								  "\" data-porte=\"" + (q.door ? "1" : "0") + "\"");
				}
			}

			/// Les formes d'un niveau, chacune dans un groupe `data-forme` ; la mesure de chacune (`data-mesure`) est
			/// le polygone que le banc relit contre le plan.
			void DrawShapes(Sheet &f, const NkPlanDocument &doc, const NkPlanLevel &n) {
				if (NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Plan_Ignored)
					return;
				NkString &o = f.o;
				const char *black = "#2B2B2B";
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanShape &fo = n.shapes[i];
					const double cx2 = static_cast<double>(2 * fo.cx), cy2 = static_cast<double>(2 * fo.cy);
					NkString attr;
					if (fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair)
						attr = NkString(" data-marches=\"") + IntText(fo.steps) + "\"";
					o += NkString("<g data-forme=\"") + fo.id + "\" data-genre=\"" + KindName(fo.kind) + "\"" + attr +
						 ">\n";
					NkVector<NkPlanPoint> p;
					switch (fo.kind) {
						case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall:
						case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall: {
							const nk_int64 e = NkPlanShapeThickness(doc, fo);
							NkPlanShapeOutline(fo, -e, p);
							f.PolyHalfUnits(p, black, " data-mesure=\"nu-exterieur\"");
							NkVector<NkPlanPoint> floor;
							NkPlanShapeFloor(doc, fo, floor);
							const Usage &u = UsageOf(fo.type);
							f.PolyHalfUnits(floor, u.background, " data-mesure=\"sol\"");
							if (u.pattern)
								f.PolyHalfUnits(floor, (NkString("url(#") + u.pattern + ")").CStr());
							// (FORMES-2) une salle polygonale a aussi ses ouvertures (avant : la salle ronde seule)
							// if (fo.genre == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall)
							CurvedOpenings(f, n, fo, static_cast<double>(2 * NkPlanShapeRadius(fo)),
										   static_cast<double>(e));
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall: {
							const double rAxis = static_cast<double>(2 * fo.r),
										 e = static_cast<double>(NkPlanShapeThickness(doc, fo));
							SecteurD(p, cx2, cy2, rAxis - e, rAxis + e, NkPlanRadians(fo.a0), NkPlanRadians(fo.a1));
							f.PolyHalfUnits(p, black, " data-mesure=\"mur\"");
							CurvedOpenings(f, n, fo, rAxis, e);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Column:
						case NkPlanShapeKind::NK_PlanShapeKind_Dome: {
							for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k)
								p.PushBack(PolarD(cx2, cy2, static_cast<double>(2 * fo.r),
												  2.0 * NK_PLAN_PI * static_cast<double>(k) /
													  static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN)));
							if (fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Column)
								f.PolyHalfUnits(p, "#5A5A5A", " data-mesure=\"colonne\"");
							else // au-dessus du plan de coupe : en tirets, comme tout ce qui est au-dessus
								f.PolyHalfUnits(p, "none",
												" stroke=\"#6E6E6E\" stroke-width=\"0.2\" stroke-dasharray=\"1.2,0.8\" "
												"data-mesure=\"coupole\"");
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
						case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof: {
							const nk_int64 X0 = 2 * (fo.rect.x0 - fo.overhang), Y0 = 2 * (fo.rect.y0 - fo.overhang);
							const nk_int64 X1 = 2 * (fo.rect.x1 + fo.overhang), Y1 = 2 * (fo.rect.y1 + fo.overhang);
							p.PushBack(NkPlanPoint{X0, Y0});
							p.PushBack(NkPlanPoint{X1, Y0});
							p.PushBack(NkPlanPoint{X1, Y1});
							p.PushBack(NkPlanPoint{X0, Y1});
							const char *dashes =
								" stroke=\"#8A5A44\" stroke-width=\"0.2\" stroke-dasharray=\"1.2,0.8\"";
							f.PolyHalfUnits(p, "none", (NkString(dashes) + " data-mesure=\"toit\"").CStr());
							// le faîtage, et les arêtiers d'un toit à quatre pans
							const bool four = fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof;
							const nk_int64 L = X1 - X0, W = Y1 - Y0;
							const bool alongX = four ? L >= W : fo.ridge == NkPlanOrientation::NK_PlanOrientation_H;
							const nk_int64 setback = four ? (alongX ? W : L) / 2 : 0;
							NkPlanPoint a, b;
							if (alongX)
								a = NkPlanPoint{X0 + setback, (Y0 + Y1) / 2},
								b = NkPlanPoint{X1 - setback, (Y0 + Y1) / 2};
							else
								a = NkPlanPoint{(X0 + X1) / 2, Y0 + setback},
								b = NkPlanPoint{(X0 + X1) / 2, Y1 - setback};
							NkVector<NkPlanPoint> l;
							l.PushBack(a);
							l.PushBack(b);
							PolylineD(f, l, "#8A5A44", "0.3", NkString(" data-faitage=\"1\""));
							if (four)
								for (int c = 0; c < 4; ++c) {
									NkVector<NkPlanPoint> h;
									h.PushBack(p[static_cast<nk_size>(c)]);
									const bool smallSide = alongX ? (c == 0 || c == 3) : (c == 0 || c == 1);
									h.PushBack(smallSide ? a : b);
									PolylineD(f, h, "#8A5A44", "0.2", NkString(" data-arretier=\"1\""));
								}
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: {
							// (FORMES-2) la voûte, au-dessus du plan de coupe : son emprise en tirets (sur le nu
							// extérieur des murs longs, prolongée du débord aux bouts, comme la maquette) et sa ligne
							// de clé
							const nk_int64 eM = doc.exteriorWall;
							const bool alongX = fo.ridge == NkPlanOrientation::NK_PlanOrientation_H;
							const nk_int64 extends = 2 * fo.overhang > eM ? 2 * fo.overhang : eM;
							const nk_int64 X0 = 2 * fo.rect.x0 - (alongX ? extends : eM),
										   X1 = 2 * fo.rect.x1 + (alongX ? extends : eM);
							const nk_int64 Y0 = 2 * fo.rect.y0 - (alongX ? eM : extends),
										   Y1 = 2 * fo.rect.y1 + (alongX ? eM : extends);
							p.PushBack(NkPlanPoint{X0, Y0});
							p.PushBack(NkPlanPoint{X1, Y0});
							p.PushBack(NkPlanPoint{X1, Y1});
							p.PushBack(NkPlanPoint{X0, Y1});
							f.PolyHalfUnits(p, "none",
											" stroke=\"#6E6E6E\" stroke-width=\"0.2\" stroke-dasharray=\"1.2,0.8\" "
											"data-mesure=\"toit\"");
							NkVector<NkPlanPoint> l;
							if (alongX) {
								l.PushBack(NkPlanPoint{X0, (Y0 + Y1) / 2});
								l.PushBack(NkPlanPoint{X1, (Y0 + Y1) / 2});
							} else {
								l.PushBack(NkPlanPoint{(X0 + X1) / 2, Y0});
								l.PushBack(NkPlanPoint{(X0 + X1) / 2, Y1});
							}
							PolylineD(f, l, "#6E6E6E", "0.3", NkString(" data-faitage=\"1\""));
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair: {
							const double r0 = static_cast<double>(2 * fo.r), r1 = static_cast<double>(2 * fo.r2);
							const double start = NkPlanRadians(fo.a0);
							const double sweep =
								NkPlanRadians(fo.a1) *
								(NkPlanActiveMutation() ==
											 NkPlanMutation::NK_PlanMutation_Shape_Stair_Direction_Ignored &&
										 fo.a1 < 0
									 ? -1.0
									 : 1.0);
							for (nk_int32 k = 0; k < fo.steps; ++k) {
								const double u = start + sweep * static_cast<double>(k) / static_cast<double>(fo.steps);
								const double v =
									start + sweep * static_cast<double>(k + 1) / static_cast<double>(fo.steps);
								SecteurD(p, cx2, cy2, r0, r1, u < v ? u : v, u < v ? v : u);
								f.PolyHalfUnits(p, "#E9DCC0",
												(NkString(" stroke=\"#4A4A4A\" stroke-width=\"0.15\" data-marche=\"") +
												 IntText(k + 1) + "\"")
													.CStr());
							}
							if (fo.r > 0) {
								NkVector<NkPlanPoint> c;
								for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k)
									c.PushBack(PolarD(cx2, cy2, r0,
													  2.0 * NK_PLAN_PI * static_cast<double>(k) /
														  static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN)));
								f.PolyHalfUnits(c, "#5A5A5A");
							}
							// la flèche de montée, sur le rayon moyen, du pied à la tête
							NkVector<NkPlanPoint> l;
							ArcD(l, cx2, cy2, (r0 + r1) / 2.0, start, start + sweep);
							PolylineD(f, l, "#0A4F57", "0.3", NkString(" data-fleche=\"1\""));
							break;
						}
					}
					o += "</g>\n";
				}
			}
		} // namespace

		nk_int64 NkPlanLevelScale(const NkPlanLevel &n) {
			NkPlanRect bb;
			if (!Box(n, bb))
				return 100;
			for (nk_int64 e : kScales)
				if (DivRound((bb.x1 - bb.x0) * 10, e) <= kZx1 - kZx0 &&
					DivRound((bb.y1 - bb.y0) * 10, e) <= kZy1 - kZy0)
					return e;
			return kScales[sizeof(kScales) / sizeof(kScales[0]) - 1];
		}

		NkString NkPlanSvgLevel(const NkPlanDocument &doc, nk_size ib, nk_size in, nk_int32 number, nk_int32 total) {
			return NkPlanSvgLevelWithSections(doc, ib, in, number, total, false, 0, 0);
		}

		NkString NkPlanSvgLevelWithSections(const NkPlanDocument &doc, nk_size ib, nk_size in, nk_int32 number,
											nk_int32 total, bool strokes, nk_int64 xA, nk_int64 yB) {
			const NkPlanBuilding &b = doc.buildings[ib];
			const NkPlanLevel &n = b.levels[in];
			const bool raw = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Drawing_Gross_Area;
			Sheet f;
			f.scale = NkPlanLevelScale(n);
			NkPlanRect bb;
			if (!Box(n, bb))
				bb = NkPlanRect{0, 0, NK_PLAN_UNITS_PER_METER, NK_PLAN_UNITS_PER_METER};
			const nk_int64 lw = f.L(bb.x1 - bb.x0), lh = f.L(bb.y1 - bb.y0);
			f.ox = kZx0 + (kZx1 - kZx0 - lw) / 2 - DivRound(bb.x0 * 10, f.scale);
			f.oy = kZy0 + (kZy1 - kZy0 - lh) / 2 + DivRound(bb.y1 * 10, f.scale);

			NkString &o = f.o;
			o += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420mm\" height=\"297mm\" viewBox=\"0 0 "
						  "420 297\" "
						  "font-family=\"Segoe UI, Arial, sans-serif\" data-niveau=\"") +
				 n.id + "\" data-echelle=\"" + IntText(f.scale) + "\">\n<defs>\n" + kPatterns + "</defs>\n";
			o += "<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/>\n";

			// 1. les sols, colorés par usage, et leur motif
			for (nk_size i = 0; i < n.rooms.Size(); ++i) {
				const NkPlanRoom &q = n.rooms[i];
				const Usage &u = UsageOf(q.type);
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					f.Rect(q.rects[k], u.background);
					if (u.pattern)
						f.Rect(q.rects[k], (NkString("url(#") + u.pattern + ")").CStr());
				}
			}
			// 2. les murs déduits
			NkVector<NkPlanDerivedWall> M;
			NkPlanWalls(doc, n, M);
			for (nk_size i = 0; i < M.Size(); ++i) {
				const NkPlanDerivedWall &m = M[i];
				const char *c = m.kind == NkPlanWallKind::NK_PlanWallKind_Exterior
									? "#2B2B2B"
									: (m.kind == NkPlanWallKind::NK_PlanWallKind_Interior ? "#4D4D4D" : "#8C8C8C");
				const nk_int64 x0 = f.ox + DivRound(m.r2.x0 * 5, f.scale), x1 = f.ox + DivRound(m.r2.x1 * 5, f.scale);
				const nk_int64 y0 = f.oy - DivRound(m.r2.y1 * 5, f.scale), y1 = f.oy - DivRound(m.r2.y0 * 5, f.scale);
				f.RectF(x0, y0, x1 - x0, y1 - y0, c,
						m.kind == NkPlanWallKind::NK_PlanWallKind_Exterior
							? " data-mur=\"ext\""
							: (m.kind == NkPlanWallKind::NK_PlanWallKind_Interior ? " data-mur=\"int\""
																				  : " data-mur=\"muret\""));
			}
			// la demi-épaisseur du mur percé par une ouverture (0 s'il n'y a pas de mur là). Première version : une
			// largeur fixe (« (max(ext, int)) / 2 + 0,02 m ») : le trou débordait des cloisons sur les sols (vu sur la
			// feuille)
			auto halfWall = [&M](NkPlanOrientation s, nk_int64 pos, nk_int64 a, nk_int64 z) {
				nk_int64 t = 0;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (M[i].orientation == s && M[i].pos == pos && M[i].a < z && a < M[i].b && M[i].thickness > t)
						t = M[i].thickness;
				return t / 2;
			};
			const nk_int64 margin = 30; // 3 mm réels : le trou couvre le bord du mur, sans mordre le sol
			// 3. les portes et leur battant
			for (nk_size i = 0; i < n.doors.Size(); ++i) {
				const NkPlanDoor &d = n.doors[i];
				const nk_int64 a = d.center - d.width / 2, z = d.center + d.width / 2;
				o += NkString("<g data-porte=\"") + d.type + "\">\n";
				const nk_int64 dm = halfWall(d.orientation, d.pos, a, z);
				if (dm > 0) {
					const nk_int64 g = dm + margin;
					NkPlanRect hole = d.orientation == NkPlanOrientation::NK_PlanOrientation_V
										  ? NkPlanRect{d.pos - g, a, d.pos + g, z}
										  : NkPlanRect{a, d.pos - g, z, d.pos + g};
					f.Rect(hole, "#FFFFFF");
				}
				// le côté où s'ouvre le battant : la pièce « vers », sondée à 0,20 m de part et d'autre du mur
				nk_int64 swingSide = 0;
				if (!d.toward.Empty())
					for (nk_int64 s = 1; s >= -1; s -= 2) {
						nk_int64 px = 0, py = 0;
						Point(d.orientation, d.pos + s * 2000, d.center, px, py);
						if (In(n, px, py) == d.toward) {
							swingSide = s;
							break;
						}
					}
				const bool swing = swingSide != 0 && !(d.type == "coulissante") && !(d.type == "baie");
				if (swing) {
					const bool dbl = d.type == "double";
					const int sheets = dbl ? 2 : 1;
					for (int k = 0; k < sheets; ++k) {
						// gonds : côté « charniere » (min par défaut) ; une double a un gond à chaque bout
						const bool hingeMax = dbl ? (k == 1) : (d.hinge == "max");
						const nk_int64 hinge = hingeMax ? z : a;
						const nk_int64 r = dbl ? d.width / 2 : d.width;
						const nk_int64 end = hingeMax ? hinge - r : hinge + r; // le bout fermé de la feuille
						nk_int64 gx = 0, gy = 0, bx = 0, by = 0, fx = 0, fy = 0;
						Point(d.orientation, d.pos, hinge, gx, gy);
						Point(d.orientation, d.pos + swingSide * r, hinge, bx,
							  by); // le bout de la feuille ouverte (à 90°)
						Point(d.orientation, d.pos, end, fx, fy);
						const nk_int64 GX = f.X(gx), GY = f.Y(gy), BX = f.X(bx), BY = f.Y(by), FX = f.X(fx),
									   FY = f.Y(fy);
						f.LineF(GX, GY, BX, BY, "#1E1E1E", "0.35");
						const nk_int64 cr = (BX - GX) * (FY - GY) - (BY - GY) * (FX - GX); // sens de l'arc, à l'écran
						o += NkString("<path d=\"M") + C(BX) + " " + C(BY) + " A" + C(f.L(r)) + " " + C(f.L(r)) +
							 " 0 0 " + (cr > 0 ? "1" : "0") + " " + C(FX) + " " + C(FY) +
							 "\" fill=\"none\" stroke=\"#1E1E1E\" stroke-width=\"0.15\" stroke-dasharray=\"0.8 "
							 "0.5\"/>\n";
					}
				} else if (d.type == "coulissante") {
					for (int k = 0; k < 2; ++k) {
						const nk_int64 dec = k == 0 ? -350 : 350; // deux vantaux, de part et d'autre de l'axe
						nk_int64 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
						Point(d.orientation, d.pos + dec, k == 0 ? a : d.center - d.width / 10, x1, y1);
						Point(d.orientation, d.pos + dec, k == 0 ? d.center + d.width / 10 : z, x2, y2);
						f.LineF(f.X(x1), f.Y(y1), f.X(x2), f.Y(y2), "#1E1E1E", "0.4");
					}
				} else {
					// une baie (ou une porte sans sens) : un vitrage, deux traits fins
					for (nk_int64 dec = -200; dec <= 200; dec += 400) {
						nk_int64 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
						Point(d.orientation, d.pos + dec, a, x1, y1);
						Point(d.orientation, d.pos + dec, z, x2, y2);
						f.LineF(f.X(x1), f.Y(y1), f.X(x2), f.Y(y2), "#2F74B5", "0.2");
					}
				}
				o += "</g>\n";
			}
			// 4. les fenêtres
			for (nk_size i = 0; i < n.windows.Size(); ++i) {
				const NkPlanWindow &w = n.windows[i];
				const nk_int64 a = w.center - w.width / 2, z = w.center + w.width / 2;
				o += "<g data-fenetre=\"1\">\n";
				const nk_int64 dm = halfWall(w.orientation, w.pos, a, z);
				if (dm > 0) {
					const nk_int64 g = dm + margin;
					f.Rect(w.orientation == NkPlanOrientation::NK_PlanOrientation_V
							   ? NkPlanRect{w.pos - g, a, w.pos + g, z}
							   : NkPlanRect{a, w.pos - g, z, w.pos + g},
						   "#FFFFFF");
				}
				// les traits du châssis, aux faces du mur (jamais 0 : la boucle ne finirait pas)
				const nk_int64 t = dm > 0 ? dm : (doc.exteriorWall / 2 > 0 ? doc.exteriorWall / 2 : 1);
				for (nk_int64 dec = -t; dec <= t; dec += t) {
					nk_int64 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
					Point(w.orientation, w.pos + dec, a, x1, y1);
					Point(w.orientation, w.pos + dec, z, x2, y2);
					f.LineF(f.X(x1), f.Y(y1), f.X(x2), f.Y(y2), "#2F74B5", dec == 0 ? "0.3" : "0.18");
				}
				o += "</g>\n";
			}
			// 4 bis. les escaliers (marches, flèche de montée, coupe) et les meubles en symboles, par usage. Rien ne
			// se pose sur un mur ni dans la zone d'une porte (sa largeur, de part et d'autre du mur) : chaque symbole
			// porte sa boîte réelle (`data-boite`, unités), que le banc relit contre les murs et les portes.
			{
				const bool withoutGuard =
					NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Drawing_Unguarded_Furniture;
				const nk_int64 inset =
					withoutGuard
						? 0
						: (doc.exteriorWall > doc.interiorWall ? doc.exteriorWall : doc.interiorWall) / 2 + 300;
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
				auto free = [&](const NkPlanRect &r, const NkVector<NkPlanRect> &placed) {
					if (withoutGuard)
						return true;
					for (nk_size i = 0; i < doorsZ.Size(); ++i)
						if (section(r, doorsZ[i]))
							return false;
					for (nk_size i = 0; i < M.Size(); ++i)
						if (section(NkPlanRect{2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1}, M[i].r2))
							return false;
					for (nk_size i = 0; i < placed.Size(); ++i)
						if (section(r, placed[i]))
							return false;
					return true;
				};
				auto boxAttr = [](const NkPlanRect &r) {
					return NkString(" data-boite=\"") + IntText(r.x0) + " " + IntText(r.y0) + " " + IntText(r.x1) +
						   " " + IntText(r.y1) + "\"";
				};
				const char *stroke = " stroke=\"#4A4A4A\" stroke-width=\"0.15\"";
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					const NkPlanRoom &q = n.rooms[i];
					if (q.rects.Empty())
						continue;
					const bool stair = q.type == "escalier" || q.type == "escalier_ext";
					// le plus grand rectangle de la pièce, rentré du demi-mur et d'une marge
					nk_size g = 0;
					for (nk_size k = 1; k < q.rects.Size(); ++k)
						if ((q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0) >
							(q.rects[g].x1 - q.rects[g].x0) * (q.rects[g].y1 - q.rects[g].y0))
							g = k;
					NkPlanRect R{q.rects[g].x0 + inset, q.rects[g].y0 + inset, q.rects[g].x1 - inset,
								 q.rects[g].y1 - inset};
					if (R.x1 <= R.x0 || R.y1 <= R.y0)
						continue;
					if (stair) {
						// (23/12, soir) le sens de montée, le palier avant une porte et la place de la volée sont
						// calculés par NkPlanStraightFlight (NkPlanShapes.cpp), où ce code a été DÉPLACÉ tel quel : la
						// maquette pose ses marches sur la même volée. Ici, il ne reste que le dessin.
						bool long_y = false, towardPlus = true;
						if (!NkPlanStraightFlight(doc, n, M, q, R, long_y, towardPlus))
							continue;
						const nk_int64 tread = 2800; // 0,28 m
						const nk_int64 lo = long_y ? R.y0 : R.x0, hi = long_y ? R.y1 : R.x1;
						const nk_int64 cx = (R.x0 + R.x1) / 2, cy = (R.y0 + R.y1) / 2, p = tread / 2;
						const nk_int64 foot = towardPlus ? lo + p : hi - p, head = towardPlus ? hi - p : lo + p,
									   setback = towardPlus ? -p : p;
						// `data-fleche` : du pied à la tête de la flèche (unités réelles), relu par le banc
						const NkString arrow = long_y
												   ? NkString(" data-fleche=\"") + IntText(cx) + " " + IntText(foot) +
														 " " + IntText(cx) + " " + IntText(head) + "\""
												   : NkString(" data-fleche=\"") + IntText(foot) + " " + IntText(cy) +
														 " " + IntText(head) + " " + IntText(cy) + "\"";
						o += NkString("<g data-escalier=\"") + q.id + "\"" + boxAttr(R) + arrow + ">\n";
						f.Rect(R, "#E9DCC0", stroke);
						for (nk_int64 t = lo + tread; t < hi; t += tread) {
							if (long_y)
								f.LineF(f.X(R.x0), f.Y(t), f.X(R.x1), f.Y(t), "#4A4A4A", "0.15");
							else
								f.LineF(f.X(t), f.Y(R.y0), f.X(t), f.Y(R.y1), "#4A4A4A", "0.15");
						}
						// la flèche de montée, du pied (« M ») à la tête, et la coupe
						if (long_y) {
							f.LineF(f.X(cx), f.Y(foot), f.X(cx), f.Y(head), "#0A4F57", "0.3");
							f.LineF(f.X(cx), f.Y(head), f.X(cx - p), f.Y(head + setback), "#0A4F57", "0.3");
							f.LineF(f.X(cx), f.Y(head), f.X(cx + p), f.Y(head + setback), "#0A4F57", "0.3");
							f.LineF(f.X(R.x0), f.Y(cy - p), f.X(R.x1), f.Y(cy + p), "#1E1E1E", "0.25",
									" stroke-dasharray=\"1.2 0.6\"");
							f.TextF(f.X(cx) + 120, f.Y(foot), "M", "2", "#0A4F57", "start", true);
						} else {
							f.LineF(f.X(foot), f.Y(cy), f.X(head), f.Y(cy), "#0A4F57", "0.3");
							f.LineF(f.X(head), f.Y(cy), f.X(head + setback), f.Y(cy - p), "#0A4F57", "0.3");
							f.LineF(f.X(head), f.Y(cy), f.X(head + setback), f.Y(cy + p), "#0A4F57", "0.3");
							f.LineF(f.X(cx - p), f.Y(R.y0), f.X(cx + p), f.Y(R.y1), "#1E1E1E", "0.25",
									" stroke-dasharray=\"1.2 0.6\"");
							f.TextF(f.X(foot), f.Y(cy) - 120, "M", "2", "#0A4F57", "middle", true);
						}
						o += "</g>\n";
						continue;
					}

					// les meubles de l'usage (la table : NkPlanFurnitureOf) ; posés dans le premier coin libre, dans un
					// sens ou l'autre. Première version : une table écrite ici, où toute pièce d'eau recevait douche et
					// lavabo (vu sur un plan réel : une buanderie avec douche)
					struct FurnitureItem {
							const char *name;
							nk_int64 w, h;
					};

					FurnitureItem list[4];
					NkPlanFurnitureItem table[4];
					const int count = NkPlanFurnitureOf(q, table, 4);
					for (int k = 0; k < count; ++k)
						list[k] = FurnitureItem{table[k].name, table[k].width, table[k].depth};
					NkVector<NkPlanRect> placedRects;
					for (int k = 0; k < count; ++k) {
						bool placed = false;
						for (int direction = 0; direction < 2 && !placed; ++direction)
							for (int corner = 0; corner < 4 && !placed; ++corner) {
								const nk_int64 w = direction ? list[k].h : list[k].w,
											   h = direction ? list[k].w : list[k].h;
								const nk_int64 x0 = (corner & 1) ? R.x1 - w : R.x0, y0 = (corner & 2) ? R.y1 - h : R.y0;
								const NkPlanRect B{x0, y0, x0 + w, y0 + h};
								if (B.x0 < R.x0 || B.x1 > R.x1 || B.y0 < R.y0 || B.y1 > R.y1 || !free(B, placedRects))
									continue;
								placed = true;
								placedRects.PushBack(B);
								o += NkString("<g data-meuble=\"") + list[k].name + "\" data-piece-meuble=\"" + q.id +
									 "\"" + boxAttr(B) + ">\n";
								f.Rect(B, "#FFFFFF", stroke);
								const nk_int64 mx = (B.x0 + B.x1) / 2, my = (B.y0 + B.y1) / 2;
								const nk_int64 bw = B.x1 - B.x0, bh = B.y1 - B.y0;
								const NkString name(list[k].name);
								if (name == "lit") { // les deux oreillers, côté du coin (contre le mur)
									const bool head_down = !(corner & 2) || direction;
									if (!direction) {
										const nk_int64 yo = head_down ? B.y0 + 600 : B.y1 - 3100;
										f.Rect(NkPlanRect{B.x0 + 900, yo, mx - 400, yo + 2500}, "#EFEFEF", stroke);
										f.Rect(NkPlanRect{mx + 400, yo, B.x1 - 900, yo + 2500}, "#EFEFEF", stroke);
									} else {
										const nk_int64 xo = (corner & 1) ? B.x1 - 3100 : B.x0 + 600;
										f.Rect(NkPlanRect{xo, B.y0 + 900, xo + 2500, my - 400}, "#EFEFEF", stroke);
										f.Rect(NkPlanRect{xo, my + 400, xo + 2500, B.y1 - 900}, "#EFEFEF", stroke);
									}
								} else if (name == "douche") {
									f.LineF(f.X(B.x0), f.Y(B.y0), f.X(B.x1), f.Y(B.y1), "#7FA7C9", "0.15");
									f.LineF(f.X(B.x0), f.Y(B.y1), f.X(B.x1), f.Y(B.y0), "#7FA7C9", "0.15");
								} else if (name == "lave_linge") {
									o += NkString("<circle cx=\"") + IntText(f.X(mx)) + "\" cy=\"" + IntText(f.Y(my)) +
										 "\" r=\"" + IntText(f.L(bw < bh ? bw : bh) * 35 / 100) + "\" fill=\"none\"" +
										 stroke + "/>\n";
								} else if (name == "penderie" ||
										   name == "etagere") { // la tringle ou la tablette, au milieu
									if (bw >= bh)
										f.LineF(f.X(B.x0), f.Y(my), f.X(B.x1), f.Y(my), "#4A4A4A", "0.15");
									else
										f.LineF(f.X(mx), f.Y(B.y0), f.X(mx), f.Y(B.y1), "#4A4A4A", "0.15");
								} else if (name == "voiture") { // le pare-brise
									if (bw >= bh)
										f.LineF(f.X(B.x0 + bw * 3 / 10), f.Y(B.y0), f.X(B.x0 + bw * 3 / 10), f.Y(B.y1),
												"#4A4A4A", "0.15");
									else
										f.LineF(f.X(B.x0), f.Y(B.y0 + bh * 3 / 10), f.X(B.x1), f.Y(B.y0 + bh * 3 / 10),
												"#4A4A4A", "0.15");
								} else if (name == "wc" || name == "lavabo" || name == "evier" ||
										   name == "lave_mains" || name == "baignoire") {
									o += NkString("<ellipse cx=\"") + IntText(f.X(mx)) + "\" cy=\"" + IntText(f.Y(my)) +
										 "\" rx=\"" + IntText(f.L(bw) * 35 / 100) + "\" ry=\"" +
										 IntText(f.L(bh) * 35 / 100) + "\" fill=\"#FFFFFF\"" + stroke +
										 " data-c=\"1\"/>\n";
								} else if (name == "plan_de_travail") {
									const nk_int64 r = (bw < bh ? bw : bh) / 4;
									for (int z = -1; z <= 1; z += 2)
										o += NkString("<circle cx=\"") + IntText(f.X(bw >= bh ? mx + z * 2 * r : mx)) +
											 "\" cy=\"" + IntText(f.Y(bw >= bh ? my : my + z * 2 * r)) + "\" r=\"" +
											 IntText(f.L(r)) + "\" fill=\"none\"" + stroke + "/>\n";
								} else if (name == "canape") { // le dossier, côté du mur
									if (bw >= bh)
										f.Rect((corner & 2) ? NkPlanRect{B.x0, B.y1 - 2000, B.x1, B.y1}
															: NkPlanRect{B.x0, B.y0, B.x1, B.y0 + 2000},
											   "#DDD5C8", stroke);
									else
										f.Rect((corner & 1) ? NkPlanRect{B.x1 - 2000, B.y0, B.x1, B.y1}
															: NkPlanRect{B.x0, B.y0, B.x0 + 2000, B.y1},
											   "#DDD5C8", stroke);
								}
								o += "</g>\n";
							}
					}
				}
			}
			// 4 ter. (23/12, soir, version 3) les formes du niveau
			DrawShapes(f, doc, n);
			// 5. les étiquettes : le nom et la surface nette
			NkVector<nk_int64> S;
			NkPlanSurfaces(doc, n, S);
			// (version 3) les surfaces nettes des salles : l'aire de leur sol dessiné (nu intérieur), en quarts
			NkVector<nk_int64> SF;
			for (nk_size i = 0; i < n.shapes.Size(); ++i) {
				nk_int64 q = 0;
				if (n.shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
					n.shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) {
					NkVector<NkPlanPoint> floor;
					NkPlanShapeFloor(doc, n.shapes[i], floor);
					q = NkPlanRound(NkPlanAreaHalfUnits(floor) * static_cast<double>(NK_PLAN_QUARTERS_PER_M2));
				}
				SF.PushBack(q);
			}
			NkVector<NkString> lines;
			for (nk_size i = 0; i < n.rooms.Size(); ++i) {
				const NkPlanRoom &q = n.rooms[i];
				if (q.nameHidden || q.name.Empty())
					continue;
				const bool withSurface = !(q.type == "escalier");
				nk_int64 cx = 0, cy = 0;
				if (q.hasLabel) {
					cx = q.label.x;
					cy = q.label.y;
				} else {
					cx = (q.rects[0].x0 + q.rects[0].x1) / 2;
					cy = (q.rects[0].y0 + q.rects[0].y1) / 2;
				}
				nk_int64 s = S[i];
				if (raw) { // contre-épreuve : la surface brute (sans les murs) est écrite
					s = 0;
					for (nk_size k = 0; k < q.rects.Size(); ++k)
						s += 4 * (q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0);
				}
				Lines(q.name, lines);
				const nk_int64 N = static_cast<nk_int64>(lines.Size()) + (withSurface ? 1 : 0);
				const nk_int64 step = 283, h = 240;
				const nk_int64 X = f.X(cx), Y = f.Y(cy);
				if (withSurface)
					o += NkString("<g data-piece=\"") + q.id + "\" data-niveau=\"" + n.id + "\" data-surface=\"" +
						 M2Attribute(s) + "\">\n";
				else
					o += NkString("<g data-piece=\"") + q.id + "\" data-niveau=\"" + n.id + "\">\n";
				for (nk_size k = 0; k < lines.Size(); ++k) {
					const nk_int64 kk = static_cast<nk_int64>(k);
					f.TextF(X, Y + (2 * kk - (N - 1)) * step / 2 + h * 35 / 100, lines[k], "2.4", "#1E1E1E", "middle",
							true, true);
				}
				if (withSurface)
					f.TextF(X, Y + (2 * (N - 1) - (N - 1)) * step / 2 + h * 35 / 100, NkPlanQuartersFr(s) + " m²",
							"2.1", "#0A4F57", "middle", false, true, false, " data-texte-surface=\"1\"");
				o += "</g>\n";
			}
			// (version 3) les étiquettes des salles, en leur centre (`data-salle`) ; celles des autres formes nommées
			for (nk_size i = 0; i < n.shapes.Size(); ++i) {
				const NkPlanShape &fo = n.shapes[i];
				const bool hall = fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
								  fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall;
				if (!hall || fo.nameHidden || fo.name.Empty())
					continue;
				nk_int64 cx = fo.cx, cy = fo.cy;
				if (fo.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) {
					nk_int64 sx = 0, sy = 0;
					for (nk_size k = 0; k < fo.points.Size(); ++k)
						sx += fo.points[k].x, sy += fo.points[k].y;
					cx = sx / static_cast<nk_int64>(fo.points.Size());
					cy = sy / static_cast<nk_int64>(fo.points.Size());
				}
				Lines(fo.name, lines);
				const nk_int64 N = static_cast<nk_int64>(lines.Size()) + 1;
				const nk_int64 step = 283, h = 240;
				const nk_int64 X = f.X(cx), Y = f.Y(cy);
				o += NkString("<g data-salle=\"") + fo.id + "\" data-niveau=\"" + n.id + "\" data-surface=\"" +
					 M2Attribute(SF[i]) + "\">\n";
				for (nk_size k = 0; k < lines.Size(); ++k) {
					const nk_int64 kk = static_cast<nk_int64>(k);
					f.TextF(X, Y + (2 * kk - (N - 1)) * step / 2 + h * 35 / 100, lines[k], "2.4", "#1E1E1E", "middle",
							true, true);
				}
				f.TextF(X, Y + (N - 1) * step / 2 + h * 35 / 100, NkPlanQuartersFr(SF[i]) + " m²", "2.1", "#0A4F57",
						"middle", false, true, false, " data-texte-surface=\"1\"");
				o += "</g>\n";
			}
			// 6. les cotes : les chaînes automatiques (bords des pièces), puis celles du plan
			NkVector<nk_int64> Xs, Ys;
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
					Xs.PushBack(n.rooms[i].rects[k].x0);
					Xs.PushBack(n.rooms[i].rects[k].x1);
					Ys.PushBack(n.rooms[i].rects[k].y0);
					Ys.PushBack(n.rooms[i].rects[k].y1);
				}
			Sort(Xs);
			Sort(Ys);
			// Première version : « mini = 3500 » (0,35 m réels) ; à 1:125 un tel segment fait 2,8 mm sur la feuille et
			// son texte (« 0,60 », environ 4,5 mm) chevauchait le voisin (vu sur un plan réel). Le seuil se juge donc
			// SUR LA FEUILLE : 5,5 mm au moins (L(55 × ech) = 550 centièmes de mm), et jamais sous 0,35 m.
			const nk_int64 mini = (55 * f.scale > 3500 &&
								   NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Drawing_Tight_Dimensions)
									  ? 55 * f.scale
									  : 3500;
			// chaque cote de la chaîne dit sa longueur SUR LA FEUILLE (centièmes de mm) : le banc la relit
			auto autoDimension = [&f, &o](nk_int64 a, nk_int64 b, nk_int64 pos, bool horizontal, const NkString &t) {
				o += NkString("<g data-cote-feuille=\"") + IntText(b > a ? b - a : a - b) + "\">\n";
				f.DimensionF(a, b, pos, horizontal, t);
				o += "</g>\n";
			};
			o += "<g data-cotes=\"auto\">\n";
			nk_int64 pre = Xs.Empty() ? 0 : Xs[0];
			for (nk_size i = 1; i < Xs.Size(); ++i)
				if (Xs[i] - pre >= mini) {
					autoDimension(f.X(pre), f.X(Xs[i]), f.Y(bb.y0) + 700, true, Meters(Xs[i] - pre));
					pre = Xs[i];
				}
			autoDimension(f.X(bb.x0), f.X(bb.x1), f.Y(bb.y0) + 1300, true, Meters(bb.x1 - bb.x0));
			pre = Ys.Empty() ? 0 : Ys[0];
			for (nk_size i = 1; i < Ys.Size(); ++i)
				if (Ys[i] - pre >= mini) {
					autoDimension(f.Y(pre), f.Y(Ys[i]), f.X(bb.x0) - 700, false, Meters(Ys[i] - pre));
					pre = Ys[i];
				}
			autoDimension(f.Y(bb.y0), f.Y(bb.y1), f.X(bb.x0) - 1300, false, Meters(bb.y1 - bb.y0));
			o += "</g>\n<g data-cotes=\"plan\">\n";
			for (nk_size i = 0; i < n.dimensions.Size(); ++i) {
				const NkPlanDimension &k = n.dimensions[i];
				if (k.a.y == k.b.y) {
					const nk_int64 y = f.Y(k.a.y + k.offset);
					f.LineF(f.X(k.a.x), f.Y(k.a.y), f.X(k.a.x), y, "#9A9A9A", "0.1");
					f.LineF(f.X(k.b.x), f.Y(k.b.y), f.X(k.b.x), y, "#9A9A9A", "0.1");
					f.DimensionF(f.X(k.a.x), f.X(k.b.x), y, true, k.text.Empty() ? Meters(k.b.x - k.a.x) : k.text);
				} else if (k.a.x == k.b.x) {
					const nk_int64 x = f.X(k.a.x + k.offset);
					f.LineF(f.X(k.a.x), f.Y(k.a.y), x, f.Y(k.a.y), "#9A9A9A", "0.1");
					f.LineF(f.X(k.b.x), f.Y(k.b.y), x, f.Y(k.b.y), "#9A9A9A", "0.1");
					f.DimensionF(f.Y(k.a.y), f.Y(k.b.y), x, false, k.text.Empty() ? Meters(k.b.y - k.a.y) : k.text);
				} else
					f.LineF(f.X(k.a.x), f.Y(k.a.y), f.X(k.b.x), f.Y(k.b.y), "#6E6E6E", "0.13");
			}
			o += "</g>\n";

			// 7. la colonne de droite : les usages présents, puis le tableau des surfaces
			nk_int64 y = 3600;
			f.TextF(kColumn, y, "Usages", "3", "#0A4F57", "start", true);
			y += 500;
			NkVector<NkString> seen;
			int col = 0;
			// (version 3) les types des salles s'ajoutent à ceux des pièces (avant : la boucle sur les pièces seules)
			NkVector<NkString> typesCaption;
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				typesCaption.PushBack(n.rooms[i].type);
			for (nk_size i = 0; i < n.shapes.Size(); ++i)
				if (n.shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
					n.shapes[i].kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
					typesCaption.PushBack(n.shapes[i].type);
			for (nk_size i = 0; i < typesCaption.Size(); ++i) {
				const NkString &ty = typesCaption[i];
				bool already = false;
				for (nk_size k = 0; k < seen.Size() && !already; ++k)
					already = seen[k] == ty;
				if (already)
					continue;
				seen.PushBack(ty);
				const Usage &u = UsageOf(ty);
				const nk_int64 x = kColumn + col * 5600;
				f.RectF(x, y - 300, 600, 380, u.background, " stroke=\"#6E6E6E\" stroke-width=\"0.12\"");
				if (u.pattern)
					f.RectF(x, y - 300, 600, 380, (NkString("url(#") + u.pattern + ")").CStr());
				f.TextF(x + 800, y, u.name[0] ? NkString(u.name) : ty, "2.3");
				if (++col == 2) {
					col = 0;
					y += 470;
				}
			}
			if (col)
				y += 470;
			y += 500;
			f.TextF(kColumn, y, "Surfaces nettes (murs déduits)", "3", "#0A4F57", "start", true);
			y += 480;
			nk_int64 closed = 0, open = 0;
			bool section = false;
			// plusieurs logements sur ce niveau (« commun » à part) : chaque ligne dit le sien, sinon six « Douche »
			// se suivent sans qu'on sache laquelle est où (vu sur un plan réel)
			NkVector<NkString> dwellings;
			for (nk_size i = 0; i < n.rooms.Size(); ++i) {
				const NkString &lg = n.rooms[i].dwelling;
				if (lg.Empty() || lg == "commun")
					continue;
				bool already = false;
				for (nk_size k = 0; k < dwellings.Size() && !already; ++k)
					already = dwellings[k] == lg;
				if (!already)
					dwellings.PushBack(lg);
			}
			const bool perDwelling = dwellings.Size() > 1 &&
									 NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Drawing_Without_Dwelling;
			for (nk_size i = 0; i < n.rooms.Size(); ++i) {
				const NkPlanRoom &q = n.rooms[i];
				if (q.type == "escalier")
					continue;
				if (NkPlanIsOpenType(doc, q.type))
					open += S[i];
				else
					closed += S[i];
				if (q.nameHidden || q.name.Empty())
					continue;
				if (y > 25600) {
					section = true;
					continue;
				}
				NkString line = SingleLine(q.name);
				if (perDwelling && !q.dwelling.Empty() && !(q.dwelling == "commun")) {
					line += " · ";
					line += q.dwelling;
				}
				f.TextF(kColumn, y, line, "2.1", "#333");
				f.TextF(41100, y, NkPlanQuartersFr(S[i]) + " m²", "2.1", "#333", "end");
				y += 340;
			}
			// (version 3) les salles, à la suite des pièces
			for (nk_size i = 0; i < n.shapes.Size(); ++i) {
				const NkPlanShape &fo = n.shapes[i];
				if (fo.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall &&
					fo.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
					continue;
				if (NkPlanIsOpenType(doc, fo.type))
					open += SF[i];
				else
					closed += SF[i];
				if (fo.nameHidden || fo.name.Empty())
					continue;
				if (y > 25600) {
					section = true;
					continue;
				}
				NkString line = SingleLine(fo.name);
				if (perDwelling && !fo.dwelling.Empty() && !(fo.dwelling == "commun")) {
					line += " · ";
					line += fo.dwelling;
				}
				f.TextF(kColumn, y, line, "2.1", "#333");
				f.TextF(41100, y, NkPlanQuartersFr(SF[i]) + " m²", "2.1", "#333", "end");
				y += 340;
			}
			if (section) {
				f.TextF(kColumn, y, "(la liste continue : voir le fichier du plan)", "2", "#6E6E6E");
				y += 340;
			}
			f.LineF(kColumn, y - 200, 41100, y - 200, "#6E6E6E", "0.15");
			f.TextF(kColumn, y + 60, "Pièces fermées", "2.2", "#1E1E1E", "start", true);
			f.TextF(41100, y + 60, NkPlanQuartersFr(closed) + " m²", "2.2", "#1E1E1E", "end", true);
			f.TextF(kColumn, y + 400, "Dehors, terrasses et galeries", "2.1", "#333");
			f.TextF(41100, y + 400, NkPlanQuartersFr(open) + " m²", "2.1", "#333", "end");

			// 7 bis. (FORMES-2) LES TRAITS DE COUPE : les plans des coupes A (x constant) et B (y constant) de la
			// feuille des coupes, en trait mixte au travers du niveau (1 m au-delà de chaque côté), repérés A et B à
			// chaque bout. `data-trait-coupe` et `data-plan` (UNITÉS, la valeur de la feuille des coupes) : le banc les
			// relit. Contre-épreuve « forme_trait_coupe_absent ». (Avant : aucun trait sur les plans.) (Premier essai :
			// le plan lu comme des demi-unités, le trait tombait à la moitié de sa coordonnée, hors de la maison ; le
			// banc partageait l'erreur et passait. Vu sur la feuille, corrigé des deux côtés.)
			NkPlanRect bt;
			if (strokes && NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Missing &&
				Box(n, bt)) {
				// 20 mm de feuille au-delà du niveau : au-delà des chaînes de cotes, où la lettre ne chevauche rien
				// (premier essai : 1 m réel, soit 10 mm au 1:100, et la lettre B tombait sur la chaîne de cotes de
				// gauche)
				//   const nk_int64 au_dela = NK_PLAN_UNITS_PER_METER;
				const nk_int64 sheet = 2000; // centièmes de mm
				for (int k = 0; k < 2; ++k) {
					const bool sectionA = k == 0;
					const nk_int64 plan = sectionA ? xA : yB; // unités (NkPlanSectionPlanes)
					// le premier essai, gardé sous la contre-épreuve « forme_trait_coupe_demi »
					const bool half = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Half;
					const nk_int64 s = half ? (sectionA ? f.ox + DivRound(plan * 10, 2 * f.scale)
														: f.oy - DivRound(plan * 10, 2 * f.scale))
											: (sectionA ? f.X(plan) : f.Y(plan));
					//   const nk_int64 u0 = sectionA ? f.Y(bt.y0 - au_dela) : f.X(bt.x0 - au_dela), u1 = sectionA ?
					//   f.Y(bt.y1 + au_dela) : f.X(bt.x1 + au_dela);
					const nk_int64 u0 = sectionA ? f.Y(bt.y0) + sheet : f.X(bt.x0) - sheet,
								   u1 = sectionA ? f.Y(bt.y1) - sheet : f.X(bt.x1) + sheet;
					const char *name = sectionA ? "A" : "B";
					o += NkString("<g data-trait-coupe=\"") + name + "\" data-plan=\"" + NkPlanNumberText(plan) +
						 "\">\n";
					const char *mixed = " stroke-dasharray=\"4,1,0.8,1\"";
					if (sectionA) {
						f.LineF(s, u0, s, u1, "#B8392B", "0.35", mixed);
						f.TextF(s, u1 - 150, name, "4", "#B8392B", "middle", true, true);
						f.TextF(s, u0 + 500, name, "4", "#B8392B", "middle", true, true);
					} else {
						f.LineF(u0, s, u1, s, "#B8392B", "0.35", mixed);
						f.TextF(u0 - 350, s + 140, name, "4", "#B8392B", "middle", true, true);
						f.TextF(u1 + 350, s + 140, name, "4", "#B8392B", "middle", true, true);
					}
					o += "</g>\n";
				}
			}

			// 8. le cadre, le titre, le nord, l'échelle, le cartouche (déplacés tels quels dans NkPlanSheet.h, 23/12)
			FrameAndTitleBlock(f, doc, b.name,
							   b.name + " · " + SingleLine(n.name) + " · sol à " + Meters(n.z) +
								   " m · hauteur d'étage " + Meters(n.h) + " m",
							   number, total);
			o += "</svg>\n";
			return o;
		}

		void NkPlanFootprints(const NkPlanDocument &doc, NkVector<NkPlanBuildingFootprint> &output, nk_int64 &total,
							  nk_int64 &coverage) {
			// (24/12, NKPlan.exe) SORTI DU PLAN DE MASSE, tel quel : la fenêtre de NKPlan affiche les mêmes chiffres
			// que la feuille (un calcul, un seul site). Le plan de masse l'appelle ; le banc relit la feuille.
			output.Clear();
			total = 0;
			coverage = 0;
			auto rectHalf = [](const NkPlanRect &r) { // un rectangle (unités) en polygone de demi-unités
				NkVector<NkPlanPoint> p;
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y1});
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y1});
				return p;
			};
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib) {
				const NkPlanBuilding &b = doc.buildings[ib];
				if (b.levels.Size() == 0)
					continue;
				nk_size bottom = 0;
				for (nk_size in = 1; in < b.levels.Size(); ++in)
					if (b.levels[in].z < b.levels[bottom].z)
						bottom = in;
				const NkPlanLevel &n = b.levels[bottom];
				NkPlanBuildingFootprint eb;
				eb.building = ib;
				NkVector<NkVector<NkPlanPoint>> &polys = eb.axis;
				nk_int64 area = 0;
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					const NkPlanRoom &q = n.rooms[i];
					if (q.type == "vide" || NkPlanIsOpenType(doc, q.type))
						continue;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &r = q.rects[k];
						area += 4 * (r.x1 - r.x0) * (r.y1 - r.y0);
						polys.PushBack(rectHalf(r));
					}
				}
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanShape &fo = n.shapes[i];
					if ((fo.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall &&
						 fo.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) ||
						NkPlanIsOpenType(doc, fo.type))
						continue;
					NkVector<NkPlanPoint> c;
					NkPlanShapeOutline(fo, 0, c);
					// NkPlanAreaHalfUnits rend des m² : 1 m² = 4e8 quarts (une demi-unité² vaut 2,5e-9 m²). Le premier
					// essai ajoutait les m² tels quels à des quarts (les salles ne comptaient pas : relevé par le banc,
					// 96 m² au lieu de 115,6)
					const double a = NkPlanAreaHalfUnits(c);
					area += NkPlanRound((a < 0.0 ? -a : a) * 4.0e8);
					polys.PushBack(c);
				}
				if (polys.Size() == 0)
					continue;
				// (FORMES-3, FORMES-4) LE CONTOUR AU NU EXTÉRIEUR : chaque pièce élargie du demi-mur extérieur (la
				// demi-épaisseur en demi-unités vaut l'épaisseur en unités), chaque salle à son nu extérieur. Il porte
				// les reculs (plan de masse) et, depuis FORMES-4, l'emprise : l'aire de l'UNION de ces contours (deux
				// pièces voisines se recouvrent sur le mur qui les sépare), la projection du bâti murs compris, comme
				// les règlements.
				NkVector<NkVector<NkPlanPoint>> &exts = eb.wallFace;
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					const NkPlanRoom &q = n.rooms[i];
					if (q.type == "vide" || NkPlanIsOpenType(doc, q.type))
						continue;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &r = q.rects[k];
						const nk_int64 e = doc.exteriorWall;
						NkVector<NkPlanPoint> p;
						p.PushBack(NkPlanPoint{2 * r.x0 - e, 2 * r.y0 - e});
						p.PushBack(NkPlanPoint{2 * r.x1 + e, 2 * r.y0 - e});
						p.PushBack(NkPlanPoint{2 * r.x1 + e, 2 * r.y1 + e});
						p.PushBack(NkPlanPoint{2 * r.x0 - e, 2 * r.y1 + e});
						exts.PushBack(p);
					}
				}
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanShape &fo = n.shapes[i];
					if ((fo.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall &&
						 fo.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) ||
						NkPlanIsOpenType(doc, fo.type))
						continue;
					NkVector<NkPlanPoint> c;
					NkPlanShapeOutline(fo, -(fo.thickness > 0 ? fo.thickness : doc.exteriorWall), c);
					exts.PushBack(c);
				}
				// (FORMES-2, gardé sous « forme_emprise_axe ») : « aire », la somme des pièces et des salles à l'axe
				// des murs
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Footprint_Axis)
					area = NkPlanRound(NkPlanUnionAreaHalfUnits(exts));
				eb.area = area;
				total += area;
				output.PushBack(eb);
			}
			const nk_int64 terrain = doc.hasTerrain ? 4 * doc.terrain.width * doc.terrain.depth : 0; // quarts
			coverage = terrain > 0 ? DivRound(total * 10000, terrain) : 0;
		}

		NkString NkPlanSvgSitePlan(const NkPlanDocument &doc, nk_int32 number, nk_int32 total) {
			// (FORMES-2) LE PLAN DE MASSE. Le repère du plan a son origine au coin sud-ouest du terrain (largeur selon
			// x, profondeur selon y) ; la rue longe la limite sud, de la largeur écrite (« rue »). L'emprise au sol
			// d'un bâtiment : les pièces et les salles de son niveau le plus bas, sauf les vides et les pièces ouvertes
			// ; (FORMES-2) à l'axe des murs ; (FORMES-4) au nu extérieur, l'union des contours élargis (`data-nu`),
			// contre- épreuve « forme_emprise_axe ». Ses reculs : (FORMES-2) de son rectangle englobant aux quatre
			// limites ; (FORMES-3) de son contour au nu extérieur, voir plus bas. Le CES : la somme des emprises sur
			// l'aire du terrain. Attributs relus par le banc : `data-masse`, `data-mesure="terrain"`, `data-batiment`
			// et `data-emprise` (m²), `data-recul` et `data-valeur` (unités), `data-ces` (dix-millièmes). (FORMES-3) la
			// rue longe le côté écrit (« cote_rue », sud par défaut), sur toute la limite ou sur le segment écrit ; ses
			// reculs se mesurent depuis le VRAI contour du bâtiment, au nu extérieur des murs (pièces élargies du
			// demi-mur extérieur, salles rondes et polygonales à leur nu extérieur), et chaque cote part du point du
			// contour le plus proche de la limite. Attributs en plus : `data-rue` (le côté), `data-recul-x`,
			// `data-recul-y` (le point de départ sur le contour, demi-unités). Contre-épreuves « forme_rue_cote_ignore
			// », « forme_recul_englobant » (le premier essai : l'englobant à l'axe des murs).
			const NkPlanTerrain &t = doc.terrain;
			const NkString side = t.streetSide.Empty() || NkPlanActiveMutation() ==
															  NkPlanMutation::NK_PlanMutation_Shape_Street_Side_Ignored
									  ? NkString("sud")
									  : t.streetSide;
			const bool streetX = side == "sud" || side == "nord"; // la rue longe une limite parallèle à x
			const nk_int64 rOf = t.hasStreetSegment && NkPlanActiveMutation() !=
														   NkPlanMutation::NK_PlanMutation_Shape_Street_Side_Ignored
									 ? t.streetFrom
									 : 0;
			const nk_int64 rA = t.hasStreetSegment && NkPlanActiveMutation() !=
														  NkPlanMutation::NK_PlanMutation_Shape_Street_Side_Ignored
									? t.streetTo
									: (streetX ? t.width : t.depth);
			// l'étendue dessinée (unités) : le terrain et sa rue
			const nk_int64 ex0 = side == "ouest" ? -t.street : 0, ex1 = side == "est" ? t.width + t.street : t.width;
			const nk_int64 ey0 = side == "sud" ? -t.street : 0, ey1 = side == "nord" ? t.depth + t.street : t.depth;
			Sheet f;
			f.scale = kScales[sizeof(kScales) / sizeof(kScales[0]) - 1];
			for (nk_int64 e : kScales)
				if (DivRound((ex1 - ex0) * 10, e) <= kZx1 - kZx0 - 3000 &&
					DivRound((ey1 - ey0) * 10, e) <= kZy1 - kZy0 - 3000) {
					f.scale = e;
					break;
				}
			// (FORMES-2, la rue au sud seulement : ox = kZx0 + (kZx1 - kZx0 - L(largeur)) / 2 ;
			//  oy = kZy0 + (kZy1 - kZy0 - L(profondeur + rue)) / 2 + L(profondeur))
			f.ox = kZx0 + (kZx1 - kZx0 - f.L(ex1 - ex0)) / 2 - f.L(ex0);
			f.oy = kZy0 + (kZy1 - kZy0 - f.L(ey1 - ey0)) / 2 + f.L(ey1);
			NkString &o = f.o;
			o += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420mm\" height=\"297mm\" viewBox=\"0 0 "
						  "420 297\" "
						  "font-family=\"Segoe UI, Arial, sans-serif\" data-masse=\"1\" data-echelle=\"") +
				 IntText(f.scale) + "\">\n<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/>\n";
			auto rectHalf = [](const NkPlanRect &r) { // un rectangle (unités) en polygone de demi-unités
				NkVector<NkPlanPoint> p;
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y1});
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y1});
				return p;
			};
			// la rue, puis le terrain
			if (t.street > 0) {
				// (FORMES-2 : NkPlanRect{0, -t.rue, t.largeur, 0}, data-rue="1", le texte au milieu)
				const NkPlanRect R = side == "sud"	   ? NkPlanRect{rOf, -t.street, rA, 0}
									 : side == "nord"  ? NkPlanRect{rOf, t.depth, rA, t.depth + t.street}
									 : side == "ouest" ? NkPlanRect{-t.street, rOf, 0, rA}
													   : NkPlanRect{t.width, rOf, t.width + t.street, rA};
				f.PolyHalfUnits(rectHalf(R), "#D9D9D6", (NkString(" data-rue=\"") + side + "\"").CStr());
				if (streetX)
					f.TextF(f.X((R.x0 + R.x1) / 2), f.Y((R.y0 + R.y1) / 2) + 120,
							NkString("Rue (") + Meters(t.street) + " m)", "3", "#555", "middle");
				else
					f.TextF(f.X((R.x0 + R.x1) / 2) + 120, f.Y((R.y0 + R.y1) / 2),
							NkString("Rue (") + Meters(t.street) + " m)", "3", "#555", "middle", false, false, true);
			}
			f.PolyHalfUnits(
				rectHalf(NkPlanRect{0, 0, t.width, t.depth}), "#EEF3E6",
				" stroke=\"#1E1E1E\" stroke-width=\"0.5\" stroke-dasharray=\"3,1\" data-mesure=\"terrain\"");
			// chaque bâtiment : son emprise, son nom, ses reculs
			// (24/12) les emprises, leurs contours et le CES viennent de NkPlanFootprints (le même calcul, sorti d'ici
			// pour la fenêtre de NKPlan) ; avant : calculés dans cette boucle, bâtiment par bâtiment
			NkVector<NkPlanBuildingFootprint> allFootprints;
			nk_int64 footprints = 0, computedCoverage = 0; // en quarts (demi-unités²) ; dix-millièmes
			NkPlanFootprints(doc, allFootprints, footprints, computedCoverage);
			NkString setbackDimensions; // les cotes des reculs de tous les bâtiments, posées par-dessus
			for (nk_size ie = 0; ie < allFootprints.Size(); ++ie) {
				const NkPlanBuildingFootprint &eb = allFootprints[ie];
				const NkPlanBuilding &b = doc.buildings[eb.building];
				const NkVector<NkVector<NkPlanPoint>> &polys = eb.axis;
				const NkVector<NkVector<NkPlanPoint>> &exts = eb.wallFace;
				const nk_int64 area = eb.area;
				const bool atWallFace = NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Footprint_Axis;
				nk_int64 x0 = polys[0][0].x, x1 = x0, y0 = polys[0][0].y, y1 = y0; // l'englobant, demi-unités
				for (nk_size i = 0; i < polys.Size(); ++i)
					for (nk_size k = 0; k < polys[i].Size(); ++k) {
						const NkPlanPoint &p = polys[i][k];
						x0 = p.x < x0 ? p.x : x0;
						x1 = p.x > x1 ? p.x : x1;
						y0 = p.y < y0 ? p.y : y0;
						y1 = p.y > y1 ? p.y : y1;
					}
				o += NkString("<g data-batiment=\"") + b.id + "\" data-emprise=\"" + M2Attribute(area) + "\">\n";
				// (FORMES-4) dessous, les contours au nu extérieur, plus sombres et sans trait (`data-nu`, leur union
				// est l'emprise) : les murs du pourtour apparaissent en bande ; dessus, les pièces et les salles à
				// l'axe
				if (atWallFace)
					for (nk_size i = 0; i < exts.Size(); ++i)
						f.PolyHalfUnits(exts[i], "#6F7882", " data-nu=\"1\"");
				for (nk_size i = 0; i < polys.Size(); ++i)
					f.PolyHalfUnits(polys[i], "#9AA3AD", " stroke=\"#4A4F55\" stroke-width=\"0.15\"");
				o += "</g>\n";
				// le nom, au milieu de la plus grande des parties (au milieu de l'englobant, il tombait entre les
				// parties d'un bâtiment éclaté, comme l'annexe de la maison des formes : premier essai gardé en
				// commentaire)
				//   f.TextF(f.X((x0 + x1) / 4), f.Y((y0 + y1) / 4) + 120, SingleLine(b.nom), "2.8", "#1E1E1E",
				//   "middle", true, true);
				nk_size large = 0;
				double largeArea = -1.0;
				for (nk_size i = 0; i < polys.Size(); ++i) {
					const double a = NkPlanAreaHalfUnits(polys[i]) < 0.0 ? -NkPlanAreaHalfUnits(polys[i])
																		 : NkPlanAreaHalfUnits(polys[i]);
					if (a > largeArea) {
						largeArea = a;
						large = i;
					}
				}
				nk_int64 gx0 = polys[large][0].x, gx1 = gx0, gy0 = polys[large][0].y, gy1 = gy0;
				for (nk_size k = 0; k < polys[large].Size(); ++k) {
					const NkPlanPoint &p = polys[large][k];
					gx0 = p.x < gx0 ? p.x : gx0;
					gx1 = p.x > gx1 ? p.x : gx1;
					gy0 = p.y < gy0 ? p.y : gy0;
					gy1 = p.y > gy1 ? p.y : gy1;
				}
				// (le nom s'écrit avec les cotes, par-dessus tous les bâtiments : plus bas)
				// les reculs (unités) : ouest, est, sud, nord, chacun en cote entre le bâtiment et la limite
				const nk_int64 X0 = x0 / 2, X1 = x1 / 2, Y0 = y0 / 2, Y1 = y1 / 2;
				// chaque cote part de la partie qui touche ce côté de l'englobant, à son milieu (premier essai : au
				// milieu de l'englobant ; sur un bâtiment éclaté, la cote finissait dans le vide)
				//   ym = (Y0 + Y1) / 2, xm = (X0 + X1) / 2
				// le milieu (unités) d'une partie dont un sommet est sur « bord » (demi-unités) : bord en x (ouest,
				// est) -> le milieu en y ; bord en y (sud, nord) -> le milieu en x
				auto middleOf = [&polys](nk_int64 edge, bool alongX) {
					for (nk_size i = 0; i < polys.Size(); ++i) {
						bool key = false;
						nk_int64 a = alongX ? polys[i][0].y : polys[i][0].x, z = a;
						for (nk_size k = 0; k < polys[i].Size(); ++k) {
							const NkPlanPoint &p = polys[i][k];
							key = key || (alongX ? p.x : p.y) == edge;
							const nk_int64 v = alongX ? p.y : p.x;
							a = v < a ? v : a;
							z = v > z ? v : z;
						}
						// au quart de la partie, pas au milieu : le nom du bâtiment, au milieu de sa plus grande
						// partie, ne tombe pas sur la cote (premier essai : (a + z) / 4, le milieu)
						if (key)
							return (3 * a + z) / 8;
					}
					return edge / 2;
				};
				const nk_int64 mO = middleOf(x0, true), mE = middleOf(x1, true), mS = middleOf(y0, false),
							   mN = middleOf(y1, false);
				const char *names[4] = {"ouest", "est", "sud", "nord"};
				// (FORMES-2, gardé sous « forme_recul_englobant ») : les valeurs depuis l'englobant à l'axe des murs
				nk_int64 values[4] = {X0, t.width - X1, Y0, t.depth - Y1};
				// le point de départ de chaque cote sur le bâtiment (demi-unités) : (premier essai) le bord de
				// l'englobant, au quart de la partie qui le touche
				nk_int64 startX[4] = {x0, x1, 2 * mS, 2 * mN}, startY[4] = {2 * mO, 2 * mE, y0, y1};
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Setback_Bounding) {
					// (FORMES-3) LE VRAI CONTOUR, au nu extérieur : chaque pièce élargie du demi-mur extérieur (la
					// demi-épaisseur en demi-unités vaut l'épaisseur en unités), chaque salle à son nu extérieur ; le
					// recul vers une limite est l'écart au sommet le plus proche (exact : des polygones, et le 48-gone
					// d'un cercle a ses sommets aux quatre points cardinaux) ; la cote part de ce sommet, ou du quart
					// du côté qui longe la limite. (FORMES-4 : les contours « exts » se construisent plus haut, avant
					// l'emprise qui s'en sert aussi.)
					for (int k = 0; k < 4; ++k) {
						const bool inX = k < 2, smallest = k == 0 || k == 2; // ouest, est : x ; sud, nord : y
						nk_int64 v = inX ? exts[0][0].x : exts[0][0].y;
						for (nk_size i = 0; i < exts.Size(); ++i)
							for (nk_size j = 0; j < exts[i].Size(); ++j) {
								const nk_int64 w = inX ? exts[i][j].x : exts[i][j].y;
								v = smallest ? (w < v ? w : v) : (w > v ? w : v);
							}
						// la première partie qui atteint v : l'étendue, le long de la limite, de ses sommets sur v
						bool found = false;
						nk_int64 lo = 0, hi = 0;
						for (nk_size i = 0; i < exts.Size() && !found; ++i)
							for (nk_size j = 0; j < exts[i].Size(); ++j) {
								if ((inX ? exts[i][j].x : exts[i][j].y) != v)
									continue;
								const nk_int64 u = inX ? exts[i][j].y : exts[i][j].x;
								lo = found ? (u < lo ? u : lo) : u;
								hi = found ? (u > hi ? u : hi) : u;
								found = true;
							}
						const nk_int64 pos = (3 * lo + hi) / 4;
						startX[k] = inX ? v : pos;
						startY[k] = inX ? pos : v;
						const nk_int64 seen = DivRound(v, 2); // unités
						values[k] = k == 0 ? seen : (k == 1 ? t.width - seen : (k == 2 ? seen : t.depth - seen));
					}
				}
				auto XD = [&f](nk_int64 d) {
					// Demi-unités vers la feuille, en X.
					return f.ox + DivRound(d * 10, 2 * f.scale);
				}; // demi-unités -> feuille
				auto YD = [&f](nk_int64 d) {
					// Demi-unités vers la feuille, en Y.
					return f.oy - DivRound(d * 10, 2 * f.scale);
				};
				// les cotes s'écrivent à part et se posent APRÈS tous les bâtiments : un bâtiment dessiné ensuite ne
				// cache plus le texte d'une cote qui le traverse (premier essai : la cote nord de la maison, sous le
				// kiosque)
				const NkString before = o;
				o = NkString();
				f.TextF(f.X((gx0 + gx1) / 4), f.Y((gy0 + gy1) / 4) + 120, SingleLine(b.name), "2.8", "#1E1E1E",
						"middle", true, true);
				for (int k = 0; k < 4; ++k) {
					o += NkString("<g data-recul=\"") + names[k] + "\" data-batiment=\"" + b.id + "\" data-valeur=\"" +
						 NkPlanNumberText(values[k]) + "\" data-recul-x=\"" + IntText(startX[k]) +
						 "\" data-recul-y=\"" + IntText(startY[k]) + "\">\n";
					// (FORMES-2 : f.CoteF(f.X(0), f.X(X0), f.Y(mO), ...) et ainsi de suite, depuis l'englobant)
					if (k == 0)
						f.DimensionF(f.X(0), XD(startX[k]), YD(startY[k]), true, Meters(values[k]));
					else if (k == 1)
						f.DimensionF(XD(startX[k]), f.X(t.width), YD(startY[k]), true, Meters(values[k]));
					else if (k == 2)
						f.DimensionF(f.Y(0), YD(startY[k]), XD(startX[k]), false, Meters(values[k]));
					else
						f.DimensionF(YD(startY[k]), f.Y(t.depth), XD(startX[k]), false, Meters(values[k]));
					o += "</g>\n";
				}
				setbackDimensions += o;
				o = before;
			}
			o += setbackDimensions;
			// le coefficient d'emprise au sol
			const nk_int64 terrain = 4 * t.width * t.depth; // quarts
			const nk_int64 ces =
				computedCoverage; // (avant : terrain > 0 ? DivRound(footprints * 10000, terrain) : 0, calculé ici)
			o += NkString("<g data-ces=\"") + NkPlanNumberText(ces) + "\" data-emprise-totale=\"" +
				 M2Attribute(footprints) + "\">\n";
			f.TextF(kZx0, kZy1 + 900,
					NkString("Terrain : ") + Meters(t.width) + " × " + Meters(t.depth) +
						" m = " + NkPlanQuartersFr(terrain) + " m² · emprise au sol : " + NkPlanQuartersFr(footprints) +
						" m² · CES : " + Meters(ces),
					"2.8", "#1E1E1E", "start", true);
			o += "</g>\n";
			FrameAndTitleBlock(f, doc, doc.title,
							   "Plan de masse · le terrain, l'emprise au sol, les reculs aux limites", number, total);
			o += "</svg>\n";
			return o;
		}

		NkString NkPlanHtmlDrawingSet(const NkPlanDocument &doc) {
			// (23/12) après les niveaux, pour chaque bâtiment : la feuille des façades et celle des coupes (lot 5)
			// (FORMES-2) en tête, le plan de masse (si le plan a un terrain) ; les niveaux portent les traits des
			// coupes
			const bool mass =
				doc.hasTerrain && NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Site_Plan_Missing;
			nk_int32 total = mass ? 1 : 0;
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib)
				total += static_cast<nk_int32>(doc.buildings[ib].levels.Size()) + 2;
			NkPlanModel model;
			NkPlanBuildModel(doc, model);
			NkString h("<!doctype html>\n<meta charset=\"utf-8\">\n<title>");
			h += Xml(doc.title.Empty() ? NkString("Plan") : doc.title);
			h += "</title>\n<style>@page{size:420mm 297mm;margin:0}body{margin:0}svg{display:block}</style>\n";
			nk_int32 number = 0;
			if (mass) {
				h += "<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
				h += NkPlanSvgSitePlan(doc, ++number, total);
				h += "</div>\n";
			}
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib) {
				nk_int64 xA = 0, yB = 0;
				bool plans = false;
				for (nk_size in = 0; in < doc.buildings[ib].levels.Size() && !plans; ++in)
					plans =
						doc.buildings[ib].levels[in].rooms.Size() > 0 || doc.buildings[ib].levels[in].shapes.Size() > 0;
				if (plans)
					NkPlanSectionPlanes(doc, model, ib, xA, yB);
				for (nk_size in = 0; in < doc.buildings[ib].levels.Size(); ++in) {
					h += "<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
					// (avant FORMES-2 : NkPlanSvgLevel, sans les traits des coupes)
					h += NkPlanSvgLevelWithSections(doc, ib, in, ++number, total, plans, xA, yB);
					h += "</div>\n";
				}
			}
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib) {
				h += "<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
				h += NkPlanSvgFacades(doc, model, ib, ++number, total);
				h += "</div>\n<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
				h += NkPlanSvgSections(doc, model, ib, ++number, total);
				h += "</div>\n";
			}
			return h;
		}

		namespace {
			/// Vrai si `nom` contient `mot` (en minuscules, lettres ASCII sans casse).
			bool NameContains(const NkString &name, const char *word) {
				const char *s = name.CStr();
				for (nk_size i = 0; i < name.Length(); ++i) {
					nk_size k = 0;
					while (word[k]) {
						char c = s[i + k];
						if (!c)
							break;
						if (c >= 'A' && c <= 'Z')
							c = static_cast<char>(c - 'A' + 'a');
						if (c != word[k])
							break;
						++k;
					}
					if (!word[k])
						return true;
				}
				return false;
			}
		} // namespace

		int NkPlanFurnitureOf(const NkPlanRoom &q, NkPlanFurnitureItem *output, int max) {
			NkPlanFurnitureItem l[4];
			int n = 0;
			auto put = [&l, &n](const char *name, nk_int64 width, nk_int64 depth) {
				if (n < 4)
					l[n++] = NkPlanFurnitureItem{name, width, depth};
			};
			if (NkPlanActiveMutation() ==
				NkPlanMutation::NK_PlanMutation_Naive_Uses) { // la table d'avant (contre-épreuve)
				if (q.type == "eau" && q.wc)
					put("wc", 4000, 6500);
				else if (q.type == "eau") {
					put("douche", 9000, 9000);
					put("lavabo", 6000, 4500);
				}
			} else if (q.type == "eau") {
				// une pièce d'eau se lit à son nom : buanderie, WC, douche, bain
				if (NameContains(q.name, "buanderie") || NameContains(q.name, "laverie") ||
					NameContains(q.name, "lingerie")) {
					put("lave_linge", 6000, 6000);
					put("evier", 6000, 4500);
				} else if (q.wc || (NameContains(q.name, "wc") && !NameContains(q.name, "douche"))) {
					put("wc", 4000, 6500);
					if (NameContains(q.name, "vestiaire") || NameContains(q.name, "accessible"))
						put("lave_mains", 4500, 3500);
				} else if (NameContains(q.name, "bain")) {
					put("baignoire", 17000, 7000);
					put("lavabo", 6000, 4500);
				} else if (NameContains(q.name, "douche") || NameContains(q.name, "salle") ||
						   NameContains(q.name, "eau")) {
					put("douche", 9000, 9000);
					put("lavabo", 6000, 4500);
				} else
					put("lavabo", 6000, 4500);
			}
			if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Naive_Uses || !(q.type == "eau")) {
				if (q.type == "chambre")
					put("lit", 16000, 20000);
				else if (q.type == "studio") {
					put("lit", 14000, 19000);
					put("plan_de_travail", 18000, 6000);
				} else if (q.type == "cuisine" || q.type == "cuisine_ext")
					put("plan_de_travail", 24000, 6000);
				else if (q.type == "sejour")
					put("canape", 20000, 9000);
				else if (q.type == "bureau")
					put("table", 14000, 7000);
				else if (q.type == "dressing")
					put("penderie", 16000, 6000);
				else if (q.type == "magasin")
					put("etagere", 12000, 4000);
				else if (q.type == "garage")
					put("voiture", 18000, 45000);
			}
			int k = 0;
			for (; k < n && k < max; ++k)
				output[k] = l[k];
			return k;
		}

	} // namespace plan
} // namespace nkentseu
