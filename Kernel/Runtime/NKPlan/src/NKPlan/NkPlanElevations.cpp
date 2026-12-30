/**
 * @file NkPlanElevations.cpp
 * @brief les façades et les coupes (voir l'en-tête). Tout est en entiers : la maquette en
 *        demi-unités (0,05 mm), la feuille en centièmes de millimètre. Une vue est une projection orthogonale : U, la
 *        position le long de la vue (de gauche à droite pour qui regarde), Z, la hauteur, et la profondeur, qui ordonne
 *        les boîtes de la plus lointaine à la plus proche (l'algorithme du peintre, exact ici : deux boîtes disjointes et
 *        alignées sur les axes qui se recouvrent en projection sont l'une devant l'autre).
 * @details La charte reprend le prototype Python des coupes et façades (coupes_facades.py, 27/11/2026) : le sol #EFE6D6, la
 *          ligne du sol #5A4A32, l'enduit #F4F1EA, les vitrages #BFD9EE, la porte d'entrée #8A6A4A, les dalles #BDB6A6, les
 *          pièces coupées teintées par usage à 0,55, les cotes de niveau à gauche.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanSheet.h"
#include "NKPlan/NkPlanShapes.h"

namespace nkentseu {
	namespace plan {
		using namespace sheet;

		namespace {
			// ---------------- la mise en page (centièmes de mm)
			static constexpr nk_int64 kLeft = 1300, kTop = 3000; // le coin de la zone des vues
			static constexpr nk_int64 kMarginG = 3200, kMarginD = 400, kMarginH = 900, kMarginB = 1000;
			static constexpr nk_int64 kGroundDepth = 12000; // 0,60 m de terre dessinée sous le sol fini (demi-unités)
			static constexpr nk_int64 kGroundOverhang = 30000; // le sol déborde de 1,50 m de chaque côté (demi-unités)

			/// L'étendue des boîtes d'un bâtiment (demi-unités).
			struct NkExtent {
					nk_int64 x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
					bool empty = true;

					void Add(const NkPlanBox &b) {
						if (empty) {
							x0 = b.x0, y0 = b.y0, z0 = b.z0, x1 = b.x1, y1 = b.y1, z1 = b.z1;
							empty = false;
							return;
						}
						x0 = b.x0 < x0 ? b.x0 : x0;
						y0 = b.y0 < y0 ? b.y0 : y0;
						z0 = b.z0 < z0 ? b.z0 : z0;
						x1 = b.x1 > x1 ? b.x1 : x1;
						y1 = b.y1 > y1 ? b.y1 : y1;
						z1 = b.z1 > z1 ? b.z1 : z1;
					}

					/// (version 3) un sommet de solide
					void Add(const NkPlanVertex3 &p) {
						NkPlanBox b;
						b.x0 = b.x1 = p.x;
						b.y0 = b.y1 = p.y;
						b.z0 = b.z1 = p.z;
						Add(b);
					}
			};

			/// Le rang de maquette du premier niveau du bâtiment (les niveaux sont numérotés bâtiment après bâtiment).
			nk_int32 FirstRank(const NkPlanDocument &doc, nk_size ib) {
				nk_int32 r = 0;
				for (nk_size i = 0; i < ib; ++i)
					r += static_cast<nk_int32>(doc.buildings[i].levels.Size());
				return r;
			}

			/// Les boîtes du bâtiment et leur étendue ; (version 3) ses solides aussi, dans « idxS », et leurs sommets
			/// dans l'étendue (une coupole dépasse le toit).
			void BoxesOf(const NkPlanDocument &doc, const NkPlanModel &m, nk_size ib, NkVector<nk_size> &idx, NkExtent &e,
						 NkVector<nk_size> &idxS) {
				const nk_int32 r0 = FirstRank(doc, ib),
							   r1 = r0 + static_cast<nk_int32>(doc.buildings[ib].levels.Size());
				idx.Clear();
				for (nk_size i = 0; i < m.boxes.Size(); ++i)
					if (m.boxes[i].level >= r0 && m.boxes[i].level < r1) {
						idx.PushBack(i);
						e.Add(m.boxes[i]);
					}
				idxS.Clear();
				for (nk_size i = 0; i < m.solids.Size(); ++i)
					if (m.solids[i].level >= r0 && m.solids[i].level < r1) {
						idxS.PushBack(i);
						for (nk_size k = 0; k < m.solids[i].vertices.Size(); ++k)
							e.Add(m.solids[i].vertices[k]);
					}
			}

			// ---------------- (version 3) les solides vus et coupés
			struct NkP2 {
					nk_int64 u = 0, z = 0;
			};

			/// L'enveloppe convexe (chaîne monotone d'Andrew), dans le sens trigonométrique du plan (u, z).
			void ConvexHull(NkVector<NkP2> p, NkVector<NkP2> &h) {
				h.Clear();
				for (nk_size i = 1; i < p.Size(); ++i) {
					const NkP2 x = p[i];
					nk_size j = i;
					while (j > 0 && (p[j - 1].u > x.u || (p[j - 1].u == x.u && p[j - 1].z > x.z))) {
						p[j] = p[j - 1];
						--j;
					}
					p[j] = x;
				}
				nk_size n = 0;
				for (nk_size i = 0; i < p.Size(); ++i)
					if (n == 0 || p[n - 1].u != p[i].u || p[n - 1].z != p[i].z)
						p[n++] = p[i];
				p.Resize(n);
				if (n < 3) {
					h = p;
					return;
				}
				auto turns = [](const NkP2 &o, const NkP2 &a, const NkP2 &b) {
					return static_cast<double>(a.u - o.u) * static_cast<double>(b.z - o.z) -
						   static_cast<double>(a.z - o.z) * static_cast<double>(b.u - o.u);
				};
				for (nk_size i = 0; i < n; ++i) { // le bas
					while (h.Size() >= 2 && turns(h[h.Size() - 2], h[h.Size() - 1], p[i]) <= 0.0)
						h.Resize(h.Size() - 1);
					h.PushBack(p[i]);
				}
				const nk_size bottom = h.Size() + 1;
				for (nk_size i = n - 1; i-- > 0;) { // le haut
					while (h.Size() >= bottom && turns(h[h.Size() - 2], h[h.Size() - 1], p[i]) <= 0.0)
						h.Resize(h.Size() - 1);
					h.PushBack(p[i]);
				}
				h.Resize(h.Size() - 1); // le premier point revient à la fin
			}

			void Project(int face, const NkExtent &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1, nk_int64 &u0,
						 nk_int64 &u1, nk_int64 &nearDepth, nk_int64 &farDepth); // plus bas

			/// Un sommet de solide dans la vue « face » : sa place u et sa profondeur (le Projeter des boîtes, sur une
			/// boîte réduite au point : une seule règle pour les deux, mutation de face comprise).
			void ProjectPoint(int face, const NkExtent &e, const NkPlanVertex3 &s, nk_int64 &u, nk_int64 &p) {
				nk_int64 u1, p1;
				Project(face, e, s.x, s.y, s.x, s.y, u, u1, p, p1);
			}

			/// Le contour d'un solide vu de face (l'enveloppe de ses sommets projetés : il est convexe) et sa
			/// profondeur.
			void ProjectSolid(int face, const NkExtent &e, const NkPlanSolid &s, NkVector<NkP2> &h, nk_int64 &p0,
							  nk_int64 &p1) {
				NkVector<NkP2> pts;
				p0 = p1 = 0;
				for (nk_size k = 0; k < s.vertices.Size(); ++k) {
					NkP2 q;
					nk_int64 p;
					ProjectPoint(face, e, s.vertices[k], q.u, p);
					q.z = s.vertices[k].z;
					pts.PushBack(q);
					p0 = k == 0 || p < p0 ? p : p0;
					p1 = k == 0 || p > p1 ? p : p1;
				}
				ConvexHull(pts, h);
			}

			/// La section d'un solide par le plan de profondeur P : l'enveloppe des points où ses arêtes le traversent.
			void SolidSection(int face, const NkExtent &e, const NkPlanSolid &s, nk_int64 P, NkVector<NkP2> &h) {
				NkVector<NkP2> pts;
				for (nk_size f = 0; f < s.faces.Size(); f += static_cast<nk_size>(s.faces[f]) + 1) {
					const nk_size n = static_cast<nk_size>(s.faces[f]);
					for (nk_size i = 0; i < n; ++i) {
						const NkPlanVertex3 &a = s.vertices[static_cast<nk_size>(s.faces[f + 1 + i])];
						const NkPlanVertex3 &b = s.vertices[static_cast<nk_size>(s.faces[f + 1 + (i + 1) % n])];
						nk_int64 ua, pa, ub, pb;
						ProjectPoint(face, e, a, ua, pa);
						ProjectPoint(face, e, b, ub, pb);
						if (pa == P)
							pts.PushBack(NkP2{ua, a.z});
						if ((pa < P && P < pb) || (pb < P && P < pa)) {
							const double t = static_cast<double>(P - pa) / static_cast<double>(pb - pa);
							pts.PushBack(
								NkP2{NkPlanRound(static_cast<double>(ua) + t * static_cast<double>(ub - ua)),
								   NkPlanRound(static_cast<double>(a.z) + t * static_cast<double>(b.z - a.z))});
						}
					}
				}
				ConvexHull(pts, h);
			}

			/// L'altitude d'un niveau telle que les vues l'écrivent (unités). La mutation
			/// NK_PlanMutation_Elevation_Fixed_Height imite le défaut craint : des étages de 3,00 m supposés, au lieu
			/// des hauteurs du plan.
			nk_int64 LevelZ(const NkPlanBuilding &b, nk_size in) {
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Elevation_Fixed_Height)
					return b.levels[in].z;
				nk_int64 zmin = b.levels[in].z, rank = 0;
				for (nk_size j = 0; j < b.levels.Size(); ++j) {
					zmin = b.levels[j].z < zmin ? b.levels[j].z : zmin;
					rank += b.levels[j].z < b.levels[in].z ? 1 : 0;
				}
				return zmin + rank * 30000;
			}

			// ---------------- les vues. Une façade : 0 regardée depuis -y, 1 depuis +y, 2 depuis +x, 3 depuis -x.
			const char *const kFaceAxis[4] = {"-y", "+y", "+x", "-x"};

			/// Projette le rectangle de plan [x0, x1] x [y0, y1] (demi-unités) sur la vue « face » : [u0, u1] le long
			/// de la vue, « pres » et « loin » ses profondeurs (plus petit : plus proche de qui regarde).
			void Project(int face, const NkExtent &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1, nk_int64 &u0,
						 nk_int64 &u1, nk_int64 &nearDepth, nk_int64 &farDepth) {
				// la mutation NK_PlanMutation_Elevation_Inverted_Face : les vues depuis +y et -x ne sont pas retournées
				// (la gauche de qui regarde devient sa droite)
				const bool inv = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Elevation_Inverted_Face;
				switch (face) {
					case 0:
						u0 = x0 - e.x0, u1 = x1 - e.x0, nearDepth = y0, farDepth = y1;
						break;
					case 1:
						u0 = inv ? x0 - e.x0 : e.x1 - x1, u1 = inv ? x1 - e.x0 : e.x1 - x0, nearDepth = -y1,
						farDepth = -y0;
						break;
					case 2:
						u0 = y0 - e.y0, u1 = y1 - e.y0, nearDepth = -x1, farDepth = -x0;
						break;
					default:
						u0 = inv ? y0 - e.y0 : e.y1 - y1, u1 = inv ? y1 - e.y0 : e.y1 - y0, nearDepth = x0,
						farDepth = x1;
						break;
				}
			}

			nk_int64 ViewLength(int face, const NkExtent &e) {
				return face < 2 ? e.x1 - e.x0 : e.y1 - e.y0;
			}

			/// Le nom d'un côté d'après le nord du terrain, arrondi au quart de tour (sans terrain : +y est le nord).
			const char *SideName(const NkPlanDocument &doc, int face) {
				static const char *const kNames[4] = {"nord", "ouest", "sud", "est"};  // en tournant à gauche depuis +y
				static const int kRank[4] = {2, 0, 3, 1};							   // -y, +y, +x, -x dans ce tour
				nk_int64 q = doc.hasTerrain ? DivRound(doc.terrain.north, 900000) : 0; // dix-millièmes de degré
				q = ((q % 4) + 4) % 4;
				return kNames[static_cast<nk_size>((kRank[face] - static_cast<int>(q) + 4) % 4)];
			}

			/// Le repère d'une vue sur la feuille : « ox » le x de U = 0, « oy » le y du sol fini (Z = 0).
			struct NkFrame {
					nk_int64 ox = 0, oy = 0, scale = 100;

					nk_int64 X(nk_int64 ud) const {
						return ox + DivRound(ud * 10, 2 * scale);
					}

					nk_int64 Z(nk_int64 zd) const {
						return oy - DivRound(zd * 10, 2 * scale);
					}
			};

			/// Un rectangle de vue [u0, u1] x [z0, z1] (demi-unités), rien s'il fait moins de 0,01 mm.
			void ViewRect(NkSheet &f, const NkFrame &r, nk_int64 u0, nk_int64 u1, nk_int64 z0, nk_int64 z1,
						  const char *background, const NkString &extra) {
				const nk_int64 xa = r.X(u0), xb = r.X(u1), ya = r.Z(z1), yb = r.Z(z0);
				if (xb <= xa || yb <= ya)
					return;
				f.RectF(xa, ya, xb - xa, yb - ya, background, extra.CStr());
			}

			/// (version 3) Un polygone de vue (u, z en demi-unités), rien s'il a moins de trois sommets.
			void ViewPoly(NkSheet &f, const NkFrame &r, const NkVector<NkP2> &h, const char *background,
						  const NkString &extra) {
				if (h.Size() < 3)
					return;
				NkVector<nk_int64> xy;
				for (nk_size i = 0; i < h.Size(); ++i) {
					xy.PushBack(r.X(h[i].u));
					xy.PushBack(r.Z(h[i].z));
				}
				f.PolyF(xy, background, extra.CStr());
			}

			/// (version 3) La boîte « témoin » d'un solide, pour les couleurs (genre et objet).
			NkPlanBox Witness(const NkPlanSolid &s) {
				NkPlanBox b;
				b.kind = s.kind;
				b.object = s.object;
				b.level = s.level;
				return b;
			}

			/// (version 3) Un point (pu, pz) est-il strictement dans un polygone convexe trigonométrique ?
			bool InPoly(const NkVector<NkP2> &h, nk_int64 pu, nk_int64 pz) {
				if (h.Size() < 3)
					return false;
				for (nk_size i = 0; i < h.Size(); ++i) {
					const NkP2 &a = h[i], &b = h[(i + 1) % h.Size()];
					if (static_cast<double>(b.u - a.u) * static_cast<double>(pz - a.z) -
							static_cast<double>(b.z - a.z) * static_cast<double>(pu - a.u) <=
						0.0)
						return false;
				}
				return true;
			}

			/// Le tri des indices par clé croissante (insertion : stable, et les vues ont quelques milliers de boîtes).
			void SortBy(NkVector<nk_size> &order, const NkVector<nk_int64> &key) {
				for (nk_size i = 1; i < order.Size(); ++i) {
					const nk_size v = order[i];
					nk_size j = i;
					while (j > 0 && key[order[j - 1]] > key[v]) {
						order[j] = order[j - 1];
						--j;
					}
					order[j] = v;
				}
			}

			bool Opaque(NkPlanBoxKind g) {
				return g != NkPlanBoxKind::NK_PlanBoxKind_Joinery && g != NkPlanBoxKind::NK_PlanBoxKind_Glazing;
			}

			/// La teinte d'un mur vu, d'après son recul « d » sur le plan le plus proche (demi-unités) : plus loin,
			/// plus sombre, pour que les retraits se lisent sans trait.
			const char *WallTone(nk_int64 d) {
				if (d < 10000)
					return "#F4F1EA"; // moins de 0,50 m
				if (d < 40000)
					return "#E8E2D6"; // moins de 2 m
				if (d < 100000)
					return "#DCD5C7"; // moins de 5 m
				return "#D0C8B9";
			}

			/// La couleur d'une boîte vue en élévation.
			const char *ViewColor(const NkPlanModel &m, const NkPlanBox &b, nk_int64 setback) {
				// (version 3) les genres des formes ; les autres comme avant
				if (b.kind == NkPlanBoxKind::NK_PlanBoxKind_Roofing)
					return m.materials[static_cast<nk_size>(b.object)] == "ceramique_tuile" ? "#C9846A" : "#E6E1D6";
				if (b.kind == NkPlanBoxKind::NK_PlanBoxKind_Step)
					return "#D9C3A0";
				if (b.kind == NkPlanBoxKind::NK_PlanBoxKind_Column)
					return "#EFEBE3";
				switch (b.kind) {
					case NkPlanBoxKind::NK_PlanBoxKind_Floor:
					case NkPlanBoxKind::NK_PlanBoxKind_Ceiling:
						return "#BDB6A6";
					case NkPlanBoxKind::NK_PlanBoxKind_Joinery:
						return m.materials[static_cast<nk_size>(b.object)] == "bois_porte" ? "#8A6A4A" : "#3C3C3C";
					case NkPlanBoxKind::NK_PlanBoxKind_Glazing:
						return "#BFD9EE";
					default:
						return WallTone(setback);
				}
			}

			/// La couleur d'une boîte coupée.
			const char *CutColor(NkPlanBoxKind g) {
				switch (g) {
					case NkPlanBoxKind::NK_PlanBoxKind_Floor:
					case NkPlanBoxKind::NK_PlanBoxKind_Ceiling:
						return "#6E6A64";
					case NkPlanBoxKind::NK_PlanBoxKind_Joinery:
						return "#1E1E1E";
					case NkPlanBoxKind::NK_PlanBoxKind_Glazing:
						return "#7FB2D9";
					default:
						return "#2B2B2B";
				}
			}

			NkString Stroke(const char *color) {
				return NkString(" stroke=\"") + color + "\" stroke-width=\"0.08\"";
			}

			/// Une hauteur écrite : « +2,80 », « ±0,00 », « -3,00 ».
			NkString HeightFr(nk_int64 z) {
				if (z == 0)
					return NkString("±0,00");
				return z > 0 ? NkString("+") + Meters(z) : Meters(z);
			}

			/// Le côté d'un mur où se tient une pièce : -1 (du côté des petites coordonnées), +1, 0 (elle n'y touche
			/// pas au droit de « centre »).
			int RoomSide(const NkPlanLevel &n, const NkString &id, NkPlanOrientation s, nk_int64 pos, nk_int64 center) {
				const nk_int32 i = NkPlanRoomIndex(n, id);
				if (i < 0)
					return 0;
				const NkPlanRoom &q = n.rooms[static_cast<nk_size>(i)];
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					const NkPlanRect &r = q.rects[k];
					if (s == NkPlanOrientation::NK_PlanOrientation_H && r.x0 <= center && center <= r.x1) {
						if (r.y1 == pos)
							return -1;
						if (r.y0 == pos)
							return 1;
					}
					if (s == NkPlanOrientation::NK_PlanOrientation_V && r.y0 <= center && center <= r.y1) {
						if (r.x1 == pos)
							return -1;
						if (r.x0 == pos)
							return 1;
					}
				}
				return 0;
			}

			bool Exterior(const NkPlanDocument &doc, const NkPlanLevel &n, const NkString &id) {
				if (id.Empty() || id == "dehors")
					return true;
				const nk_int32 i = NkPlanRoomIndex(n, id);
				return i >= 0 && NkPlanIsOpenType(doc, n.rooms[static_cast<nk_size>(i)].type);
			}

			/// Une ouverture d'une façade : entre une pièce fermée et l'extérieur (dehors ou une pièce ouverte).
			struct NkViewOpening {
					NkString id;			 ///< « <niveau>/<nom> », le nom de la maquette (porte_baie_2, fenetre_3)
					int face = 0;			 ///< le côté d'où on la voit
					nk_int64 x0, y0, x1, y1; ///< son empreinte sur la ligne du mur (demi-unités ; une dimension nulle)
					nk_int64 z0, z1;		 ///< son bas et son haut (demi-unités)
					nk_size level = 0;
			};

			void FacadeOpenings(const NkPlanDocument &doc, const NkPlanBuilding &b, NkVector<NkViewOpening> &O) {
				O.Clear();
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					const nk_int64 zb = 2 * LevelZ(b, in), underSlab = 2 * (n.h - NK_PLAN_SLAB);
					auto place = [&](const NkString &name, const NkString &closed, NkPlanOrientation s, nk_int64 pos,
									 nk_int64 center, nk_int64 width, nk_int64 bottom, nk_int64 top) {
						const int side = RoomSide(n, closed, s, pos, center);
						if (side == 0 || top <= bottom)
							return;
						NkViewOpening o;
						o.id = n.id + "/" + name;
						o.face = s == NkPlanOrientation::NK_PlanOrientation_H ? (side < 0 ? 1 : 0) : (side < 0 ? 2 : 3);
						if (s == NkPlanOrientation::NK_PlanOrientation_H)
							o.x0 = 2 * center - width, o.x1 = 2 * center + width, o.y0 = o.y1 = 2 * pos;
						else
							o.y0 = 2 * center - width, o.y1 = 2 * center + width, o.x0 = o.x1 = 2 * pos;
						o.z0 = zb + bottom;
						o.z1 = zb + (top < underSlab ? top : underSlab);
						o.level = in;
						O.PushBack(o);
					};
					for (nk_size k = 0; k < n.doors.Size(); ++k) {
						const NkPlanDoor &p = n.doors[k];
						const bool ea = Exterior(doc, n, p.a), eb = Exterior(doc, n, p.b);
						if (ea == eb)
							continue; // entre deux pièces fermées (dedans) ou deux extérieurs : sur aucune façade
						place(NkString("porte_") + p.type + "_" + IntText(static_cast<nk_int64>(k + 1)), ea ? p.b : p.a,
							  p.orientation, p.pos, p.center, p.width, 0, 2 * NK_PLAN_DOOR_HEIGHT);
					}
					for (nk_size k = 0; k < n.windows.Size(); ++k) {
						const NkPlanWindow &w = n.windows[k];
						if (Exterior(doc, n, w.room) || !Exterior(doc, n, w.toward))
							continue;
						place(NkString("fenetre_") + IntText(static_cast<nk_int64>(k + 1)), w.room, w.orientation,
							  w.pos, w.center, w.width, 2 * w.sill, 2 * (w.sill + w.height));
					}
				}
			}

			/// Une ouverture est cachée si aucun point de sa grille 3 x 3 n'est vu : chacun tombe sur une boîte posée
			/// DEVANT le nu extérieur de son mur, verre et cadres compris (derrière la fenêtre d'une aile posée devant,
			/// on voit cette fenêtre-là). (Première version : les boîtes opaques seules ; deux fenêtres alignées se
			/// voyaient l'une à travers l'autre.) La mutation NK_PlanMutation_Elevation_Without_Occlusion ne cache
			/// rien.
			bool Hidden(const NkPlanDocument &doc, const NkPlanModel &m, const NkVector<nk_size> &idx, const NkExtent &e,
						const NkViewOpening &o, const NkVector<nk_size> &idxS) {
				if (NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Elevation_Without_Occlusion)
					return false;
				nk_int64 u0, u1, nearDepth, farDepth;
				Project(o.face, e, o.x0, o.y0, o.x1, o.y1, u0, u1, nearDepth, farDepth);
				const nk_int64 threshold =
					nearDepth - doc.exteriorWall; // le nu extérieur (demi-épaisseur ext, en demi-unités)
				// (version 3) les solides posés devant cachent aussi (une colonne, une tour) : leur contour vu, s'ils
				// sont entièrement devant le nu
				NkVector<NkVector<NkP2>> outlines;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					NkVector<NkP2> h;
					nk_int64 p0, p1;
					ProjectSolid(o.face, e, m.solids[idxS[k]], h, p0, p1);
					if (p1 <= threshold) {
						outlines.PushBack(h);
					}
				}
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j) {
						const nk_int64 pu = u0 + (u1 - u0) * (2 * i + 1) / 6,
									   pz = o.z0 + (o.z1 - o.z0) * (2 * j + 1) / 6;
						bool covered = false;
						for (nk_size k = 0; k < idx.Size() && !covered; ++k) {
							const NkPlanBox &b = m.boxes[idx[k]];
							if (!(b.z0 < pz && pz < b.z1)) // (avant : « !Opaque(b.genre) || ... », voir plus haut)
								continue;
							nk_int64 a0, a1, p0, p1;
							Project(o.face, e, b.x0, b.y0, b.x1, b.y1, a0, a1, p0, p1);
							covered = p1 <= threshold && a0 < pu && pu < a1;
						}
						for (nk_size k = 0; k < outlines.Size() && !covered; ++k)
							covered = InPoly(outlines[k], pu, pz);
						if (!covered)
							return false;
					}
				return true;
			}

			/// L'en-tête d'une feuille de vues.
			void Header(NkString &o, const char *what, const NkString &id, nk_int64 scale) {
				o += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420mm\" height=\"297mm\" viewBox=\"0 "
							  "0 420 297\" "
							  "font-family=\"Segoe UI, Arial, sans-serif\" ") +
					 what + "=\"" + id + "\" data-echelle=\"" + IntText(scale) + "\">\n";
				o += "<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/>\n";
			}

			/// L'échelle commune de vues de longueur « lmax » et de hauteur « hmax » (demi-unités, sol et débords
			/// compris) dans des cases de « cw » x « ch ».
			nk_int64 ViewsScale(nk_int64 lmax, nk_int64 hmax, nk_int64 cw, nk_int64 ch) {
				for (nk_int64 e : kScales)
					if (DivRound(lmax * 10, 2 * e) <= cw - kMarginG - kMarginD &&
						DivRound(hmax * 10, 2 * e) <= ch - kMarginH - kMarginB)
						return e;
				return kScales[sizeof(kScales) / sizeof(kScales[0]) - 1];
			}

			/// La terre sous le sol fini, et sa ligne.
			void Floor(NkSheet &f, const NkFrame &r, nk_int64 length, nk_int64 zBottom) {
				ViewRect(f, r, -kGroundOverhang, length + kGroundOverhang, zBottom, 0, "#EFE6D6", NkString());
				f.LineF(r.X(-kGroundOverhang), r.Z(0), r.X(length + kGroundOverhang), r.Z(0), "#5A4A32", "0.5");
			}

			/// Les cotes de niveau à gauche : chaque niveau (data-hauteur, son altitude en mètres) et le sommet.
			void LevelDimensions(NkSheet &f, const NkFrame &r, const NkPlanBuilding &b, nk_int64 vertexD, bool heights) {
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					const nk_int64 z = LevelZ(b, in), y = r.Z(2 * z);
					f.LineF(r.ox - 1200, y, r.ox - 300, y, "#3A3A3A", "0.25",
							(NkString(" data-hauteur=\"") + NkPlanNumberText(z) + "\" data-niveau=\"" + n.id + "\"")
								.CStr());
					f.TextF(r.ox - 1350, y - 90, (n.shortName.Empty() ? n.id : n.shortName) + " " + HeightFr(z), "2",
							"#3A3A3A", "end");
					if (heights)
						f.TextF(r.ox - 450, r.Z(2 * z + n.h), Meters(n.h), "1.8", "#0A4F57", "end");
				}
				const nk_int64 y = r.Z(vertexD);
				f.LineF(r.ox - 1200, y, r.ox - 300, y, "#3A3A3A", "0.25",
						(NkString(" data-sommet=\"") + NkPlanNumberText(vertexD / 2) + "\"").CStr());
				f.TextF(r.ox - 1350, y - 90, NkString("sommet ") + HeightFr(vertexD / 2), "2", "#3A3A3A", "end");
			}

			/// Une façade dans sa case (cx, cy) de cw x ch.
			void Facade(NkSheet &f, const NkPlanDocument &doc, const NkPlanBuilding &b, const NkPlanModel &m,
						const NkVector<nk_size> &idx, const NkExtent &e, const NkVector<NkViewOpening> &O, int face,
						nk_int64 cx, nk_int64 cy, nk_int64 cw, nk_int32 r0, const NkVector<nk_size> &idxS) {
				NkString &o = f.o;
				const nk_int64 length = ViewLength(face, e);
				// (version 3) les solides vus : leur contour et leur profondeur, une fois ; la contre-épreuve
				// « forme_facade_ignoree » les oublie
				const bool withoutSolids =
					NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Facade_Ignored;
				const nk_size count = m.boxes.Size();
				NkVector<NkVector<NkP2>> outlineS;
				NkVector<nk_int64> solidNearDepths;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					NkVector<NkP2> h;
					nk_int64 p0 = 0, p1 = 0;
					if (!withoutSolids)
						ProjectSolid(face, e, m.solids[idxS[k]], h, p0, p1);
					outlineS.PushBack(h);
					solidNearDepths.PushBack(p0);
				}
				NkFrame r;
				r.scale = f.scale;
				r.ox = cx + kMarginG + (cw - kMarginG - kMarginD - DivRound(length * 10, 2 * f.scale)) / 2;
				r.oy = cy + kMarginH + DivRound(e.z1 * 10, 2 * f.scale);
				const char *name = SideName(doc, face);
				o += NkString("<g data-face=\"") + kFaceAxis[face] + "\" data-nom=\"" + name + "\" data-ox=\"" +
					 C(r.ox) + "\" data-oy=\"" + C(r.oy) + "\">\n";
				f.TextF(cx, cy + 450, NkString("Façade ") + name + " (vue depuis " + kFaceAxis[face] + ")", "3",
						"#0A4F57", "start", true);

				// 1. la silhouette : toutes les boîtes opaques, cernées d'un trait que la passe suivante recouvre à
				// moitié ; seul le contour extérieur reste
				o += "<g data-silhouette=\"1\" stroke=\"#1E1E1E\" stroke-width=\"0.5\">\n";
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBox &bt = m.boxes[idx[k]];
					if (!Opaque(bt.kind))
						continue;
					nk_int64 u0, u1, p0, p1;
					Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					ViewRect(f, r, u0, u1, bt.z0, bt.z1, "#1E1E1E", NkString());
				}
				for (nk_size k = 0; k < idxS.Size(); ++k)
					if (Opaque(m.solids[idxS[k]].kind))
						ViewPoly(f, r, outlineS[k], "#1E1E1E", NkString());
				o += "</g>\n";

				// 2. les boîtes, de la plus lointaine à la plus proche ; (version 3) les solides avec elles, rangés
				// après les boîtes dans les clés (indice nb + k)
				NkVector<nk_int64> key, nearDepths;
				key.Resize(m.boxes.Size() + idxS.Size());
				nearDepths.Resize(m.boxes.Size() + idxS.Size());
				nk_int64 nearest = 0;
				bool hasWall = false;
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBox &bt = m.boxes[idx[k]];
					nk_int64 u0, u1, p0, p1;
					Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					nearDepths[idx[k]] = p0;
					key[idx[k]] = -p0;
					// le recul se compte depuis le mur le plus proche (pas depuis une dalle de terrasse posée devant)
					const bool wall = bt.kind == NkPlanBoxKind::NK_PlanBoxKind_Wall ||
									  bt.kind == NkPlanBoxKind::NK_PlanBoxKind_Around_Opening;
					if (wall && (!hasWall || p0 < nearest))
						nearest = p0, hasWall = true;
				}
				NkVector<nk_size> order = idx;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					if (outlineS[k].Size() < 3)
						continue;
					nearDepths[count + k] = solidNearDepths[k];
					key[count + k] = -solidNearDepths[k];
					order.PushBack(count + k);
					const NkPlanBoxKind g = m.solids[idxS[k]].kind;
					if ((g == NkPlanBoxKind::NK_PlanBoxKind_Wall ||
						 g == NkPlanBoxKind::NK_PlanBoxKind_Around_Opening) &&
						(!hasWall || solidNearDepths[k] < nearest))
						nearest = solidNearDepths[k], hasWall = true;
				}
				SortBy(order, key);
				o += "<g data-vue=\"1\">\n";
				for (nk_size k = 0; k < order.Size(); ++k) {
					if (order[k] >= count) { // un solide
						const NkPlanSolid &s = m.solids[idxS[order[k] - count]];
						const char *background = ViewColor(m, Witness(s), nearDepths[order[k]] - nearest);
						ViewPoly(f, r, outlineS[order[k] - count], background,
								 s.kind == NkPlanBoxKind::NK_PlanBoxKind_Glazing
									 ? NkString(" stroke=\"#3B6E99\" stroke-width=\"0.12\"")
									 : Stroke(background));
						continue;
					}
					const NkPlanBox &bt = m.boxes[order[k]];
					nk_int64 u0, u1, p0, p1;
					Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					const char *background = ViewColor(m, bt, nearDepths[order[k]] - nearest);
					ViewRect(f, r, u0, u1, bt.z0, bt.z1, background,
							 bt.kind == NkPlanBoxKind::NK_PlanBoxKind_Glazing
								 ? NkString(" stroke=\"#3B6E99\" stroke-width=\"0.12\"")
								 : Stroke(background));
				}
				o += "</g>\n";

				// 3. la terre, puis les niveaux enterrés en tirets
				const nk_int64 zBottom = (e.z0 < 0 ? e.z0 : 0) - kGroundDepth;
				Floor(f, r, length, zBottom);
				// (r0 : le rang de maquette du premier niveau du bâtiment)
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					if (b.levels[in].z + b.levels[in].h > 0)
						continue;
					bool first = true;
					nk_int64 a0 = 0, a1 = 0, z0 = 0, z1 = 0;
					for (nk_size k = 0; k < idx.Size(); ++k) {
						const NkPlanBox &bt = m.boxes[idx[k]];
						if (bt.level != r0 + static_cast<nk_int32>(in))
							continue;
						nk_int64 u0, u1, p0, p1;
						Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
						a0 = first || u0 < a0 ? u0 : a0;
						a1 = first || u1 > a1 ? u1 : a1;
						z0 = first || bt.z0 < z0 ? bt.z0 : z0;
						z1 = first || bt.z1 > z1 ? bt.z1 : z1;
						first = false;
					}
					if (!first)
						ViewRect(f, r, a0, a1, z0, z1, "none",
								 NkString(" stroke=\"#8A7A62\" stroke-width=\"0.25\" stroke-dasharray=\"1.2,0.8\""));
				}

				// 4. les ouvertures de ce côté, avec leur place exacte (pour le banc) ; une ouverture cachée l'est
				// aussi sur le dessin, puisque ce qui est devant est peint après
				for (nk_size k = 0; k < O.Size(); ++k) {
					const NkViewOpening &w = O[k];
					if (w.face != face)
						continue;
					nk_int64 u0, u1, p0, p1;
					Project(face, e, w.x0, w.y0, w.x1, w.y1, u0, u1, p0, p1);
					const bool hidden = Hidden(doc, m, idx, e, w, idxS);
					ViewRect(f, r, u0, u1, w.z0, w.z1, "none",
							 NkString(" stroke=\"none\" data-ouverture=\"") + w.id + "\" data-u0=\"" + IntText(u0) +
								 "\" data-u1=\"" + IntText(u1) + "\" data-z0=\"" + IntText(w.z0) + "\" data-z1=\"" +
								 IntText(w.z1) + "\"" + (hidden ? " data-cachee=\"1\"" : ""));
				}

				// 5. les cotes de niveau et la longueur
				LevelDimensions(f, r, b, e.z1, false);
				f.TextF(r.X(length / 2), r.Z(zBottom) + 450, Meters(length / 2) + " m", "2", "#3A3A3A", "middle");
				o += "</g>\n";
			}

			/// (version 3) La corde d'une salle sur le plan de coupe : là où le plan traverse son sol (nu intérieur),
			/// en u de la vue. Faux si le plan ne la traverse pas.
			bool HallChord(const NkPlanDocument &doc, const NkPlanShape &s, int face, const NkExtent &e, bool sectionA,
						   nk_int64 plan, nk_int64 &u0, nk_int64 &u1) {
				NkVector<NkPlanPoint> c;
				NkPlanShapeFloor(doc, s, c);
				const nk_int64 L = 2 * plan; // la ligne, en demi-unités
				bool seen = false;
				nk_int64 lo = 0, hi = 0;
				for (nk_size i = 0; i < c.Size(); ++i) {
					const NkPlanPoint &a = c[i], &b = c[(i + 1) % c.Size()];
					const nk_int64 pa = sectionA ? a.x : a.y,
								   pb = sectionA ? b.x : b.y; // de part et d'autre de la ligne ?
					const nk_int64 qa = sectionA ? a.y : a.x, qb = sectionA ? b.y : b.x;
					if ((pa < L && L < pb) || (pb < L && L < pa) || pa == L) {
						const nk_int64 q =
							pa == L ? qa
									: NkPlanRound(static_cast<double>(qa) + static_cast<double>(L - pa) /
																				static_cast<double>(pb - pa) *
																				static_cast<double>(qb - qa));
						lo = !seen || q < lo ? q : lo;
						hi = !seen || q > hi ? q : hi;
						seen = true;
					}
				}
				if (!seen || hi <= lo)
					return false;
				nk_int64 ua, ub, p;
				NkPlanVertex3 A, B;
				A.x = sectionA ? L : lo;
				A.y = sectionA ? lo : L;
				B.x = sectionA ? L : hi;
				B.y = sectionA ? hi : L;
				ProjectPoint(face, e, A, ua, p);
				ProjectPoint(face, e, B, ub, p);
				u0 = ua < ub ? ua : ub;
				u1 = ua < ub ? ub : ua;
				return true;
			}

			/// L'escalier d'une pièce, marche par marche, s'il monte dans le plan de la coupe.
			void Stair(NkSheet &f, const NkFrame &r, const NkPlanLevel &n, const NkPlanRoom &q, nk_int64 ua, nk_int64 ub,
					   nk_int64 zb, bool sectionA) {
				const bool rises = sectionA ? (q.riseDirection == "+y" || q.riseDirection == "-y")
											: (q.riseDirection == "+x" || q.riseDirection == "-x");
				if (!rises || ub <= ua)
					return;
				const bool ascending = q.riseDirection == "+y" || q.riseDirection == "+x";
				// (23/12, soir) la règle est dans NkPlanStraightStairSteps, que la maquette suit aussi ; avant : ici,
				// en clair « (n.h + 1799) / 1800 > 8 ? (n.h + 1799) / 1800 : 8 » (18 cm au plus, 8 au moins)
				const nk_int64 steps = NkPlanStraightStairSteps(n);
				NkString pts;
				auto point = [&](nk_int64 u, nk_int64 z) {
					// Ajoute le point projeté à la liste.
					pts += C(r.X(u)) + "," + C(r.Z(z)) + " ";
				};
				const nk_int64 start = ascending ? ua : ub, directionU = ascending ? 1 : -1;
				point(start, zb);
				for (nk_int64 i = 1; i <= steps; ++i) {
					const nk_int64 z = zb + 2 * n.h * i / steps;
					point(start + directionU * (ub - ua) * (i - 1) / steps, z);
					point(start + directionU * (ub - ua) * i / steps, z);
				}
				f.o += NkString("<polyline data-escalier=\"") + n.id + "/" + q.id + "\" data-marches=\"" +
					   IntText(steps) + "\" points=\"" + pts +
					   "\" fill=\"none\" stroke=\"#3A3A3A\" stroke-width=\"0.3\"/>\n";
			}

			/// Une coupe dans sa case : A (sectionA : le plan x = « plan », vue vers -x) ou B (y = « plan », vue vers
			/// +y).
			void Section(NkSheet &f, const NkPlanDocument &doc, const NkPlanBuilding &b, const NkPlanModel &m,
						 const NkVector<nk_size> &idx, const NkExtent &e, bool sectionA, nk_int64 plan, nk_int64 cx,
						 nk_int64 cy, nk_int64 cw, const NkVector<nk_size> &idxS) {
				NkString &o = f.o;
				const nk_size count = m.boxes.Size();
				const int face = sectionA ? 2 : 0; // même projection que la façade vue depuis +x, ou depuis -y
				const nk_int64 length = ViewLength(face, e);
				const nk_int64 P = sectionA ? -2 * plan : 2 * plan; // le plan, en profondeur de la vue
				NkFrame r;
				r.scale = f.scale;
				r.ox = cx + kMarginG + (cw - kMarginG - kMarginD - DivRound(length * 10, 2 * f.scale)) / 2;
				r.oy = cy + kMarginH + DivRound(e.z1 * 10, 2 * f.scale);
				o += NkString("<g data-coupe=\"") + (sectionA ? "A" : "B") + "\" data-plan=\"" +
					 NkPlanNumberText(plan) + "\" data-ox=\"" + C(r.ox) + "\" data-oy=\"" + C(r.oy) + "\">\n";
				f.TextF(cx, cy + 450,
						NkString(sectionA ? "Coupe A : plan x = " : "Coupe B : plan y = ") + Meters(plan) +
							" m, vue vers " + (sectionA ? "-x (" : "+y (") + SideName(doc, sectionA ? 3 : 1) + ")",
						"3", "#0A4F57", "start", true);
				const nk_int64 zBottom = (e.z0 < 0 ? e.z0 : 0) - kGroundDepth;
				Floor(f, r, length, zBottom);

				// 1. au-delà du plan : en élévation, de la plus lointaine à la plus proche
				NkVector<nk_int64> key;
				key.Resize(m.boxes.Size() + idxS.Size());
				NkVector<nk_size> beyond, cut;
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBox &bt = m.boxes[idx[k]];
					nk_int64 u0, u1, p0, p1;
					Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					if (p1 <= P)
						continue; // entre qui regarde et le plan : enlevé
					key[idx[k]] = -p0;
					if (p0 < P)
						cut.PushBack(idx[k]);
					else
						beyond.PushBack(idx[k]);
				}
				// (version 3) les solides : enlevés, coupés ou au-delà, comme les boîtes ; la contre-épreuve
				// « forme_coupe_ignoree » ne les coupe pas (ils restent en élévation)
				NkVector<NkVector<NkP2>> outlineS;
				NkVector<nk_size> cutS;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					NkVector<NkP2> h;
					nk_int64 p0, p1;
					ProjectSolid(face, e, m.solids[idxS[k]], h, p0, p1);
					outlineS.PushBack(h);
					if (p1 <= P)
						continue;
					key[count + k] = -p0;
					if (p0 < P && NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Section_Ignored)
						cutS.PushBack(k);
					else
						beyond.PushBack(count + k);
				}
				SortBy(beyond, key);
				o += "<g data-vue=\"1\">\n";
				for (nk_size k = 0; k < beyond.Size(); ++k) {
					if (beyond[k] >= count) {
						const NkPlanSolid &s = m.solids[idxS[beyond[k] - count]];
						const char *background = ViewColor(m, Witness(s), -key[beyond[k]] - P);
						ViewPoly(f, r, outlineS[beyond[k] - count], background, Stroke(background));
						continue;
					}
					const NkPlanBox &bt = m.boxes[beyond[k]];
					nk_int64 u0, u1, p0, p1;
					Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					const char *background = ViewColor(m, bt, p0 - P);
					ViewRect(f, r, u0, u1, bt.z0, bt.z1, background, Stroke(background));
				}
				o += "</g>\n";

				// 2. les pièces que le plan traverse, teintées par usage, du sol au-dessous de la dalle
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					const nk_int64 zb = 2 * LevelZ(b, in), zh = zb + 2 * (n.h - NK_PLAN_SLAB);
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &rc = q.rects[k];
							if (sectionA ? !(rc.x0 < plan && plan < rc.x1) : !(rc.y0 < plan && plan < rc.y1))
								continue;
							nk_int64 u0, u1, p0, p1;
							Project(face, e, 2 * rc.x0, 2 * rc.y0, 2 * rc.x1, 2 * rc.y1, u0, u1, p0, p1);
							ViewRect(f, r, u0, u1, zb, zh, UsageOf(q.type).background,
									 NkString(" fill-opacity=\"0.55\" data-piece=\"") + n.id + "/" + q.id +
										 "\" data-u0=\"" + IntText(u0) + "\" data-u1=\"" + IntText(u1) +
										 "\" data-z0=\"" + IntText(zb) + "\" data-z1=\"" + IntText(zh) + "\"");
							if (q.type == "escalier")
								Stair(f, r, n, q, u0, u1, zb, sectionA);
						}
					}
					// (version 3) les salles que le plan traverse : la corde de leur sol (nu intérieur), « data-salle »
					for (nk_size i = 0; i < n.shapes.Size(); ++i) {
						const NkPlanShape &s = n.shapes[i];
						if (s.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall &&
							s.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
							continue;
						nk_int64 u0, u1;
						if (!HallChord(doc, s, face, e, sectionA, plan, u0, u1))
							continue;
						ViewRect(f, r, u0, u1, zb, zh, UsageOf(s.type).background,
								 NkString(" fill-opacity=\"0.55\" data-salle=\"") + n.id + "/" + s.id +
									 "\" data-u0=\"" + IntText(u0) + "\" data-u1=\"" + IntText(u1) + "\" data-z0=\"" +
									 IntText(zb) + "\" data-z1=\"" + IntText(zh) + "\"");
						if (!s.nameHidden && !s.name.Empty() && r.X(u1) - r.X(u0) >= 1200)
							f.TextF(r.X((u0 + u1) / 2), r.Z(zb + n.h) + 70, SingleLine(s.name), "2", "#2B2B2B",
									"middle", false, true);
					}
				}

				// 3. ce que le plan coupe, noirci
				o += "<g data-coupees=\"1\">\n";
				for (nk_size k = 0; k < cut.Size(); ++k) {
					const NkPlanBox &bt = m.boxes[cut[k]];
					nk_int64 u0, u1, p0, p1;
					Project(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					const char *background = CutColor(bt.kind);
					ViewRect(f, r, u0, u1, bt.z0, bt.z1, background, Stroke(background));
				}
				// (version 3) la section de chaque solide coupé, avec le nom de son objet (le banc la mesure contre
				// l'OBJ)
				for (nk_size k = 0; k < cutS.Size(); ++k) {
					const NkPlanSolid &s = m.solids[idxS[cutS[k]]];
					NkVector<NkP2> h;
					SolidSection(face, e, s, P, h);
					const char *background = CutColor(s.kind);
					ViewPoly(f, r, h, background,
							 Stroke(background) + " data-objet=\"" + m.objects[static_cast<nk_size>(s.object)] + "\"");
				}
				o += "</g>\n";

				// 4. les noms des pièces coupées
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					const nk_int64 zb = 2 * LevelZ(b, in);
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						if (q.nameHidden || q.name.Empty())
							continue;
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &rc = q.rects[k];
							if (sectionA ? !(rc.x0 < plan && plan < rc.x1) : !(rc.y0 < plan && plan < rc.y1))
								continue;
							nk_int64 u0, u1, p0, p1;
							Project(face, e, 2 * rc.x0, 2 * rc.y0, 2 * rc.x1, 2 * rc.y1, u0, u1, p0, p1);
							if (r.X(u1) - r.X(u0) >= 1200)
								f.TextF(r.X((u0 + u1) / 2), r.Z(zb + n.h) + 70, SingleLine(q.name), "2", "#2B2B2B",
										"middle", false, true);
							break; // un nom par pièce
						}
					}
				}

				// 5. les cotes de niveau, avec la hauteur de chaque étage
				LevelDimensions(f, r, b, e.z1, true);
				o += "</g>\n";
			}
		} // namespace

		void NkPlanSectionPlanes(const NkPlanDocument &doc, const NkPlanModel &m, nk_size ib, nk_int64 &xA,
								 nk_int64 &yB) {
			const NkPlanBuilding &b = doc.buildings[ib];
			NkVector<nk_size> idx;
			NkExtent e;
			NkVector<nk_size> idxS; // (version 3) les solides du bâtiment
			BoxesOf(doc, m, ib, idx, e, idxS);
			// la cible : le milieu de l'escalier le plus grand ; sans escalier, celui de la plus grande pièce fermée.
			// (Première version, 23/12 : le milieu du bâtiment ; sur la maison inventée il tombait DANS le mur entre
			// les deux logements, et tout le dernier étage sortait noirci.)
			nk_int64 area = 0, areaP = 0, px = (e.x0 + e.x1) / 4, py = (e.y0 + e.y1) / 4;
			xA = px;
			yB = py;
			for (nk_size in = 0; in < b.levels.Size(); ++in)
				for (nk_size i = 0; i < b.levels[in].rooms.Size(); ++i) {
					const NkPlanRoom &q = b.levels[in].rooms[i];
					const bool stair = q.type == "escalier";
					if (!stair && NkPlanIsOpenType(doc, q.type))
						continue;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &rc = q.rects[k];
						const nk_int64 a = (rc.x1 - rc.x0) * (rc.y1 - rc.y0);
						if (stair && a > area) {
							area = a;
							xA = (rc.x0 + rc.x1) / 2;
							yB = (rc.y0 + rc.y1) / 2;
						}
						if (!stair && a > areaP) {
							areaP = a;
							px = (rc.x0 + rc.x1) / 2;
							py = (rc.y0 + rc.y1) / 2;
						}
					}
				}
			// (version 3) les formes comptent aussi : un escalier tournant comme un escalier, une salle comme une pièce
			// (leur aire en unités², arrondie : la comparaison seule compte)
			for (nk_size in = 0; in < b.levels.Size(); ++in)
				for (nk_size i = 0; i < b.levels[in].shapes.Size(); ++i) {
					const NkPlanShape &s = b.levels[in].shapes[i];
					const bool stair = s.kind == NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair;
					const bool hall = s.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
									  s.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall;
					if (!stair && (!hall || NkPlanIsOpenType(doc, s.type)))
						continue;
					NkVector<NkPlanPoint> c;
					nk_int64 a = 0, sx = s.cx, sy = s.cy;
					if (stair)
						a = NkPlanRound(NK_PLAN_PI * static_cast<double>(s.r2) * static_cast<double>(s.r2));
					else {
						NkPlanShapeOutline(s, 0, c);
						a = NkPlanRound(NkPlanAreaHalfUnits(c) * 1e8); // m² -> unités²
						if (s.kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) {
							nk_int64 tx = 0, ty = 0;
							for (nk_size k = 0; k < s.points.Size(); ++k)
								tx += s.points[k].x, ty += s.points[k].y;
							sx = tx / static_cast<nk_int64>(s.points.Size());
							sy = ty / static_cast<nk_int64>(s.points.Size());
						}
					}
					if (stair && a > area) {
						area = a;
						xA = sx;
						yB = sy;
					}
					if (!stair && a > areaP) {
						areaP = a;
						px = sx;
						py = sy;
					}
				}
			if (area == 0)
				xA = px, yB = py;
			// un plan valable ne rase aucune face de boîte et ne court dans aucun mur qui le longe (un mur parallèle au
			// plan, coupé sur sa longueur, noircirait tout un étage) ; on cherche le plus proche par pas de 2,5 cm.
			// (version 3) Il ne passe par aucun sommet de solide : une arête posée dans le plan ne se coupe pas.
			auto valid = [&](nk_int64 c, bool alongX) {
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					const NkPlanSolid &s = m.solids[idxS[k]];
					for (nk_size j = 0; j < s.vertices.Size(); ++j)
						if ((alongX ? s.vertices[j].x : s.vertices[j].y) == 2 * c)
							return false;
				}
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBox &bt = m.boxes[idx[k]];
					const nk_int64 a0 = alongX ? bt.x0 : bt.y0, a1 = alongX ? bt.x1 : bt.y1;
					const nk_int64 long0 = alongX ? bt.y0 : bt.x0, long1 = alongX ? bt.y1 : bt.x1;
					if (a0 == 2 * c || a1 == 2 * c)
						return false;
					const bool wall = bt.kind == NkPlanBoxKind::NK_PlanBoxKind_Wall ||
									  bt.kind == NkPlanBoxKind::NK_PlanBoxKind_Around_Opening ||
									  bt.kind == NkPlanBoxKind::NK_PlanBoxKind_Low_Wall;
					if (wall && a0 < 2 * c && 2 * c < a1 && long1 - long0 > a1 - a0)
						return false;
				}
				return true;
			};
			for (int axis = 0; axis < 2; ++axis) {
				nk_int64 &c = axis == 0 ? xA : yB;
				const nk_int64 start = c;
				for (nk_int64 step = 0; step <= 400; ++step) {
					const nk_int64 trial = start + (step % 2 == 0 ? step / 2 : -(step + 1) / 2) * 250;
					if (valid(trial, axis == 0)) {
						c = trial;
						break;
					}
				}
			}
		}

		NkString NkPlanSvgFacades(const NkPlanDocument &doc, const NkPlanModel &m, nk_size ib, nk_int32 number,
								  nk_int32 total) {
			const NkPlanBuilding &b = doc.buildings[ib];
			NkVector<nk_size> idx;
			NkExtent e;
			NkVector<nk_size> idxS; // (version 3) les solides du bâtiment
			BoxesOf(doc, m, ib, idx, e, idxS);
			static constexpr nk_int64 cw = 19700, ch = 11500; // quatre cases, deux par deux
			NkSheet f;
			const nk_int64 lmax = (e.x1 - e.x0 > e.y1 - e.y0 ? e.x1 - e.x0 : e.y1 - e.y0) + 2 * kGroundOverhang;
			f.scale = ViewsScale(lmax, e.z1 - (e.z0 < 0 ? e.z0 : 0) + kGroundDepth, cw, ch);
			Header(f.o, "data-facades", b.id, f.scale);
			if (!e.empty) {
				NkVector<NkViewOpening> O;
				FacadeOpenings(doc, b, O);
				static const char *const kOrder[4] = {"sud", "nord", "est", "ouest"};
				for (int k = 0; k < 4; ++k)
					for (int face = 0; face < 4; ++face)
						if (NkString(SideName(doc, face)) == kOrder[k])
							Facade(f, doc, b, m, idx, e, O, face, kLeft + (k % 2) * cw, kTop + (k / 2) * ch, cw,
								   FirstRank(doc, ib), idxS);
			}
			FrameAndTitleBlock(f, doc, b.name, b.name + " · les quatre façades, vues de face, à la même échelle",
							   number, total);
			f.o += "</svg>\n";
			return f.o;
		}

		NkString NkPlanSvgSections(const NkPlanDocument &doc, const NkPlanModel &m, nk_size ib, nk_int32 number,
								   nk_int32 total) {
			const NkPlanBuilding &b = doc.buildings[ib];
			NkVector<nk_size> idx;
			NkExtent e;
			NkVector<nk_size> idxS; // (version 3) les solides du bâtiment
			BoxesOf(doc, m, ib, idx, e, idxS);
			static constexpr nk_int64 cw = 39400, ch = 11500; // deux cases, l'une sous l'autre
			NkSheet f;
			const nk_int64 lmax = (e.x1 - e.x0 > e.y1 - e.y0 ? e.x1 - e.x0 : e.y1 - e.y0) + 2 * kGroundOverhang;
			f.scale = ViewsScale(lmax, e.z1 - (e.z0 < 0 ? e.z0 : 0) + kGroundDepth, cw, ch);
			Header(f.o, "data-coupes", b.id, f.scale);
			if (!e.empty) {
				nk_int64 xA = 0, yB = 0;
				NkPlanSectionPlanes(doc, m, ib, xA, yB);
				Section(f, doc, b, m, idx, e, true, xA, kLeft, kTop, cw, idxS);
				Section(f, doc, b, m, idx, e, false, yB, kLeft, kTop + ch, cw, idxS);
			}
			FrameAndTitleBlock(f, doc, b.name, b.name + " · les coupes A et B", number, total);
			f.o += "</svg>\n";
			return f.o;
		}

	} // namespace plan
} // namespace nkentseu
