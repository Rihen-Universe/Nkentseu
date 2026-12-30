/**
 * @file NkPlanStructure.cpp
 * @brief Le modèle de structure tiré du plan (voir l'en-tête pour la loi).
 * @details Ordre du calcul : les niveaux du bas vers le haut, les panneaux de chaque plan, les murs portés, puis, du
 *          plan le plus haut vers le sol, les lignes de poutres, leurs noeuds, leurs travées et le passage des poteaux
 *          du dessus.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPlan/NkPlanStructure.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanModel.h" // la hauteur d'un muret (NK_PLAN_LOW_WALL_HEIGHT)
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace plan {

		namespace {

			/// Deux textes terminés par un zéro sont égaux (un pointeur nul n'est égal à rien).
			bool TextEqual(const char *a, const char *b) {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				nk_size i = 0;
				while (a[i] != 0 && b[i] != 0) {
					if (a[i] != b[i]) {
						return false;
					}
					++i;
				}
				return a[i] == b[i];
			}

			/// Tri par insertion puis dédoublonnage (quelques dizaines de valeurs par bâtiment).
			void SortUnique(NkVector<nk_int64> &values) {
				for (nk_size i = 1; i < values.Size(); ++i) {
					const nk_int64 x = values[i];
					nk_size j = i;
					while (j > 0 && values[j - 1] > x) {
						values[j] = values[j - 1];
						--j;
					}
					values[j] = x;
				}
				nk_size kept = 0;
				for (nk_size i = 0; i < values.Size(); ++i) {
					if (kept == 0 || values[kept - 1] != values[i]) {
						values[kept] = values[i];
						++kept;
					}
				}
				values.Resize(kept);
			}

			/// Un entier positif écrit chiffre par chiffre.
			NkString CountText(nk_int64 value) {
				char digits[24];
				nk_int32 i = 23;
				digits[i] = 0;
				nk_int64 rest = value < 0 ? 0 : value;
				do {
					--i;
					digits[i] = static_cast<char>('0' + static_cast<nk_int32>(rest % 10));
					rest /= 10;
				} while (rest > 0 && i > 0);
				return NkString(&digits[i]);
			}

			/// Le nom d'un axe vertical : A, B... Z, puis AA, AB...
			NkString AxisLetters(nk_size index) {
				NkString name;
				if (index >= 26) {
					name += static_cast<char>('A' + static_cast<nk_int32>(index / 26 - 1));
				}
				name += static_cast<char>('A' + static_cast<nk_int32>(index % 26));
				return name;
			}

			/// Un segment porté par une ligne du plan : x constant (V) ou y constant (H).
			struct Segment {
					NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V;
					nk_int64 pos = 0;
					nk_int64 a = 0;
					nk_int64 b = 0;
			};

			void AddSegment(NkVector<Segment> &segments, NkPlanOrientation orientation, nk_int64 pos, nk_int64 a,
							nk_int64 b) {
				if (b <= a) {
					return;
				}
				Segment s;
				s.orientation = orientation;
				s.pos = pos;
				s.a = a;
				s.b = b;
				segments.PushBack(s);
			}

			/// L'ordre des segments : l'orientation, la ligne, puis le début.
			bool SegmentBefore(const Segment &u, const Segment &v) {
				if (u.orientation != v.orientation) {
					return u.orientation == NkPlanOrientation::NK_PlanOrientation_V;
				}
				if (u.pos != v.pos) {
					return u.pos < v.pos;
				}
				return u.a < v.a;
			}

			/// Réunit les segments d'une même ligne qui se touchent ou se recouvrent.
			void MergeSegments(NkVector<Segment> &segments) {
				for (nk_size i = 1; i < segments.Size(); ++i) {
					const Segment x = segments[i];
					nk_size j = i;
					while (j > 0 && SegmentBefore(x, segments[j - 1])) {
						segments[j] = segments[j - 1];
						--j;
					}
					segments[j] = x;
				}
				nk_size kept = 0;
				for (nk_size i = 0; i < segments.Size(); ++i) {
					const Segment &s = segments[i];
					const bool sameLine =
						kept > 0 && segments[kept - 1].orientation == s.orientation && segments[kept - 1].pos == s.pos;
					if (sameLine && s.a <= segments[kept - 1].b) {
						if (s.b > segments[kept - 1].b) {
							segments[kept - 1].b = s.b;
						}
					} else {
						segments[kept] = s;
						++kept;
					}
				}
				segments.Resize(kept);
			}

			/// Le milieu d'un rectangle (coordonnées doublées) est strictement dans un autre.
			bool CenterInside(const NkPlanRect &cell, const NkPlanRect &r) {
				const nk_int64 cx2 = cell.x0 + cell.x1;
				const nk_int64 cy2 = cell.y0 + cell.y1;
				return 2 * r.x0 < cx2 && cx2 < 2 * r.x1 && 2 * r.y0 < cy2 && cy2 < 2 * r.y1;
			}

			/// Ce qui reste d'un rectangle une fois retirés d'autres rectangles, découpé en rectangles : des bandes le
			/// long de x, fusionnées d'une rangée à l'autre quand elles ont la même étendue.
			void Subtract(const NkPlanRect &r, const NkVector<NkPlanRect> &cutters, NkVector<NkPlanRect> &pieces) {
				pieces.Clear();
				NkVector<nk_int64> xs;
				NkVector<nk_int64> ys;
				xs.PushBack(r.x0);
				xs.PushBack(r.x1);
				ys.PushBack(r.y0);
				ys.PushBack(r.y1);
				for (nk_size i = 0; i < cutters.Size(); ++i) {
					const NkPlanRect &c = cutters[i];
					if (c.x0 > r.x0 && c.x0 < r.x1) {
						xs.PushBack(c.x0);
					}
					if (c.x1 > r.x0 && c.x1 < r.x1) {
						xs.PushBack(c.x1);
					}
					if (c.y0 > r.y0 && c.y0 < r.y1) {
						ys.PushBack(c.y0);
					}
					if (c.y1 > r.y0 && c.y1 < r.y1) {
						ys.PushBack(c.y1);
					}
				}
				SortUnique(xs);
				SortUnique(ys);
				for (nk_size j = 0; j + 1 < ys.Size(); ++j) {
					bool open = false;
					NkPlanRect run;
					for (nk_size i = 0; i + 1 < xs.Size(); ++i) {
						NkPlanRect cell;
						cell.x0 = xs[i];
						cell.x1 = xs[i + 1];
						cell.y0 = ys[j];
						cell.y1 = ys[j + 1];
						bool covered = false;
						for (nk_size c = 0; c < cutters.Size() && !covered; ++c) {
							covered = CenterInside(cell, cutters[c]);
						}
						if (!covered && open) {
							run.x1 = cell.x1;
						} else if (!covered) {
							run = cell;
							open = true;
						}
						const bool lastCell = i + 2 == xs.Size();
						if (open && (covered || lastCell)) {
							// la bande est finie : la coller sous une pièce de même étendue, ou la garder
							bool merged = false;
							for (nk_size p = 0; p < pieces.Size() && !merged; ++p) {
								if (pieces[p].x0 == run.x0 && pieces[p].x1 == run.x1 && pieces[p].y1 == run.y0) {
									pieces[p].y1 = run.y1;
									merged = true;
								}
							}
							if (!merged) {
								pieces.PushBack(run);
							}
							open = false;
						}
					}
				}
			}

			/// La surface commune de deux rectangles, en quarts (0 s'ils ne se recouvrent pas).
			nk_int64 OverlapQuarters(const NkPlanRect &u, const NkPlanRect &v) {
				const nk_int64 x0 = u.x0 > v.x0 ? u.x0 : v.x0;
				const nk_int64 x1 = u.x1 < v.x1 ? u.x1 : v.x1;
				const nk_int64 y0 = u.y0 > v.y0 ? u.y0 : v.y0;
				const nk_int64 y1 = u.y1 < v.y1 ? u.y1 : v.y1;
				if (x1 <= x0 || y1 <= y0) {
					return 0;
				}
				return 4 * (x1 - x0) * (y1 - y0);
			}

			/// Le nom français d'un genre de forme, pour la liste « non traité ».
			const char *ShapeKindName(NkPlanShapeKind kind) {
				switch (kind) {
					case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall:
						return "salle ronde";
					case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall:
						return "salle polygonale";
					case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall:
						return "mur en arc";
					case NkPlanShapeKind::NK_PlanShapeKind_Column:
						return "colonne";
					case NkPlanShapeKind::NK_PlanShapeKind_Dome:
						return "coupole";
					case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair:
						return "escalier tournant";
					case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof:
						return "voûte";
					default:
						return "forme";
				}
			}

			/// Une forme « toit » à pans : elle fait d'une toiture une charpente.
			bool IsFramedRoof(const NkPlanShape &shape) {
				return shape.kind == NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof ||
					   shape.kind == NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof;
			}

			/// Ajoute un noeud sur une poutre du plan, ou marque celui qui existe déjà.
			void AddBeamNode(NkPlanStructure &s, nk_int32 plane, nk_int64 x, nk_int64 y) {
				const nk_int32 found = NkPlanStructNodeAt(s, plane, x, y);
				if (found >= 0) {
					s.nodes[static_cast<nk_size>(found)].onBeam = true;
					return;
				}
				NkPlanStructNode node;
				node.plane = plane;
				node.p.x = x;
				node.p.y = y;
				node.onBeam = true;
				s.nodes.PushBack(node);
			}

			/// Les panneaux du plan k : les planchers du niveau k, puis les toitures du niveau k-1.
			void BuildPanels(const NkPlanDocument &doc, const NkPlanBuilding &building, nk_int32 plane,
							 NkPlanStructure &s) {
				const nk_int32 levelCount = static_cast<nk_int32>(s.levelOrder.Size());
				const NkPlanLevel &below =
					building.levels[static_cast<nk_size>(s.levelOrder[static_cast<nk_size>(plane - 1)])];
				const NkPlanLevel *above = nullptr;
				if (plane < levelCount) {
					above = &building.levels[static_cast<nk_size>(s.levelOrder[static_cast<nk_size>(plane)])];
				}
				const nk_size firstPanel = s.panels.Size();
				NkVector<NkPlanRect> floorRects;

				// (a) les planchers : un panneau par rectangle de pièce du niveau du dessus
				if (above != nullptr) {
					for (nk_size i = 0; i < above->rooms.Size(); ++i) {
						const NkPlanRoom &room = above->rooms[i];
						for (nk_size k = 0; k < room.rects.Size(); ++k) {
							// un « vide » (double hauteur) n'a pas de dalle, mais il empêche une toiture à ce plan :
							// celle de la pièce du dessous est plus haut, au-dessus du vide
							floorRects.PushBack(room.rects[k]);
							if (room.type == "vide") {
								continue;
							}
							NkPlanStructPanel panel;
							panel.plane = plane;
							panel.rect = room.rects[k];
							panel.kind = NkPlanPanelKind::NK_PlanPanelKind_Floor;
							panel.room = room.id;
							panel.usage = room.type;
							s.panels.PushBack(panel);
						}
					}
				}

				// (b) les toitures : ce qui reste des pièces fermées du niveau du dessous
				const bool roofForgotten =
					NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Roof_Forgotten;
				for (nk_size i = 0; i < below.rooms.Size() && !roofForgotten; ++i) {
					const NkPlanRoom &room = below.rooms[i];
					// une pièce ouverte (terrasse, porche) n'a pas de toit ; un « vide » en a un : celui de la pièce
					// d'en bas
					if (NkPlanIsOpenType(doc, room.type) && !(room.type == "vide")) {
						continue;
					}
					for (nk_size k = 0; k < room.rects.Size(); ++k) {
						NkVector<NkPlanRect> pieces;
						Subtract(room.rects[k], floorRects, pieces);
						for (nk_size p = 0; p < pieces.Size(); ++p) {
							NkPlanStructPanel panel;
							panel.plane = plane;
							panel.rect = pieces[p];
							panel.kind = NkPlanPanelKind::NK_PlanPanelKind_Flat_Roof;
							panel.room = room.id;
							panel.usage = NkString("toiture");
							for (nk_size f = 0; f < below.shapes.Size(); ++f) {
								if (IsFramedRoof(below.shapes[f]) && CenterInside(pieces[p], below.shapes[f].rect)) {
									panel.kind = NkPlanPanelKind::NK_PlanPanelKind_Framed_Roof;
									panel.usage = NkString("charpente");
								}
							}
							s.panels.PushBack(panel);
						}
					}
				}

				// la cage d'escalier recouverte par chaque panneau du plan
				for (nk_size p = firstPanel; p < s.panels.Size(); ++p) {
					for (nk_size i = 0; i < below.rooms.Size(); ++i) {
						const NkPlanRoom &room = below.rooms[i];
						if (!(room.type == "escalier")) {
							continue;
						}
						for (nk_size k = 0; k < room.rects.Size(); ++k) {
							s.panels[p].flightQuarters += OverlapQuarters(s.panels[p].rect, room.rects[k]);
						}
					}
				}
			}

			/// Les murs du niveau de rang k pèsent sur le plan k.
			void BuildWalls(const NkPlanDocument &doc, const NkPlanBuilding &building, nk_int32 plane,
							NkPlanStructure &s) {
				const NkPlanLevel &level =
					building.levels[static_cast<nk_size>(s.levelOrder[static_cast<nk_size>(plane)])];
				NkVector<NkPlanDerivedWall> derived;
				NkPlanWalls(doc, level, derived);
				for (nk_size i = 0; i < derived.Size(); ++i) {
					const NkPlanDerivedWall &d = derived[i];
					NkPlanStructWall wall;
					wall.plane = plane;
					wall.orientation = d.orientation;
					wall.pos = d.pos;
					wall.a = d.a;
					wall.b = d.b;
					wall.thickness = d.thickness;
					wall.height =
						d.kind == NkPlanWallKind::NK_PlanWallKind_Low_Wall ? NK_PLAN_LOW_WALL_HEIGHT : level.h;
					s.walls.PushBack(wall);
				}
			}

			/// Les lignes de poutres d'un plan, leurs noeuds et leurs travées.
			void BuildBeams(nk_int32 plane, NkPlanStructure &s) {
				NkVector<Segment> lines;
				for (nk_size i = 0; i < s.panels.Size(); ++i) {
					const NkPlanStructPanel &panel = s.panels[i];
					if (panel.plane != plane) {
						continue;
					}
					const NkPlanRect &r = panel.rect;
					AddSegment(lines, NkPlanOrientation::NK_PlanOrientation_V, r.x0, r.y0, r.y1);
					AddSegment(lines, NkPlanOrientation::NK_PlanOrientation_V, r.x1, r.y0, r.y1);
					AddSegment(lines, NkPlanOrientation::NK_PlanOrientation_H, r.y0, r.x0, r.x1);
					AddSegment(lines, NkPlanOrientation::NK_PlanOrientation_H, r.y1, r.x0, r.x1);
				}
				for (nk_size i = 0; i < s.walls.Size(); ++i) {
					const NkPlanStructWall &wall = s.walls[i];
					if (wall.plane == plane) {
						AddSegment(lines, wall.orientation, wall.pos, wall.a, wall.b);
					}
				}
				MergeSegments(lines);

				// les noeuds : les deux bouts de chaque ligne, puis les croisements d'une verticale et d'une
				// horizontale
				for (nk_size i = 0; i < lines.Size(); ++i) {
					const Segment &l = lines[i];
					if (l.orientation == NkPlanOrientation::NK_PlanOrientation_V) {
						AddBeamNode(s, plane, l.pos, l.a);
						AddBeamNode(s, plane, l.pos, l.b);
					} else {
						AddBeamNode(s, plane, l.a, l.pos);
						AddBeamNode(s, plane, l.b, l.pos);
					}
				}
				for (nk_size i = 0; i < lines.Size(); ++i) {
					const Segment &v = lines[i];
					if (v.orientation != NkPlanOrientation::NK_PlanOrientation_V) {
						continue;
					}
					for (nk_size j = 0; j < lines.Size(); ++j) {
						const Segment &h = lines[j];
						if (h.orientation != NkPlanOrientation::NK_PlanOrientation_H) {
							continue;
						}
						if (h.a <= v.pos && v.pos <= h.b && v.a <= h.pos && h.pos <= v.b) {
							AddBeamNode(s, plane, v.pos, h.pos);
						}
					}
				}

				// les travées : chaque ligne coupée à ses noeuds, dans l'ordre de sa coordonnée
				for (nk_size i = 0; i < lines.Size(); ++i) {
					const Segment &l = lines[i];
					const bool vertical = l.orientation == NkPlanOrientation::NK_PlanOrientation_V;
					NkVector<nk_int64> stops;
					for (nk_size n = 0; n < s.nodes.Size(); ++n) {
						const NkPlanStructNode &node = s.nodes[n];
						if (node.plane != plane || !node.onBeam) {
							continue;
						}
						const nk_int64 across = vertical ? node.p.x : node.p.y;
						const nk_int64 along = vertical ? node.p.y : node.p.x;
						if (across == l.pos && l.a <= along && along <= l.b) {
							stops.PushBack(along);
						}
					}
					SortUnique(stops);
					for (nk_size k = 0; k + 1 < stops.Size(); ++k) {
						NkPlanStructBeam beam;
						beam.plane = plane;
						beam.orientation = l.orientation;
						beam.pos = l.pos;
						beam.a = stops[k];
						beam.b = stops[k + 1];
						if (vertical) {
							beam.nodeA = NkPlanStructNodeAt(s, plane, l.pos, beam.a);
							beam.nodeB = NkPlanStructNodeAt(s, plane, l.pos, beam.b);
						} else {
							beam.nodeA = NkPlanStructNodeAt(s, plane, beam.a, l.pos);
							beam.nodeB = NkPlanStructNodeAt(s, plane, beam.b, l.pos);
						}
						s.beams.PushBack(beam);
					}
				}
			}

			/// Les poteaux venus du plan du dessus arrivent sur ce plan : un noeud de passage là où il n'y en a pas.
			void PassColumnsDown(nk_int32 plane, NkPlanStructure &s) {
				if (NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Column_Not_Continuous) {
					return;
				}
				const nk_size count = s.nodes.Size();
				for (nk_size n = 0; n < count; ++n) {
					if (s.nodes[n].plane != plane + 1) {
						continue;
					}
					const nk_int64 x = s.nodes[n].p.x;
					const nk_int64 y = s.nodes[n].p.y;
					if (NkPlanStructNodeAt(s, plane, x, y) >= 0) {
						continue;
					}
					NkPlanStructNode node;
					node.plane = plane;
					node.p.x = x;
					node.p.y = y;
					node.onBeam = false;
					s.nodes.PushBack(node);
				}
			}

			/// La grille d'axes et tous les noms qui en sortent.
			void NameEverything(NkPlanStructure &s) {
				NkVector<nk_int64> xs;
				NkVector<nk_int64> ys;
				for (nk_size n = 0; n < s.nodes.Size(); ++n) {
					xs.PushBack(s.nodes[n].p.x);
					ys.PushBack(s.nodes[n].p.y);
				}
				SortUnique(xs);
				SortUnique(ys);
				for (nk_size i = 0; i < xs.Size(); ++i) {
					NkPlanStructAxis axis;
					axis.orientation = NkPlanOrientation::NK_PlanOrientation_V;
					axis.pos = xs[i];
					axis.name = AxisLetters(i);
					s.axes.PushBack(axis);
				}
				for (nk_size i = 0; i < ys.Size(); ++i) {
					NkPlanStructAxis axis;
					axis.orientation = NkPlanOrientation::NK_PlanOrientation_H;
					axis.pos = ys[i];
					axis.name = CountText(static_cast<nk_int64>(i) + 1);
					s.axes.PushBack(axis);
				}
				for (nk_size n = 0; n < s.nodes.Size(); ++n) {
					NkString name;
					for (nk_size i = 0; i < xs.Size(); ++i) {
						if (xs[i] == s.nodes[n].p.x) {
							name += AxisLetters(i);
						}
					}
					for (nk_size i = 0; i < ys.Size(); ++i) {
						if (ys[i] == s.nodes[n].p.y) {
							name += CountText(static_cast<nk_int64>(i) + 1);
						}
					}
					s.nodes[n].name = name;
				}
				for (nk_size b = 0; b < s.beams.Size(); ++b) {
					const NkString &first = s.nodes[static_cast<nk_size>(s.beams[b].nodeA)].name;
					const NkString &second = s.nodes[static_cast<nk_size>(s.beams[b].nodeB)].name;
					s.beams[b].name = first + "-" + second;
				}
				for (nk_size c = 0; c < s.columns.Size(); ++c) {
					s.columns[c].name = NkString("P-") + s.nodes[static_cast<nk_size>(s.columns[c].topNode)].name;
				}
				for (nk_size f = 0; f < s.footings.Size(); ++f) {
					s.footings[f].name = NkString("S-") + s.nodes[static_cast<nk_size>(s.footings[f].node)].name;
				}
			}

		} // namespace

		NkPlanStructMutation NkPlanStructActiveMutation() {
			static nk_int32 read = -1;
			static NkPlanStructMutation mutation = NkPlanStructMutation::NK_PlanStructMutation_None;
			if (read >= 0) {
				return mutation;
			}
			read = 1;
			const char *value = env::GetEnvVar("NK_PLAN_STRUCTURE_MUTATION");
			if (TextEqual(value, "dalle_un_seul_sens_toujours")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Slab_Always_One_Way;
			} else if (TextEqual(value, "reactions_egales")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Equal_Reactions;
			} else if (TextEqual(value, "mur_oublie")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Wall_Forgotten;
			} else if (TextEqual(value, "poids_propre_oublie")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Self_Weight_Forgotten;
			} else if (TextEqual(value, "poteau_non_continu")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Column_Not_Continuous;
			} else if (TextEqual(value, "elu_sans_coefficients")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Uls_Without_Factors;
			} else if (TextEqual(value, "toiture_oubliee")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Roof_Forgotten;
			} else if (TextEqual(value, "volee_oubliee")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Flight_Forgotten;
			} else if (TextEqual(value, "reglage_ignore")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Setting_Ignored;
			} else if (TextEqual(value, "formes_silencieuses")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Silent_Shapes;
			} else if (TextEqual(value, "garde_fou_absent")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Safeguard_Missing;
			} else if (TextEqual(value, "usage_unique")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Single_Usage;
			} else if (TextEqual(value, "portee_longue_silencieuse")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Long_Span_Silent;
			} else if (TextEqual(value, "entete_tableau_non_repete")) {
				mutation = NkPlanStructMutation::NK_PlanStructMutation_Table_Head_Not_Repeated;
			}
			return mutation;
		}

		const char *NkPlanStructSafeguardText() {
			return "NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure "
				   "reste nécessaire.";
		}

		nk_int32 NkPlanStructNodeAt(const NkPlanStructure &structure, nk_int32 plane, nk_int64 x, nk_int64 y) {
			for (nk_size n = 0; n < structure.nodes.Size(); ++n) {
				const NkPlanStructNode &node = structure.nodes[n];
				if (node.plane == plane && node.p.x == x && node.p.y == y) {
					return static_cast<nk_int32>(n);
				}
			}
			return -1;
		}

		bool NkPlanBuildStructure(const NkPlanDocument &doc, const NkPlanBuilding &building, NkPlanStructure &output) {
			output = NkPlanStructure();
			output.building = building.id;

			// les niveaux, du plus bas au plus haut (tri par insertion sur l'altitude du sol)
			for (nk_size i = 0; i < building.levels.Size(); ++i) {
				output.levelOrder.PushBack(static_cast<nk_int32>(i));
			}
			for (nk_size i = 1; i < output.levelOrder.Size(); ++i) {
				const nk_int32 moved = output.levelOrder[i];
				nk_size j = i;
				while (j > 0 && building.levels[static_cast<nk_size>(output.levelOrder[j - 1])].z >
									building.levels[static_cast<nk_size>(moved)].z) {
					output.levelOrder[j] = output.levelOrder[j - 1];
					--j;
				}
				output.levelOrder[j] = moved;
			}
			const nk_int32 levelCount = static_cast<nk_int32>(output.levelOrder.Size());
			if (levelCount == 0) {
				return false;
			}
			for (nk_int32 k = 0; k < levelCount; ++k) {
				output.planeZ.PushBack(
					building.levels[static_cast<nk_size>(output.levelOrder[static_cast<nk_size>(k)])].z);
			}
			const NkPlanLevel &top =
				building.levels[static_cast<nk_size>(output.levelOrder[static_cast<nk_size>(levelCount - 1)])];
			output.planeZ.PushBack(top.z + top.h);

			// les formes qui ne sont pas calculées : citées une par une, jamais ignorées en silence
			const bool silent =
				NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Silent_Shapes;
			for (nk_int32 k = 0; k < levelCount && !silent; ++k) {
				const NkPlanLevel &level =
					building.levels[static_cast<nk_size>(output.levelOrder[static_cast<nk_size>(k)])];
				for (nk_size f = 0; f < level.shapes.Size(); ++f) {
					if (IsFramedRoof(level.shapes[f])) {
						continue;
					}
					NkString line("niveau ");
					line += level.id;
					line += " : ";
					line += level.shapes[f].id;
					line += " (";
					line += ShapeKindName(level.shapes[f].kind);
					line += ")";
					output.untreated.PushBack(line);
				}
			}

			// les panneaux des plans 1 à N, puis les murs portés par les plans 0 à N-1
			for (nk_int32 plane = 1; plane <= levelCount; ++plane) {
				BuildPanels(doc, building, plane, output);
			}
			for (nk_int32 plane = 0; plane < levelCount; ++plane) {
				BuildWalls(doc, building, plane, output);
			}

			// du plan le plus haut vers le sol : les poutres du plan, puis le passage des poteaux du dessus
			for (nk_int32 plane = levelCount; plane >= 0; --plane) {
				BuildBeams(plane, output);
				if (plane < levelCount) {
					PassColumnsDown(plane, output);
				}
			}

			// un poteau sous chaque noeud des plans 1 à N, une semelle sous chaque noeud du plan 0
			for (nk_size n = 0; n < output.nodes.Size(); ++n) {
				const nk_int32 plane = output.nodes[n].plane;
				if (plane == 0) {
					NkPlanStructFooting footing;
					footing.p = output.nodes[n].p;
					footing.node = static_cast<nk_int32>(n);
					output.nodes[n].footing = static_cast<nk_int32>(output.footings.Size());
					output.footings.PushBack(footing);
					continue;
				}
				const NkPlanLevel &level =
					building.levels[static_cast<nk_size>(output.levelOrder[static_cast<nk_size>(plane - 1)])];
				NkPlanStructColumn column;
				column.level = plane - 1;
				column.p = output.nodes[n].p;
				column.topNode = static_cast<nk_int32>(n);
				column.bottomNode = NkPlanStructNodeAt(output, plane - 1, column.p.x, column.p.y);
				column.height = level.h;
				column.continuity = !output.nodes[n].onBeam;
				output.nodes[n].column = static_cast<nk_int32>(output.columns.Size());
				output.columns.PushBack(column);
			}

			NameEverything(output);

			// les remarques : chaque poteau de continuité, par son nom et son niveau
			for (nk_size c = 0; c < output.columns.Size(); ++c) {
				const NkPlanStructColumn &column = output.columns[c];
				if (!column.continuity) {
					continue;
				}
				const NkPlanLevel &level =
					building.levels[static_cast<nk_size>(output.levelOrder[static_cast<nk_size>(column.level)])];
				NkString line("poteau de continuité ");
				line += column.name;
				line += " au niveau ";
				line += level.id;
				line += " : aucune poutre en tête, il descend la charge du dessus";
				output.remarks.PushBack(line);
			}
			return !output.panels.Empty() || !output.walls.Empty();
		}

	} // namespace plan
} // namespace nkentseu
