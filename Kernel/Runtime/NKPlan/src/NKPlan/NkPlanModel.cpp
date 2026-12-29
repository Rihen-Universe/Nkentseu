// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlan/NkPlanModel.cpp — la maquette 3D (voir l'en-tête). Par niveau : une grille faite de tous les bords des
// murs et des ouvertures ; chaque case est un mur plein, un muret ou rien ; une case de mur prise dans une ouverture
// garde seulement ce qui est sous (allège) et au-dessus (linteau). Les cases voisines de même nature sont fusionnées
// en rangées. Aucun flottant.
// =============================================================================
#include "NKPlan/NkPlanModel.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanShapes.h"

namespace nkentseu {
	namespace plan {

		namespace {

			NkString IntegerText(nk_int64 v) {
				char b[32];
				int n = 0;
				const bool neg = v < 0;
				nk_uint64 u = neg ? static_cast<nk_uint64>(-v) : static_cast<nk_uint64>(v);
				do {
					b[n++] = static_cast<char>('0' + static_cast<int>(u % 10u));
					u /= 10u;
				} while (u && n < 30);
				NkString s;
				if (neg)
					s.Append("-");
				while (n > 0) {
					const char c[2] = {b[--n], 0};
					s.Append(c);
				}
				return s;
			}

			/// Une demi-unité (0,05 mm) en mètres, cinq décimales au plus, sans zéro inutile.
			NkString MetersHalfUnits(nk_int64 v) {
				const nk_int64 u = v * 5; // en centièmes de millimètre (1e-5 m)
				const bool neg = u < 0;
				const nk_int64 a = neg ? -u : u;
				NkString s;
				if (neg)
					s.Append("-");
				s.Append(IntegerText(a / 100000));
				nk_int64 f = a % 100000;
				if (f) {
					char d[7] = {'.', '0', '0', '0', '0', '0', 0};
					for (int k = 5; k >= 1; --k) {
						d[k] = static_cast<char>('0' + static_cast<int>(f % 10));
						f /= 10;
					}
					int end = 5;
					while (end > 1 && d[end] == '0')
						d[end--] = 0;
					s.Append(d);
				}
				return s;
			}

			/// (version 3) Un réel à quatre décimales au plus, sans zéro inutile (les normales des faces des solides :
			/// le banc lit les nombres de l'OBJ en demi-unités, cinq décimales au plus, multiples de 0,00005).
			NkString Real4(double v) {
				nk_int64 u =
					v >= 0.0 ? static_cast<nk_int64>(v * 10000.0 + 0.5) : -static_cast<nk_int64>(-v * 10000.0 + 0.5);
				NkString s;
				if (u < 0) {
					s.Append("-");
					u = -u;
				}
				s.Append(IntegerText(u / 10000));
				nk_int64 f = u % 10000;
				if (f) {
					char d[6] = {'.', '0', '0', '0', '0', 0};
					for (int k = 4; k >= 1; --k) {
						d[k] = static_cast<char>('0' + static_cast<int>(f % 10));
						f /= 10;
					}
					int end = 4;
					while (end > 1 && d[end] == '0')
						d[end--] = 0;
					s.Append(d);
				}
				return s;
			}

			NkString Xml(const NkString &t) {
				NkString o;
				for (nk_size i = 0; i < t.Length(); ++i) {
					const char c = t.CStr()[i];
					if (c == '&')
						o.Append("&amp;");
					else if (c == '<')
						o.Append("&lt;");
					else if (c == '>')
						o.Append("&gt;");
					else if (c == '"')
						o.Append("&quot;");
					else {
						const char d[2] = {c, 0};
						o.Append(d);
					}
				}
				return o;
			}

			/// Tri et dédoublonnage (insertion : quelques centaines de bords par niveau).
			void SortUnique(NkVector<nk_int64> &v) {
				for (nk_size i = 1; i < v.Size(); ++i) {
					const nk_int64 x = v[i];
					nk_size j = i;
					while (j > 0 && v[j - 1] > x) {
						v[j] = v[j - 1];
						--j;
					}
					v[j] = x;
				}
				nk_size n = 0;
				for (nk_size i = 0; i < v.Size(); ++i)
					if (n == 0 || v[n - 1] != v[i])
						v[n++] = v[i];
				v.Resize(n);
			}

			nk_int32 Object(NkPlanModel &m, const NkString &name, const char *material) {
				m.objects.PushBack(name);
				m.materials.PushBack(NkString(material));
				return static_cast<nk_int32>(m.objects.Size()) - 1;
			}

			void Box(NkPlanModel &m, nk_int64 x0, nk_int64 y0, nk_int64 z0, nk_int64 x1, nk_int64 y1, nk_int64 z1,
					 NkPlanBoxKind g, nk_int32 object, nk_int32 level) {
				if (x1 <= x0 || y1 <= y0 || z1 <= z0)
					return; // jamais de boîte plate : elle donnerait des faces dégénérées
				NkPlanBox b;
				b.x0 = x0;
				b.y0 = y0;
				b.z0 = z0;
				b.x1 = x1;
				b.y1 = y1;
				b.z1 = z1;
				b.kind = g;
				b.object = object;
				b.level = level;
				m.boxes.PushBack(b);
			}

			/// L'épaisseur du mur PLEIN (muret exclu) le plus épais sur la ligne (sens, pos), entre a et z (unités).
			nk_int64 ThicknessOn(const NkVector<NkPlanDerivedWall> &M, NkPlanOrientation s, nk_int64 pos, nk_int64 a,
								 nk_int64 z) {
				nk_int64 e = 0;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (M[i].kind != NkPlanWallKind::NK_PlanWallKind_Low_Wall && M[i].orientation == s &&
						M[i].pos == pos && M[i].a < z && a < M[i].b && M[i].thickness > e)
						e = M[i].thickness;
				return e;
			}

			/// Les cases de `r` hors de tous les rectangles `obst` (demi-unités), en blocs disjoints : des rangées le
			/// long de x, fusionnées d'une ligne de la grille à la suivante quand elles ont les mêmes bords.
			void Split(const NkPlanRect &r, const NkVector<NkPlanRect> &obst, NkVector<NkPlanRect> &output) {
				output.Clear();
				NkVector<NkPlanRect> O;
				for (nk_size i = 0; i < obst.Size(); ++i)
					if (obst[i].x0 < r.x1 && r.x0 < obst[i].x1 && obst[i].y0 < r.y1 && r.y0 < obst[i].y1)
						O.PushBack(obst[i]);
				NkVector<nk_int64> X, Y;
				X.PushBack(r.x0);
				X.PushBack(r.x1);
				Y.PushBack(r.y0);
				Y.PushBack(r.y1);
				for (nk_size i = 0; i < O.Size(); ++i) {
					if (r.x0 < O[i].x0 && O[i].x0 < r.x1)
						X.PushBack(O[i].x0);
					if (r.x0 < O[i].x1 && O[i].x1 < r.x1)
						X.PushBack(O[i].x1);
					if (r.y0 < O[i].y0 && O[i].y0 < r.y1)
						Y.PushBack(O[i].y0);
					if (r.y0 < O[i].y1 && O[i].y1 < r.y1)
						Y.PushBack(O[i].y1);
				}
				SortUnique(X);
				SortUnique(Y);
				auto add = [&output](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
					for (nk_size k = 0; k < output.Size(); ++k)
						if (output[k].y1 == y0 && output[k].x0 == x0 && output[k].x1 == x1) {
							output[k].y1 = y1;
							return;
						}
					output.PushBack(NkPlanRect{x0, y0, x1, y1});
				};
				for (nk_size j = 0; j + 1 < Y.Size(); ++j) {
					bool freeR = false;
					nk_int64 start = 0;
					for (nk_size i = 0; i + 1 < X.Size(); ++i) {
						bool free = true;
						for (nk_size k = 0; k < O.Size() && free; ++k)
							if (O[k].x0 <= X[i] && X[i + 1] <= O[k].x1 && O[k].y0 <= Y[j] && Y[j + 1] <= O[k].y1)
								free = false;
						if (free != freeR) {
							if (freeR)
								add(start, Y[j], X[i], Y[j + 1]);
							freeR = free;
							start = X[i];
						}
					}
					if (freeR)
						add(start, Y[j], X[X.Size() - 1], Y[j + 1]);
				}
			}

			// ---------------- les matières (23/12) : un nom que le lecteur de NKCraft classe (NkRenduRealiste, Classer
			// : platre_ -> enduit, pierre_, bois_, beton_, ceramique_), sa couleur (Kd) et sa rugosité (Pr), en
			// millièmes
			struct MtlMaterial {
					const char *name;
					int r, g, b, pr;
					int d; ///< l'opacité (« d » du .mtl), en millièmes
			};

			// (23/12, soir, version 3) les tuiles des toits en pente, la pierre des coupoles et des colonnes, le bois
			// des marches
			enum {
				kMatWall,
				kMatLowWall,
				kMatRoof,
				kMatParquet,
				kMatPaving,
				kMatTiling,
				kMatConcreteFloor,
				kMatFrame,
				kMatGlass,
				kMatLeaf,
				kMatTile,
				kMatDome,
				kMatColumn,
				kMatStep
			};

			const MtlMaterial kMaterials[] = {
				{"platre_facade", 720, 660, 560, 900, 1000},   {"pierre_muret", 580, 540, 470, 850, 1000},
				{"beton_toiture", 380, 380, 370, 900, 1000},   {"bois_parquet", 500, 340, 200, 600, 1000},
				{"pierre_dallage", 630, 590, 530, 800, 1000},  {"ceramique_carrelage", 820, 800, 760, 300, 1000},
				{"beton_sol", 550, 550, 530, 850, 1000},	   {"metal_menuiserie", 200, 200, 210, 450, 1000},
				{"verre_vitrage", 800, 880, 900, 50, 300},	   {"bois_porte", 420, 270, 150, 600, 1000},
				{"ceramique_tuile", 640, 320, 210, 750, 1000}, {"pierre_coupole", 830, 810, 770, 700, 1000},
				{"pierre_colonne", 880, 860, 820, 600, 1000},  {"bois_marche", 560, 390, 240, 600, 1000},
			};

			const char *MaterialOf(int k) {
				return NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Single_Material
						   ? kMaterials[kMatWall].name
						   : kMaterials[k].name;
			}

			bool StartsWith(const NkString &s, const char *start) {
				nk_size k = 0;
				while (start[k]) {
					if (k >= s.Length() || s.CStr()[k] != start[k])
						return false;
					++k;
				}
				return true;
			}

			/// Le sol d'une pièce (ou d'une salle de la version 3) : sa « matiere » si le plan la dit, sinon d'après
			/// son type. (Avant le 23/12 au soir : « FloorMaterial(doc, q) » lisait la pièce ; elle passe ses deux
			/// champs.)
			const char *FloorMaterialOf(const NkPlanDocument &doc, const NkString &type, const NkString &material) {
				NkPlanRoom q;
				q.type = type;
				q.material = material;
				const NkString &t = q.material;
				if (StartsWith(t, "pierre") || StartsWith(t, "dallage"))
					return MaterialOf(kMatPaving);
				if (StartsWith(t, "carrel") || StartsWith(t, "ceram") || StartsWith(t, "faience"))
					return MaterialOf(kMatTiling);
				if (StartsWith(t, "bois") || StartsWith(t, "parquet"))
					return MaterialOf(kMatParquet);
				if (StartsWith(t, "beton"))
					return MaterialOf(kMatConcreteFloor);
				if (NkPlanIsOpenType(doc, q.type))
					return MaterialOf(kMatPaving);
				if (q.type == "eau")
					return MaterialOf(kMatTiling);
				if (q.type == "garage" || q.type == "tech" || q.type == "gaine")
					return MaterialOf(kMatConcreteFloor);
				return MaterialOf(kMatParquet);
			}

			/// Des millièmes en « 0.720 ».
			NkString Thousandths(int v) {
				NkString s = IntegerText(v / 1000);
				const char d[5] = {'.', static_cast<char>('0' + (v / 100) % 10), static_cast<char>('0' + (v / 10) % 10),
								   static_cast<char>('0' + v % 10), 0};
				s.Append(d);
				return s;
			}

			struct Opening {
					NkPlanRect r; ///< son empreinte au sol (demi-unités)
					nk_int64 bottom = 0, top = 0;
					NkString name;
					bool pierced = false;
					nk_int32 object = -1;
					NkPlanOrientation orientation =
						NkPlanOrientation::NK_PlanOrientation_V; ///< (23/12) la ligne du mur percé, pour la menuiserie
					nk_int64 pos = 0;
					int kind = 0; ///< 0 fenêtre, 1 porte vitrée (baie, coulissante), 2 porte pleine vers dehors, 3
								  ///< porte intérieure
			};

			const char *FloorMaterial(const NkPlanDocument &doc, const NkPlanRoom &q) {
				return FloorMaterialOf(doc, q.type, q.material);
			}

			// ---------------- (23/12, soir, version 3) LES SOLIDES CONVEXES des formes
			/// Un sommet du solide ; un sommet déjà posé au même point est repris (la pointe d'une coupole, le centre
			/// d'une marche sans noyau) : les faces qui s'y réduisent à moins de trois sommets disparaissent.
			nk_int32 Vertex(NkPlanSolid &s, nk_int64 x, nk_int64 y, nk_int64 z) {
				for (nk_size i = 0; i < s.vertices.Size(); ++i)
					if (s.vertices[i].x == x && s.vertices[i].y == y && s.vertices[i].z == z)
						return static_cast<nk_int32>(i);
				NkPlanVertex3 p;
				p.x = x;
				p.y = y;
				p.z = z;
				s.vertices.PushBack(p);
				return static_cast<nk_int32>(s.vertices.Size()) - 1;
			}

			/// Une face, ses sommets dans l'ordre du tour (un sens ou l'autre : Orienter la tourne vers le dehors).
			void Face(NkPlanSolid &s, const NkVector<nk_int32> &ix) {
				NkVector<nk_int32> v;
				for (nk_size i = 0; i < ix.Size(); ++i)
					if (v.Empty() || v[v.Size() - 1] != ix[i])
						v.PushBack(ix[i]);
				while (v.Size() > 1 && v[v.Size() - 1] == v[0])
					v.Resize(v.Size() - 1);
				if (v.Size() < 3)
					return;
				s.faces.PushBack(static_cast<nk_int32>(v.Size()));
				for (nk_size i = 0; i < v.Size(); ++i)
					s.faces.PushBack(v[i]);
			}

			void Face4(NkPlanSolid &s, nk_int32 a, nk_int32 b, nk_int32 c, nk_int32 d) {
				NkVector<nk_int32> v;
				v.PushBack(a);
				v.PushBack(b);
				v.PushBack(c);
				if (d >= 0)
					v.PushBack(d);
				Face(s, v);
			}

			/// La normale d'une face (méthode de Newell, non normée) et son centre ; « debut » : l'indice de son
			/// compte.
			void FaceNormal(const NkPlanSolid &s, nk_size start, double &nx, double &ny, double &nz, double &cx,
							double &cy, double &cz) {
				const nk_int32 n = s.faces[start];
				nx = ny = nz = cx = cy = cz = 0.0;
				for (nk_int32 i = 0; i < n; ++i) {
					const NkPlanVertex3 &a =
						s.vertices[static_cast<nk_size>(s.faces[start + 1 + static_cast<nk_size>(i)])];
					const NkPlanVertex3 &b =
						s.vertices[static_cast<nk_size>(s.faces[start + 1 + static_cast<nk_size>((i + 1) % n)])];
					nx += static_cast<double>(a.y - b.y) * static_cast<double>(a.z + b.z);
					ny += static_cast<double>(a.z - b.z) * static_cast<double>(a.x + b.x);
					nz += static_cast<double>(a.x - b.x) * static_cast<double>(a.y + b.y);
					cx += static_cast<double>(a.x);
					cy += static_cast<double>(a.y);
					cz += static_cast<double>(a.z);
				}
				cx /= static_cast<double>(n);
				cy /= static_cast<double>(n);
				cz /= static_cast<double>(n);
			}

			/// Tourne chaque face vers le dehors : le solide est convexe, son barycentre est dedans.
			void Orient(NkPlanSolid &s) {
				double gx = 0.0, gy = 0.0, gz = 0.0;
				for (nk_size i = 0; i < s.vertices.Size(); ++i) {
					gx += static_cast<double>(s.vertices[i].x);
					gy += static_cast<double>(s.vertices[i].y);
					gz += static_cast<double>(s.vertices[i].z);
				}
				const double ns = static_cast<double>(s.vertices.Size());
				gx /= ns;
				gy /= ns;
				gz /= ns;
				for (nk_size p = 0; p < s.faces.Size(); p += static_cast<nk_size>(s.faces[p]) + 1) {
					double nx, ny, nz, cx, cy, cz;
					FaceNormal(s, p, nx, ny, nz, cx, cy, cz);
					if (nx * (cx - gx) + ny * (cy - gy) + nz * (cz - gz) < 0.0) {
						const nk_size n = static_cast<nk_size>(s.faces[p]);
						for (nk_size i = 0, j = n - 1; i < j; ++i, --j) {
							const nk_int32 t = s.faces[p + 1 + i];
							s.faces[p + 1 + i] = s.faces[p + 1 + j];
							s.faces[p + 1 + j] = t;
						}
					}
				}
			}

			void Place(NkPlanModel &m, NkPlanSolid &s, NkPlanBoxKind g, nk_int32 object, nk_int32 level) {
				nk_size faces = 0;
				for (nk_size p = 0; p < s.faces.Size(); p += static_cast<nk_size>(s.faces[p]) + 1)
					++faces;
				if (faces < 4)
					return; // un solide plat : rien à poser
				s.kind = g;
				s.object = object;
				s.level = level;
				Orient(s);
				m.solids.PushBack(s);
			}

			/// Un prisme droit : la base (demi-unités, convexe, dans l'ordre du tour), de z0 à z1.
			void Prism(NkPlanModel &m, const NkVector<NkPlanPoint> &base, nk_int64 z0, nk_int64 z1, NkPlanBoxKind g,
					   nk_int32 object, nk_int32 level) {
				if (z1 <= z0 || base.Size() < 3)
					return;
				NkPlanSolid s;
				NkVector<nk_int32> bottom, top;
				for (nk_size i = 0; i < base.Size(); ++i) {
					bottom.PushBack(Vertex(s, base[i].x, base[i].y, z0));
					top.PushBack(Vertex(s, base[i].x, base[i].y, z1));
				}
				Face(s, bottom);
				Face(s, top);
				for (nk_size i = 0; i < base.Size(); ++i) {
					const nk_size j = (i + 1) % base.Size();
					Face4(s, bottom[i], bottom[j], top[j], top[i]);
				}
				Place(m, s, g, object, level);
			}

			NkPlanPoint Polar(double cx2, double cy2, double r, double t) {
				return NkPlanPoint{NkPlanRound(cx2 + r * NkPlanCos(t)), NkPlanRound(cy2 + r * NkPlanSin(t))};
			}

			/// Une cellule de couronne : de r0 à r1 (demi-unités), de l'angle t0 à t1 (radians), de z0 à z1.
			void Cell(NkPlanModel &m, double cx2, double cy2, double r0, double r1, double t0, double t1, nk_int64 z0,
					  nk_int64 z1, NkPlanBoxKind g, nk_int32 object, nk_int32 level) {
				NkVector<NkPlanPoint> b;
				b.PushBack(Polar(cx2, cy2, r0, t0));
				b.PushBack(Polar(cx2, cy2, r1, t0));
				b.PushBack(Polar(cx2, cy2, r1, t1));
				b.PushBack(Polar(cx2, cy2, r0, t1));
				// le centre d'une marche sans noyau : deux sommets confondus
				nk_size n = 0;
				NkVector<NkPlanPoint> u;
				for (nk_size i = 0; i < b.Size(); ++i)
					if (u.Empty() || !(u[u.Size() - 1].x == b[i].x && u[u.Size() - 1].y == b[i].y))
						u.PushBack(b[i]);
				n = u.Size();
				if (n > 1 && u[0].x == u[n - 1].x && u[0].y == u[n - 1].y)
					u.Resize(n - 1);
				Prism(m, u, z0, z1, g, object, level);
			}

			/// Des angles triés et sans doublon (à 1e-9 près).
			void SortAngles(NkVector<double> &t) {
				for (nk_size i = 1; i < t.Size(); ++i) {
					const double x = t[i];
					nk_size j = i;
					while (j > 0 && t[j - 1] > x) {
						t[j] = t[j - 1];
						--j;
					}
					t[j] = x;
				}
				nk_size n = 0;
				for (nk_size i = 0; i < t.Size(); ++i)
					if (n == 0 || t[i] - t[n - 1] > 1e-9)
						t[n++] = t[i];
				t.Resize(n);
			}

			/// Une ouverture courbe, prête à percer : ses bornes (radians, ramenées dans l'étendue du mur), son bas et
			/// son haut (demi-unités au-dessus du sol du niveau), sa sorte (comme Ouverture).
			struct CurvedOpening {
					double t0 = 0.0, t1 = 0.0;
					nk_int64 bottom = 0, top = 0;
					int kind = 0;
					NkString name;
			};

			/// LE MUR COURBE d'une forme (une salle ronde ou un mur en arc), de l'angle « debut » à « fin » : des
			/// cellules de couronne de toute la hauteur d'étage, et, au droit de chaque ouverture, l'allège et le
			/// linteau, puis sa menuiserie (cadre, verre ou vantail) au milieu de l'épaisseur. Les bords des ouvertures
			/// et de leurs cadres sont des angles du découpage : aucune cellule n'est à cheval.
			void CurvedWall(NkPlanModel &m, const NkPlanDocument &doc, const NkPlanLevel &n, const NkPlanShape &f,
							const NkString &prefix, nk_int64 zb, nk_int64 height, double rAxis, double e, double start,
							double end, nk_int32 objectWall, nk_int32 rank) {
				const double cx2 = static_cast<double>(2 * f.cx), cy2 = static_cast<double>(2 * f.cy);
				const bool circle = f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall;
				NkVector<CurvedOpening> O;
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Arc_Without_Opening)
					for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
						const NkPlanCurvedOpening &q = n.curvedOpenings[i];
						if (!(q.shape == f.id))
							continue;
						CurvedOpening o;
						NkPlanOpeningBounds(f, q, o.t0, o.t1);
						const double l = o.t1 - o.t0;
						while (o.t0 < start - 1e-12)
							o.t0 += 2.0 * NK_PLAN_PI;
						while (o.t0 >= end - 1e-12 && circle)
							o.t0 -= 2.0 * NK_PLAN_PI;
						o.t1 = o.t0 + l;
						if (q.door) {
							o.bottom = 0;
							o.top = 2 * (q.height > 0 ? q.height : NK_PLAN_DOOR_HEIGHT);
							const bool glazed = q.type == "baie" || q.type == "coulissante";
							const bool interior = !q.toward.Empty() && !(q.toward == "dehors") && !(q.toward == f.id);
							o.kind = glazed ? 1 : (interior ? 3 : 2);
						} else {
							o.bottom = 2 * q.sill;
							o.top = 2 * (q.sill + q.height);
							o.kind = 0;
						}
						if (o.top > height)
							o.top = height;
						o.name = f.id + "_" + NkString(q.door ? "porte_" : "fenetre_") +
								 IntegerText(static_cast<nk_int64>(O.Size() + 1));
						O.PushBack(o);
						++m.curvedOpenings;
					}
				const double t = 2.0 * static_cast<double>(NK_PLAN_FRAME); // le montant, en demi-unités sur l'axe
				const double dt = t / rAxis;
				NkVector<double> T;
				const nk_int32 ns = NkPlanSegments(end - start);
				for (nk_int32 k = 0; k <= ns; ++k)
					T.PushBack(start + (end - start) * static_cast<double>(k) / static_cast<double>(ns));
				const bool joinery = NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Model_Without_Glazing;
				for (nk_size i = 0; i < O.Size(); ++i) {
					T.PushBack(O[i].t0);
					T.PushBack(O[i].t1);
					if (joinery && O[i].kind != 3 && O[i].t1 - O[i].t0 > 2.0 * dt) {
						T.PushBack(O[i].t0 + dt);
						T.PushBack(O[i].t1 - dt);
					}
				}
				SortAngles(T);
				NkVector<nk_int32> objM, objV,
					objB; // les objets de menuiserie, de verre, de vantail de chaque ouverture
				for (nk_size i = 0; i < O.Size(); ++i) {
					objM.PushBack(-1);
					objV.PushBack(-1);
					objB.PushBack(-1);
				}
				const NkPlanBoxKind gm = NkPlanBoxKind::NK_PlanBoxKind_Joinery;
				for (nk_size k = 0; k + 1 < T.Size(); ++k) {
					const double a = T[k], b = T[k + 1], mi = (a + b) / 2.0;
					nk_size io = O.Size();
					for (nk_size i = 0; i < O.Size(); ++i)
						if (O[i].t0 < mi && mi < O[i].t1)
							io = i;
					if (io == O.Size()) {
						Cell(m, cx2, cy2, rAxis - e, rAxis + e, a, b, zb, zb + height,
							 NkPlanBoxKind::NK_PlanBoxKind_Wall, objectWall, rank);
						continue;
					}
					const CurvedOpening &o = O[io];
					// l'allège et le linteau : des morceaux du mur
					Cell(m, cx2, cy2, rAxis - e, rAxis + e, a, b, zb, zb + o.bottom,
						 NkPlanBoxKind::NK_PlanBoxKind_Around_Opening, objectWall, rank);
					Cell(m, cx2, cy2, rAxis - e, rAxis + e, a, b, zb + o.top, zb + height,
						 NkPlanBoxKind::NK_PlanBoxKind_Around_Opening, objectWall, rank);
					if (!joinery || o.kind == 3 || o.t1 - o.t0 <= 2.0 * dt ||
						o.top - o.bottom <= 2 * static_cast<nk_int64>(t))
						continue;
					const double dC =
						static_cast<double>(NK_PLAN_FRAME_DEPTH) < e ? static_cast<double>(NK_PLAN_FRAME_DEPTH) : e;
					const double dV = static_cast<double>(NK_PLAN_GLASS) < e ? static_cast<double>(NK_PLAN_GLASS) : e;
					const double dB =
						static_cast<double>(NK_PLAN_DOOR_LEAF) < e ? static_cast<double>(NK_PLAN_DOOR_LEAF) : e;
					if (objM[io] < 0)
						objM[io] = Object(m, prefix + "courbe_menuiserie_" + o.name, MaterialOf(kMatFrame));
					const nk_int64 z0 = zb + o.bottom, z1 = zb + o.top, ti = static_cast<nk_int64>(t);
					const bool upright = mi < o.t0 + dt || mi > o.t1 - dt;
					if (upright) {
						Cell(m, cx2, cy2, rAxis - dC, rAxis + dC, a, b, z0, z1, gm, objM[io], rank);
						continue;
					}
					const bool door = o.kind != 0;
					Cell(m, cx2, cy2, rAxis - dC, rAxis + dC, a, b, z1 - ti, z1, gm, objM[io],
						 rank); // la traverse haute
					if (!door)
						Cell(m, cx2, cy2, rAxis - dC, rAxis + dC, a, b, z0, z0 + ti, gm, objM[io], rank); // l'appui
					const nk_int64 v0 = door ? z0 : z0 + ti, v1 = z1 - ti;
					if (o.kind == 2) {
						if (objB[io] < 0)
							objB[io] = Object(m, prefix + "courbe_vantail_" + o.name, MaterialOf(kMatLeaf));
						Cell(m, cx2, cy2, rAxis - dB, rAxis + dB, a, b, v0, v1, gm, objB[io], rank);
					} else {
						if (objV[io] < 0)
							objV[io] = Object(m, prefix + "courbe_vitrage_" + o.name, MaterialOf(kMatGlass));
						Cell(m, cx2, cy2, rAxis - dV, rAxis + dV, a, b, v0, v1, NkPlanBoxKind::NK_PlanBoxKind_Glazing,
							 objV[io], rank);
					}
				}
				(void)doc;
			}

			/// (FORMES-2) LES MURS D'UNE SALLE POLYGONALE, côté par côté, percés de leurs ouvertures (« cote k centre c
			/// ») : chaque côté est découpé, perpendiculairement à son axe, aux bords des ouvertures et de leurs
			/// montants ; les morceaux des bouts gardent les onglets des angles (NkPlanShapeOutline). Au droit d'une
			/// ouverture : l'allège et le linteau, puis la menuiserie au milieu de l'épaisseur, comme CurvedWall (mêmes
			/// objets, mêmes noms, même rang dans la forme). Contre-épreuve « forme_poly_sans_ouverture » : les côtés
			/// restent pleins.
			void PolyWall(NkPlanModel &m, const NkPlanLevel &n, const NkPlanShape &f, const NkString &prefix,
						  nk_int64 zb, nk_int64 height, nk_int64 e, nk_int32 objectWall, nk_int32 rank) {
				struct PolyOpening {
						CurvedOpening
							o; // t0, t1 : les bornes sur l'axe du côté, en demi-unités depuis son premier sommet
						nk_int32 side = 0;
				};

				NkVector<PolyOpening> O;
				nk_int32 rankOpening = 0;
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Opening)
					for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
						const NkPlanCurvedOpening &q = n.curvedOpenings[i];
						if (!(q.shape == f.id) || q.side <= 0)
							continue;
						PolyOpening p;
						p.side = q.side;
						p.o.t0 = 2.0 * static_cast<double>(q.center) - static_cast<double>(q.width);
						p.o.t1 = 2.0 * static_cast<double>(q.center) + static_cast<double>(q.width);
						if (q.door) {
							p.o.bottom = 0;
							p.o.top = 2 * (q.height > 0 ? q.height : NK_PLAN_DOOR_HEIGHT);
							const bool glazed = q.type == "baie" || q.type == "coulissante";
							const bool interior = !q.toward.Empty() && !(q.toward == "dehors") && !(q.toward == f.id);
							p.o.kind = glazed ? 1 : (interior ? 3 : 2);
						} else {
							p.o.bottom = 2 * q.sill;
							p.o.top = 2 * (q.sill + q.height);
							p.o.kind = 0;
						}
						if (p.o.top > height)
							p.o.top = height;
						p.o.name = f.id + "_" + NkString(q.door ? "porte_" : "fenetre_") +
								   IntegerText(static_cast<nk_int64>(++rankOpening));
						O.PushBack(p);
						++m.curvedOpenings;
					}
				NkVector<nk_int32> objM, objV,
					objB; // les objets de menuiserie, de verre, de vantail de chaque ouverture
				for (nk_size i = 0; i < O.Size(); ++i) {
					objM.PushBack(-1);
					objV.PushBack(-1);
					objB.PushBack(-1);
				}
				const double t = 2.0 * static_cast<double>(NK_PLAN_FRAME); // le montant, en demi-unités sur l'axe
				const bool joinery = NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Model_Without_Glazing;
				const NkPlanBoxKind gm = NkPlanBoxKind::NK_PlanBoxKind_Joinery;
				const double ed = static_cast<double>(e);
				const double dC =
					static_cast<double>(NK_PLAN_FRAME_DEPTH) < ed ? static_cast<double>(NK_PLAN_FRAME_DEPTH) : ed;
				const double dV = static_cast<double>(NK_PLAN_GLASS) < ed ? static_cast<double>(NK_PLAN_GLASS) : ed;
				const double dB =
					static_cast<double>(NK_PLAN_DOOR_LEAF) < ed ? static_cast<double>(NK_PLAN_DOOR_LEAF) : ed;
				for (nk_int32 k = 1; k <= static_cast<nk_int32>(f.points.Size()); ++k) {
					NkPlanPolySide c;
					if (!NkPlanPolySideAt(f, k, e, c))
						continue;
					// les coupes, sur l'axe : les bords des ouvertures du côté et de leurs montants
					NkVector<double> S;
					for (nk_size i = 0; i < O.Size(); ++i) {
						if (O[i].side != k)
							continue;
						S.PushBack(O[i].o.t0);
						S.PushBack(O[i].o.t1);
						if (joinery && O[i].o.kind != 3 && O[i].o.t1 - O[i].o.t0 > 2.0 * t) {
							S.PushBack(O[i].o.t0 + t);
							S.PushBack(O[i].o.t1 - t);
						}
					}
					SortAngles(S);
					// la tranche de la coupe s : du nu « d » (vers le dehors) ; les deux bouts sont les onglets
					auto piece = [&](nk_size a, nk_size b, double d0, double d1, nk_int64 z0, nk_int64 z1,
									 NkPlanBoxKind g, nk_int32 ob) {
						// a, b : indices dans la suite « début, S..., fin » ; d0 < d1 : la tranche dans l'épaisseur
						NkVector<NkPlanPoint> q;
						const nk_size end = S.Size() + 1;
						const bool solid = d0 <= -ed && d1 >= ed; // toute l'épaisseur : les bouts prennent les onglets
						if (a == 0 && solid)
							q.PushBack(c.corners[0]);
						else
							q.PushBack(NkPlanSidePoint(c, a == 0 ? c.sMin : S[a - 1], d1));
						if (b == end && solid) {
							q.PushBack(c.corners[1]);
							q.PushBack(c.corners[2]);
						} else {
							q.PushBack(NkPlanSidePoint(c, b == end ? c.sMax : S[b - 1], d1));
							q.PushBack(NkPlanSidePoint(c, b == end ? c.sMax : S[b - 1], d0));
						}
						if (a == 0 && solid)
							q.PushBack(c.corners[3]);
						else
							q.PushBack(NkPlanSidePoint(c, a == 0 ? c.sMin : S[a - 1], d0));
						Prism(m, q, z0, z1, g, ob, rank);
					};
					const nk_size end = S.Size() + 1;
					for (nk_size a = 0; a < end; ++a) {
						const nk_size b = a + 1;
						const double sa = a == 0 ? c.sMin : S[a - 1], sb = b == end ? c.sMax : S[b - 1],
									 mi = (sa + sb) / 2.0;
						nk_size io = O.Size();
						for (nk_size i = 0; i < O.Size(); ++i)
							if (O[i].side == k && O[i].o.t0 < mi && mi < O[i].o.t1)
								io = i;
						if (io == O.Size()) {
							piece(a, b, -ed, ed, zb, zb + height, NkPlanBoxKind::NK_PlanBoxKind_Wall, objectWall);
							continue;
						}
						const CurvedOpening &o = O[io].o;
						// l'allège et le linteau : des morceaux du mur
						piece(a, b, -ed, ed, zb, zb + o.bottom, NkPlanBoxKind::NK_PlanBoxKind_Around_Opening,
							  objectWall);
						piece(a, b, -ed, ed, zb + o.top, zb + height, NkPlanBoxKind::NK_PlanBoxKind_Around_Opening,
							  objectWall);
						if (!joinery || o.kind == 3 || o.t1 - o.t0 <= 2.0 * t ||
							o.top - o.bottom <= 2 * static_cast<nk_int64>(t))
							continue;
						if (objM[io] < 0)
							objM[io] = Object(m, prefix + "courbe_menuiserie_" + o.name, MaterialOf(kMatFrame));
						const nk_int64 z0 = zb + o.bottom, z1 = zb + o.top, ti = static_cast<nk_int64>(t);
						if (mi < o.t0 + t || mi > o.t1 - t) { // un montant
							piece(a, b, -dC, dC, z0, z1, gm, objM[io]);
							continue;
						}
						const bool door = o.kind != 0;
						piece(a, b, -dC, dC, z1 - ti, z1, gm, objM[io]); // la traverse haute
						if (!door)
							piece(a, b, -dC, dC, z0, z0 + ti, gm, objM[io]); // l'appui
						const nk_int64 v0 = door ? z0 : z0 + ti, v1 = z1 - ti;
						if (o.kind == 2) {
							if (objB[io] < 0)
								objB[io] = Object(m, prefix + "courbe_vantail_" + o.name, MaterialOf(kMatLeaf));
							piece(a, b, -dB, dB, v0, v1, gm, objB[io]);
						} else {
							if (objV[io] < 0)
								objV[io] = Object(m, prefix + "courbe_vitrage_" + o.name, MaterialOf(kMatGlass));
							piece(a, b, -dV, dV, v0, v1, NkPlanBoxKind::NK_PlanBoxKind_Glazing, objV[io]);
						}
					}
				}
			}

			/// (FORMES-2) LE MUR D'UNE SALLE SPHÉRIQUE : une demi-sphère creuse posée au sol (zb), de rayon d'axe «
			/// rAxe » et de demi-épaisseur « e » (demi-unités), en cellules entre deux méridiens et deux parallèles
			/// (des troncs de pyramide de sommet le centre, comme la coupole). Les bords des ouvertures et de leurs
			/// cadres sont des méridiens et des parallèles du découpage (le parallèle de la hauteur z passe à z sur
			/// l'axe du mur) ; au droit d'une ouverture : l'allège et le linteau dans le mur, la menuiserie au milieu
			/// de l'épaisseur, comme CurvedWall (mêmes objets, mêmes noms). Contre-épreuve « forme_sphere_aplatie » :
			/// les hauteurs sont divisées par deux.
			void SphereWall(NkPlanModel &m, const NkPlanLevel &n, const NkPlanShape &f, const NkString &prefix,
							nk_int64 zb, double rAxis, double e, nk_int32 objectWall, nk_int32 rank) {
				const double cx2 = static_cast<double>(2 * f.cx), cy2 = static_cast<double>(2 * f.cy);
				const double fill =
					NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Flattened_Sphere ? 0.5 : 1.0;
				const double turn = 2.0 * NK_PLAN_PI;
				// le départ du tour : le bord de la première ouverture, pour qu'aucune ne soit coupée en deux par le
				// tour
				double start = 0.0;
				for (nk_size k = 0; k < n.curvedOpenings.Size(); ++k)
					if (n.curvedOpenings[k].shape == f.id) {
						double t1;
						NkPlanOpeningBounds(f, n.curvedOpenings[k], start, t1);
						break;
					}
				NkVector<CurvedOpening> O;
				for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
					const NkPlanCurvedOpening &q = n.curvedOpenings[i];
					if (!(q.shape == f.id))
						continue;
					CurvedOpening o;
					NkPlanOpeningBounds(f, q, o.t0, o.t1);
					const double l = o.t1 - o.t0;
					while (o.t0 < start - 1e-12)
						o.t0 += turn;
					while (o.t0 >= start + turn - 1e-12)
						o.t0 -= turn;
					o.t1 = o.t0 + l;
					if (q.door) {
						o.bottom = 0;
						o.top = 2 * (q.height > 0 ? q.height : NK_PLAN_DOOR_HEIGHT);
						const bool glazed = q.type == "baie" || q.type == "coulissante";
						const bool interior = !q.toward.Empty() && !(q.toward == "dehors") && !(q.toward == f.id);
						o.kind = glazed ? 1 : (interior ? 3 : 2);
					} else {
						o.bottom = 2 * q.sill;
						o.top = 2 * (q.sill + q.height);
						o.kind = 0;
					}
					o.name = f.id + "_" + NkString(q.door ? "porte_" : "fenetre_") +
							 IntegerText(static_cast<nk_int64>(O.Size() + 1));
					O.PushBack(o);
					++m.curvedOpenings;
				}
				const double t = 2.0 * static_cast<double>(NK_PLAN_FRAME); // le montant, en demi-unités sur l'axe
				const double dt = t / rAxis;
				const bool joinery = NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Model_Without_Glazing;
				auto phi = [&](double z) {
					// Le parallèle qui passe à z sur l'axe.
					return NkPlanAsin(z / rAxis);
				};
				// les méridiens et les parallèles du découpage
				NkVector<double> T, F;
				for (nk_int32 k = 0; k <= NK_PLAN_SEGMENTS_PER_TURN; ++k)
					T.PushBack(start + turn * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN));
				const nk_int32 P = NK_PLAN_SEGMENTS_PER_TURN / 4;
				for (nk_int32 j = 0; j <= P; ++j)
					F.PushBack(j == P ? NK_PLAN_PI / 2.0
									  : NK_PLAN_PI / 2.0 * static_cast<double>(j) / static_cast<double>(P));
				for (nk_size i = 0; i < O.Size(); ++i) {
					T.PushBack(O[i].t0);
					T.PushBack(O[i].t1);
					F.PushBack(phi(static_cast<double>(O[i].bottom)));
					F.PushBack(phi(static_cast<double>(O[i].top)));
					if (joinery && O[i].kind != 3 && O[i].t1 - O[i].t0 > 2.0 * dt) {
						T.PushBack(O[i].t0 + dt);
						T.PushBack(O[i].t1 - dt);
						F.PushBack(phi(static_cast<double>(O[i].top) - t));
						if (O[i].kind == 0)
							F.PushBack(phi(static_cast<double>(O[i].bottom) + t));
					}
				}
				SortAngles(T);
				SortAngles(F);
				auto cell = [&](double r0, double r1, double ta, double tb, double pa, double pb, NkPlanBoxKind g,
								nk_int32 ob) {
					NkPlanSolid s;
					auto point = [&](double r, double th, double ph) {
						return Vertex(s, NkPlanRound(cx2 + r * NkPlanCos(ph) * NkPlanCos(th)),
									  NkPlanRound(cy2 + r * NkPlanCos(ph) * NkPlanSin(th)),
									  zb + NkPlanRound(r * NkPlanSin(ph) * fill));
					};
					const nk_int32 o0 = point(r1, ta, pa), o1 = point(r1, tb, pa), o2 = point(r1, tb, pb),
								   o3 = point(r1, ta, pb);
					const nk_int32 i0 = point(r0, ta, pa), i1 = point(r0, tb, pa), i2 = point(r0, tb, pb),
								   i3 = point(r0, ta, pb);
					Face4(s, o0, o1, o2, o3);
					Face4(s, i0, i1, i2, i3);
					Face4(s, o0, o1, i1, i0);
					Face4(s, o1, o2, i2, i1);
					Face4(s, o2, o3, i3, i2);
					Face4(s, o3, o0, i0, i3);
					Place(m, s, g, ob, rank);
				};
				NkVector<nk_int32> objM, objV,
					objB; // les objets de menuiserie, de verre, de vantail de chaque ouverture
				for (nk_size i = 0; i < O.Size(); ++i) {
					objM.PushBack(-1);
					objV.PushBack(-1);
					objB.PushBack(-1);
				}
				const NkPlanBoxKind gm = NkPlanBoxKind::NK_PlanBoxKind_Joinery;
				const double dC =
					static_cast<double>(NK_PLAN_FRAME_DEPTH) < e ? static_cast<double>(NK_PLAN_FRAME_DEPTH) : e;
				const double dV = static_cast<double>(NK_PLAN_GLASS) < e ? static_cast<double>(NK_PLAN_GLASS) : e;
				const double dB =
					static_cast<double>(NK_PLAN_DOOR_LEAF) < e ? static_cast<double>(NK_PLAN_DOOR_LEAF) : e;
				for (nk_size k = 0; k + 1 < T.Size(); ++k)
					for (nk_size j = 0; j + 1 < F.Size(); ++j) {
						const double ta = T[k], tb = T[k + 1], pa = F[j], pb = F[j + 1], mt = (ta + tb) / 2.0;
						const double mz = rAxis * NkPlanSin((pa + pb) / 2.0); // la hauteur du milieu, sur l'axe
						nk_size io = O.Size();
						for (nk_size i = 0; i < O.Size(); ++i)
							if (O[i].t0 < mt && mt < O[i].t1)
								io = i;
						if (io == O.Size()) {
							cell(rAxis - e, rAxis + e, ta, tb, pa, pb, NkPlanBoxKind::NK_PlanBoxKind_Wall, objectWall);
							continue;
						}
						const CurvedOpening &o = O[io];
						if (mz < static_cast<double>(o.bottom) ||
							mz > static_cast<double>(o.top)) { // l'allège, le linteau
							cell(rAxis - e, rAxis + e, ta, tb, pa, pb, NkPlanBoxKind::NK_PlanBoxKind_Around_Opening,
								 objectWall);
							continue;
						}
						if (!joinery || o.kind == 3 || o.t1 - o.t0 <= 2.0 * dt ||
							static_cast<double>(o.top - o.bottom) <= 2.0 * t)
							continue;
						if (objM[io] < 0)
							objM[io] = Object(m, prefix + "courbe_menuiserie_" + o.name, MaterialOf(kMatFrame));
						if (mt < o.t0 + dt || mt > o.t1 - dt) { // un montant
							cell(rAxis - dC, rAxis + dC, ta, tb, pa, pb, gm, objM[io]);
							continue;
						}
						const bool door = o.kind != 0;
						if (mz > static_cast<double>(o.top) - t ||
							(!door && mz < static_cast<double>(o.bottom) + t)) { // traverse, appui
							cell(rAxis - dC, rAxis + dC, ta, tb, pa, pb, gm, objM[io]);
							continue;
						}
						if (o.kind == 2) {
							if (objB[io] < 0)
								objB[io] = Object(m, prefix + "courbe_vantail_" + o.name, MaterialOf(kMatLeaf));
							cell(rAxis - dB, rAxis + dB, ta, tb, pa, pb, gm, objB[io]);
						} else {
							if (objV[io] < 0)
								objV[io] = Object(m, prefix + "courbe_vitrage_" + o.name, MaterialOf(kMatGlass));
							cell(rAxis - dV, rAxis + dV, ta, tb, pa, pb, NkPlanBoxKind::NK_PlanBoxKind_Glazing,
								 objV[io]);
						}
					}
			}

			/// (FORMES-2) UN BORD LIBRE : un morceau de côté d'une pièce qui donne sur « dehors » à son niveau (aucune
			/// pièce du niveau de l'autre côté). Demi-unités : la ligne (le y d'un côté parallèle à x, sinon le x) et
			/// le morceau [a, b] le long du côté ; la pièce (son rang dans le niveau).
			struct FreeEdge {
					bool alongX = true;
					nk_int64 line = 0, a = 0, b = 0;
					nk_int32 room = -1;
					nk_int64 outside = 1; ///< le sens du dehors sur l'axe perpendiculaire (+1 ou -1)
			};

			/// Les bords libres de la pièce « ip ». Un morceau n'est gardé que si le point pris « retrait + 1 »
			/// demi-unités en dedans n'est dans aucun des rectangles « couverts » (demi-unités), dont les bords
			/// découpent aussi les côtés.
			void FreeEdges(const NkPlanLevel &n, nk_size ip, const NkVector<NkPlanRect> &coveredRects, nk_int64 inset,
						   NkVector<FreeEdge> &output) {
				const NkPlanRoom &q = n.rooms[ip];
				auto inOneRoom = [&n](nk_int64 x2, nk_int64 y2) {
					for (nk_size i = 0; i < n.rooms.Size(); ++i)
						for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
							const NkPlanRect &r = n.rooms[i].rects[k];
							if (2 * r.x0 < x2 && x2 < 2 * r.x1 && 2 * r.y0 < y2 && y2 < 2 * r.y1)
								return true;
						}
					return false;
				};
				auto covered = [&coveredRects](nk_int64 x2, nk_int64 y2) {
					for (nk_size i = 0; i < coveredRects.Size(); ++i) {
						const NkPlanRect &r = coveredRects[i];
						if (r.x0 < x2 && x2 < r.x1 && r.y0 < y2 && y2 < r.y1)
							return true;
					}
					return false;
				};
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					const NkPlanRect R{2 * q.rects[k].x0, 2 * q.rects[k].y0, 2 * q.rects[k].x1, 2 * q.rects[k].y1};
					for (int side = 0; side < 4; ++side) { // 0 sud, 1 nord, 2 ouest, 3 est
						const bool alongX = side < 2;
						const nk_int64 line = side == 0 ? R.y0 : (side == 1 ? R.y1 : (side == 2 ? R.x0 : R.x1));
						const nk_int64 step = side == 0 || side == 2 ? -1 : 1; // vers le dehors
						const nk_int64 a0 = alongX ? R.x0 : R.y0, a1 = alongX ? R.x1 : R.y1;
						NkVector<nk_int64> C;
						C.PushBack(a0);
						C.PushBack(a1);
						auto add = [&](nk_int64 v) {
							if (a0 < v && v < a1)
								C.PushBack(v);
						};
						for (nk_size i = 0; i < n.rooms.Size(); ++i)
							for (nk_size j = 0; j < n.rooms[i].rects.Size(); ++j) {
								const NkPlanRect &r = n.rooms[i].rects[j];
								add(2 * (alongX ? r.x0 : r.y0));
								add(2 * (alongX ? r.x1 : r.y1));
							}
						for (nk_size i = 0; i < coveredRects.Size(); ++i) {
							add(alongX ? coveredRects[i].x0 : coveredRects[i].y0);
							add(alongX ? coveredRects[i].x1 : coveredRects[i].y1);
						}
						SortUnique(C);
						bool open = false;
						FreeEdge current;
						for (nk_size i = 0; i + 1 < C.Size(); ++i) {
							const nk_int64 mi = (C[i] + C[i + 1]) / 2;
							const nk_int64 dx = line + step, di = line - step * (inset + 1);
							const bool free = !inOneRoom(alongX ? mi : dx, alongX ? dx : mi) &&
											  !covered(alongX ? mi : di, alongX ? di : mi);
							if (free && open)
								current.b = C[i + 1];
							else if (free) {
								current.alongX = alongX;
								current.line = line;
								current.a = C[i];
								current.b = C[i + 1];
								current.room = static_cast<nk_int32>(ip);
								current.outside = step;
								open = true;
							} else if (open) {
								output.PushBack(current);
								open = false;
							}
						}
						if (open)
							output.PushBack(current);
					}
				}
			}

			/// Pose des bords libres en boîtes de demi-épaisseur « g » (demi-unités), de z0 à z1, dans l'objet de leur
			/// pièce. Aux angles, le bord parallèle à x prend le coin (prolongé de g) et le bord parallèle à y s'arrête
			/// avant (raccourci de g) : ni trou ni recouvrement, et le volume vaut la longueur des bords × 2 g × la
			/// hauteur. « dedans » (les garde-corps) : la boîte, d'épaisseur t = 2 g, va du bord VERS L'INTÉRIEUR (sa
			/// face extérieure sur le bord : rien ne dépasse le nez de la dalle). À un angle saillant, le bord
			/// parallèle à x garde sa longueur et le bord parallèle à y est raccourci de t ; à un angle rentrant, le
			/// bord parallèle à x est prolongé de t et le bord parallèle à y garde sa longueur. Volume : (longueur - t
			/// × saillants + t × rentrants) × t × hauteur. (Premier essai : les garde-corps sur l'axe du bord, comme
			/// les acrotères ; sur une terrasse sans mur dessous ils dépassaient la dalle de 2,5 cm, que le contrôle
			/// des façades d'un plan réel a relevés.)
			void PlaceEdges(NkPlanModel &m, const NkVector<FreeEdge> &B, nk_int64 g, nk_int64 z0, nk_int64 z1,
							NkPlanBoxKind kind, const NkVector<nk_int32> &objectOf, nk_int32 rank,
							bool inside = false) {
				if (inside) {
					const nk_int64 t = 2 * g;
					// le bord de l'autre sens qui a un bout au point (x, y), ou -1
					auto other = [&B](nk_int64 x, nk_int64 y, bool parallelX) {
						for (nk_size i = 0; i < B.Size(); ++i) {
							if (B[i].alongX != parallelX)
								continue;
							const nk_int64 xa = B[i].alongX ? B[i].a : B[i].line, ya = B[i].alongX ? B[i].line : B[i].a;
							const nk_int64 xb = B[i].alongX ? B[i].b : B[i].line, yb = B[i].alongX ? B[i].line : B[i].b;
							if ((xa == x && ya == y) || (xb == x && yb == y))
								return static_cast<nk_int32>(i);
						}
						return -1;
					};
					for (nk_size i = 0; i < B.Size(); ++i) {
						const FreeEdge &l = B[i];
						const nk_int32 ob = objectOf[static_cast<nk_size>(l.room)];
						if (ob < 0)
							continue;
						const nk_int64 p0 = l.outside > 0 ? l.line - t : l.line,
									   p1 = l.outside > 0 ? l.line : l.line + t; // vers le dedans
						nk_int64 a = l.a, b = l.b;
						for (int end = 0; end < 2; ++end) {
							const nk_int64 e = end == 0 ? l.a : l.b,
										   direction = end == 0 ? 1 : -1; // le sens du bord depuis ce bout
							const nk_int32 k = l.alongX ? other(e, l.line, false) : other(l.line, e, true);
							if (k < 0)
								continue;
							const bool protruding =
								direction ==
								-B[static_cast<nk_size>(k)].outside; // le bord part vers le dedans de l'autre
							if (l.alongX && !protruding)
								(end == 0 ? a : b) -= direction * t;
							else if (!l.alongX && protruding)
								(end == 0 ? a : b) += direction * t;
						}
						if (b <= a)
							continue;
						if (l.alongX)
							Box(m, a, p0, z0, b, p1, z1, kind, ob, rank);
						else
							Box(m, p0, a, z0, p1, b, z1, kind, ob, rank);
					}
					return;
				}
				auto corner = [&B](nk_int64 x, nk_int64 y, bool parallelX) {
					for (nk_size i = 0; i < B.Size(); ++i) {
						if (B[i].alongX != parallelX)
							continue;
						const nk_int64 xa = B[i].alongX ? B[i].a : B[i].line, ya = B[i].alongX ? B[i].line : B[i].a;
						const nk_int64 xb = B[i].alongX ? B[i].b : B[i].line, yb = B[i].alongX ? B[i].line : B[i].b;
						if ((xa == x && ya == y) || (xb == x && yb == y))
							return true;
					}
					return false;
				};
				for (nk_size i = 0; i < B.Size(); ++i) {
					const FreeEdge &l = B[i];
					const nk_int32 ob = objectOf[static_cast<nk_size>(l.room)];
					if (ob < 0)
						continue;
					if (l.alongX) {
						const nk_int64 a = l.a - (corner(l.a, l.line, false) ? g : 0),
									   b = l.b + (corner(l.b, l.line, false) ? g : 0);
						Box(m, a, l.line - g, z0, b, l.line + g, z1, kind, ob, rank);
					} else {
						const nk_int64 a = l.a + (corner(l.line, l.a, true) ? g : 0),
									   b = l.b - (corner(l.line, l.b, true) ? g : 0);
						if (b > a)
							Box(m, l.line - g, a, z0, l.line + g, b, z1, kind, ob, rank);
					}
				}
			}

			/// Un point est-il dans une salle (sur son contour d'axe) ?
			bool InHall(const NkPlanShape &f, nk_int64 x2, nk_int64 y2) {
				NkVector<NkPlanPoint> c;
				NkPlanShapeOutline(f, 0, c);
				if (c.Size() < 3)
					return false;
				for (nk_size i = 0; i < c.Size(); ++i) {
					const NkPlanPoint &a = c[i], &b = c[(i + 1) % c.Size()];
					const double cr = static_cast<double>(b.x - a.x) * static_cast<double>(y2 - a.y) -
									  static_cast<double>(b.y - a.y) * static_cast<double>(x2 - a.x);
					if (cr < 0.0)
						return false; // contour trigonométrique : le dedans est à gauche de chaque côté
				}
				return true;
			}

			/// Le centre d'une salle (demi-unités) : le centre du cercle, la moyenne des sommets d'un polygone.
			NkPlanPoint HallCenter(const NkPlanShape &f) {
				if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall)
					return NkPlanPoint{2 * f.cx, 2 * f.cy};
				nk_int64 sx = 0, sy = 0;
				for (nk_size i = 0; i < f.points.Size(); ++i) {
					sx += 2 * f.points[i].x;
					sy += 2 * f.points[i].y;
				}
				const nk_int64 n = static_cast<nk_int64>(f.points.Size() > 0 ? f.points.Size() : 1);
				return NkPlanPoint{sx / n, sy / n};
			}

			/// La trémie d'un escalier tournant dans le sol du niveau du dessus : les marches dont le dessus monte à
			/// moins de 2,30 m sous le sol d'arrivée (2,10 m d'échappée plus la dalle) sont dégagées, de l'axe au rayon
			/// extérieur. Rend faux si l'escalier n'en demande pas ; sinon ses bornes angulaires (ta < tb) et son rayon
			/// (demi-unités).
			bool Stairwell(const NkPlanShape &s, nk_int64 hStorey, double &ta, double &tb, double &radius) {
				const double direction =
					NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Stair_Direction_Ignored && s.a1 < 0
						? -1.0
						: 1.0;
				const double sweep = NkPlanRadians(s.a1) * direction, start = NkPlanRadians(s.a0);
				nk_int32 k0 = s.steps;
				for (nk_int32 k = 0; k < s.steps; ++k)
					if (static_cast<double>(hStorey) * static_cast<double>(k + 1) / static_cast<double>(s.steps) >
						static_cast<double>(hStorey - 23000)) {
						k0 = k;
						break;
					}
				if (k0 >= s.steps)
					return false;
				const double u = start + sweep * static_cast<double>(k0) / static_cast<double>(s.steps),
							 v = start + sweep;
				ta = u < v ? u : v;
				tb = u < v ? v : u;
				radius = static_cast<double>(2 * s.r2);
				return true;
			}

			/// LES FORMES d'un niveau (version 3), et les marches de ses escaliers droits.
			void Shapes(NkPlanModel &m, const NkPlanDocument &doc, const NkPlanBuilding &bldg, nk_size in,
						const NkVector<NkPlanDerivedWall> &M, const NkString &prefix, nk_int64 zb, nk_int64 underSlab,
						nk_int32 rank) {
				const NkPlanLevel &n = bldg.levels[in];
				const nk_int64 H = 2 * n.h;
				// 1. les marches des escaliers droits, sur la volée du dessin : des blocs pleins posés sur le sol, la
				// k-ième monte à (k + 1) / marches de la hauteur d'étage (première version, avant le 23/12 au soir :
				// aucune marche)
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Steps_Missing)
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						if (!(q.type == "escalier") && !(q.type == "escalier_ext"))
							continue;
						NkPlanRect R;
						bool longY = false, towardPlus = true;
						if (!NkPlanStraightFlight(doc, n, M, q, R, longY, towardPlus))
							continue;
						const nk_int64 nm = NkPlanStraightStairSteps(n);
						const nk_int32 ob = Object(m, prefix + "marches_" + q.id, MaterialOf(kMatStep));
						const nk_int64 lo = 2 * (longY ? R.y0 : R.x0), hi = 2 * (longY ? R.y1 : R.x1), run = hi - lo;
						for (nk_int64 k = 0; k < nm; ++k) {
							const nk_int64 a = towardPlus ? lo + run * k / nm : hi - run * (k + 1) / nm;
							const nk_int64 b = towardPlus ? lo + run * (k + 1) / nm : hi - run * k / nm;
							const nk_int64 z1 = zb + H * (k + 1) / nm;
							if (longY)
								Box(m, 2 * R.x0, a, zb, 2 * R.x1, b, z1, NkPlanBoxKind::NK_PlanBoxKind_Step, ob, rank);
							else
								Box(m, a, 2 * R.y0, zb, b, 2 * R.y1, z1, NkPlanBoxKind::NK_PlanBoxKind_Step, ob, rank);
						}
					}
				// les niveaux posés sur celui-ci, et celui du dessous (les trémies des escaliers tournants)
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanShape &f = n.shapes[i];
					const double cx2 = static_cast<double>(2 * f.cx), cy2 = static_cast<double>(2 * f.cy);
					const NkString nameObject = prefix + "forme_" + f.id;
					switch (f.kind) {
						case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall:
						case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall: {
							const nk_int64 e = NkPlanShapeThickness(doc, f); // la demi-épaisseur, en demi-unités
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatWall));
							if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) {
								// le départ du tour : le bord d'une ouverture, pour qu'aucune ne soit coupée en deux
								// par le tour
								double begin = 0.0;
								for (nk_size k = 0; k < n.curvedOpenings.Size(); ++k)
									if (n.curvedOpenings[k].shape == f.id) {
										double t0, t1;
										NkPlanOpeningBounds(f, n.curvedOpenings[k], t0, t1);
										begin = t0;
										break;
									}
								// (FORMES-2) une salle sphérique : la demi-sphère posée au sol, qui la couvre aussi
								if (f.sphere)
									SphereWall(m, n, f, prefix, zb, static_cast<double>(2 * NkPlanShapeRadius(f)),
											   static_cast<double>(e), om, rank);
								else
									CurvedWall(m, doc, n, f, prefix, zb, H,
											   static_cast<double>(2 * NkPlanShapeRadius(f)), static_cast<double>(e),
											   begin, begin + 2.0 * NK_PLAN_PI, om, rank);
							} else {
								// (FORMES-2) un mur par côté, percé de ses ouvertures : PolyWall. Avant (côtés toujours
								// pleins) : NkVector<NkPlanPoint> dehors, dedans; NkPlanShapeOutline(f, -e, dehors);
								// NkPlanShapeOutline(f, e, dedans);
								// for (nk_size k = 0; k < dehors.Size(); ++k) {
								//	const nk_size j = (k + 1) % dehors.Size();
								//	NkVector<NkPlanPoint> q;
								//	q.PushBack(dehors[k]);
								//	q.PushBack(dehors[j]);
								//	q.PushBack(dedans[j]);
								//	q.PushBack(dedans[k]);
								//	Prisme(m, q, zb, zb + H, NkPlanBoxKind::NK_PlanBoxKind_Wall, om, rang);
								// }
								PolyWall(m, n, f, prefix, zb, H, e, om, rank);
							}
							// le sol (au nu intérieur), percé de la trémie d'un escalier tournant du niveau du dessous
							NkVector<NkPlanPoint> floor;
							NkPlanShapeFloor(doc, f, floor);
							const nk_int32 os =
								Object(m, prefix + "sol_" + f.id, FloorMaterialOf(doc, f.type, f.material));
							double ta = 0.0, tb = 0.0, rt = 0.0;
							bool stairwell = false;
							for (nk_size j = 0; j < bldg.levels.Size() && !stairwell; ++j) {
								const NkPlanLevel &v = bldg.levels[j];
								if (j == in || v.z + v.h != n.z)
									continue;
								for (nk_size k = 0; k < v.shapes.Size() && !stairwell; ++k)
									if (v.shapes[k].kind == NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair &&
										NkPlanActiveMutation() !=
											NkPlanMutation::NK_PlanMutation_Shape_Stairwell_Missing &&
										InHall(f, 2 * v.shapes[k].cx, 2 * v.shapes[k].cy) &&
										Stairwell(v.shapes[k], v.h, ta, tb, rt)) {
										stairwell = true;
										// la trémie est centrée sur l'escalier ; la salle ronde, sur le même centre
										// (sinon pas de trémie)
										if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
											v.shapes[k].cx != f.cx || v.shapes[k].cy != f.cy)
											stairwell = false;
									}
							}
							if (!stairwell)
								Prism(m, floor, zb - 2 * NK_PLAN_SLAB, zb, NkPlanBoxKind::NK_PlanBoxKind_Floor, os,
									  rank);
							else {
								// des secteurs : ceux de la trémie gardent seulement leur part au-delà du rayon de
								// l'escalier
								const double rs = static_cast<double>(2 * NkPlanShapeRadius(f) - e);
								NkVector<double> T;
								for (nk_int32 k = 0; k <= NK_PLAN_SEGMENTS_PER_TURN; ++k)
									T.PushBack(2.0 * NK_PLAN_PI * static_cast<double>(k) /
											   static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN));
								const bool allTheTurn = tb - ta >= 2.0 * NK_PLAN_PI - 1e-9;
								if (!allTheTurn) {
									while (ta < 0.0) {
										ta += 2.0 * NK_PLAN_PI;
										tb += 2.0 * NK_PLAN_PI;
									}
									while (ta >= 2.0 * NK_PLAN_PI) {
										ta -= 2.0 * NK_PLAN_PI;
										tb -= 2.0 * NK_PLAN_PI;
									}
									T.PushBack(ta);
									T.PushBack(tb < 2.0 * NK_PLAN_PI ? tb : tb - 2.0 * NK_PLAN_PI);
								}
								SortAngles(T);
								for (nk_size k = 0; k + 1 < T.Size(); ++k) {
									const double mi = (T[k] + T[k + 1]) / 2.0;
									const bool within = allTheTurn || (mi > ta && mi < tb) ||
														(mi + 2.0 * NK_PLAN_PI > ta && mi + 2.0 * NK_PLAN_PI < tb);
									if (!within)
										Cell(m, cx2, cy2, 0.0, rs, T[k], T[k + 1], zb - 2 * NK_PLAN_SLAB, zb,
											 NkPlanBoxKind::NK_PlanBoxKind_Floor, os, rank);
									else if (rt < rs)
										Cell(m, cx2, cy2, rt, rs, T[k], T[k + 1], zb - 2 * NK_PLAN_SLAB, zb,
											 NkPlanBoxKind::NK_PlanBoxKind_Floor, os, rank);
								}
							}
							// le toit (une dalle), si la salle est fermée et que rien ne se pose sur elle au niveau du
							// dessus (FORMES-2) une salle sphérique n'en a pas : sa demi-sphère la couvre
							if (!NkPlanIsOpenType(doc, f.type) && !f.sphere) {
								const NkPlanPoint c = HallCenter(f);
								bool above = false;
								for (nk_size j = 0; j < bldg.levels.Size() && !above; ++j) {
									const NkPlanLevel &v = bldg.levels[j];
									if (j == in || v.z != n.z + n.h)
										continue;
									for (nk_size k = 0; k < v.shapes.Size() && !above; ++k)
										above = (v.shapes[k].kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall ||
												 v.shapes[k].kind == NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall) &&
												InHall(v.shapes[k], c.x, c.y);
									for (nk_size k = 0; k < v.rooms.Size() && !above; ++k)
										for (nk_size r = 0; r < v.rooms[k].rects.Size(); ++r) {
											const NkPlanRect &a = v.rooms[k].rects[r];
											if (2 * a.x0 < c.x && c.x < 2 * a.x1 && 2 * a.y0 < c.y && c.y < 2 * a.y1)
												above = true;
										}
								}
								if (!above)
									Prism(m, floor, zb + H - 2 * NK_PLAN_SLAB, zb + H,
										  NkPlanBoxKind::NK_PlanBoxKind_Ceiling,
										  Object(m, prefix + "toit_" + f.id, MaterialOf(kMatRoof)), rank);
							}
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall: {
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatWall));
							CurvedWall(m, doc, n, f, prefix, zb, H, static_cast<double>(2 * f.r),
									   static_cast<double>(NkPlanShapeThickness(doc, f)), NkPlanRadians(f.a0),
									   NkPlanRadians(f.a1), om, rank);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Column: {
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatColumn));
							const nk_int64 h = f.height > 0 ? 2 * f.height : underSlab;
							NkVector<NkPlanPoint> base;
							if (NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Square_Column) {
								const nk_int64 r = 2 * f.r;
								base.PushBack(NkPlanPoint{2 * f.cx - r, 2 * f.cy - r});
								base.PushBack(NkPlanPoint{2 * f.cx + r, 2 * f.cy - r});
								base.PushBack(NkPlanPoint{2 * f.cx + r, 2 * f.cy + r});
								base.PushBack(NkPlanPoint{2 * f.cx - r, 2 * f.cy + r});
							} else
								for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k)
									base.PushBack(Polar(cx2, cy2, static_cast<double>(2 * f.r),
														2.0 * NK_PLAN_PI * static_cast<double>(k) /
															static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN)));
							Prism(m, base, zb, zb + h, NkPlanBoxKind::NK_PlanBoxKind_Column, om, rank);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Dome: {
							// une demi-sphère creuse posée sur le haut du niveau : des cellules entre deux méridiens et
							// deux parallèles, chacune un tronc de pyramide de sommet le centre (convexe)
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatDome));
							const double R = static_cast<double>(2 * f.r),
										 ri = R - static_cast<double>(2 * NkPlanShapeThickness(doc, f));
							const double fill =
								NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Flattened_Dome ? 0.5
																											   : 1.0;
							const nk_int32 P =
								NK_PLAN_SEGMENTS_PER_TURN / 4; // parallèles : le même pas que les méridiens
							const nk_int64 z0 = zb + H;
							auto point = [&](NkPlanSolid &s, double r, double th, double ph) {
								return Vertex(s, NkPlanRound(cx2 + r * NkPlanCos(ph) * NkPlanCos(th)),
											  NkPlanRound(cy2 + r * NkPlanCos(ph) * NkPlanSin(th)),
											  z0 + NkPlanRound(r * NkPlanSin(ph) * fill));
							};
							for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k)
								for (nk_int32 j = 0; j < P; ++j) {
									const double t0 = 2.0 * NK_PLAN_PI * static_cast<double>(k) /
													  static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN);
									const double t1 = 2.0 * NK_PLAN_PI * static_cast<double>(k + 1) /
													  static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN);
									const double p0 =
										NK_PLAN_PI / 2.0 * static_cast<double>(j) / static_cast<double>(P);
									const double p1 = j + 1 == P ? NK_PLAN_PI / 2.0
																 : NK_PLAN_PI / 2.0 * static_cast<double>(j + 1) /
																	   static_cast<double>(P);
									NkPlanSolid s;
									const nk_int32 o0 = point(s, R, t0, p0), o1 = point(s, R, t1, p0),
												   o2 = point(s, R, t1, p1), o3 = point(s, R, t0, p1);
									const nk_int32 i0 = point(s, ri, t0, p0), i1 = point(s, ri, t1, p0),
												   i2 = point(s, ri, t1, p1), i3 = point(s, ri, t0, p1);
									Face4(s, o0, o1, o2, o3);
									Face4(s, i0, i1, i2, i3);
									Face4(s, o0, o1, i1, i0);
									Face4(s, o1, o2, i2, i1);
									Face4(s, o2, o3, i3, i2);
									Face4(s, o3, o0, i0, i3);
									Place(m, s, NkPlanBoxKind::NK_PlanBoxKind_Roofing, om, rank);
								}
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: {
							// (FORMES-2) LA VOÛTE EN BERCEAU : un demi-cylindre creux d'axe parallèle au « faitage »,
							// posé sur le haut des murs (z0) ; son extrados naît sur le NU EXTÉRIEUR des murs longs
							// (rayon extérieur = la demi-portée hors tout), son intrados « ep » plus bas (0,20 m par
							// défaut). Elle se prolonge au-delà des murs de bout du débord (au moins la demi-épaisseur
							// des murs). Deux TYMPANS maçonnés (matière des murs, objet « pignon_<id> ») ferment les
							// bouts : des demi-disques de rayon l'intrados, sur l'épaisseur du mur de chaque bout.
							// Contre-épreuves : « forme_voute_aplatie » (hauteurs divisées par deux), «
							// forme_voute_sans_tympan ».
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatDome));
							const nk_int64 eM = doc.exteriorWall, z0 = zb + H;
							const bool alongX =
								f.ridge == NkPlanOrientation::NK_PlanOrientation_H; // l'axe de la voûte, parallèle à x
							const nk_int64 A0 = (alongX ? 2 * f.rect.y0 : 2 * f.rect.x0) - eM,
										   A1 = (alongX ? 2 * f.rect.y1 : 2 * f.rect.x1) + eM;
							const nk_int64 extends = 2 * f.overhang > eM ? 2 * f.overhang : eM;
							const nk_int64 B0 = (alongX ? 2 * f.rect.x0 : 2 * f.rect.y0) - extends,
										   B1 = (alongX ? 2 * f.rect.x1 : 2 * f.rect.y1) + extends;
							const double ro = static_cast<double>(A1 - A0) / 2.0,
										 am = static_cast<double>(A0 + A1) / 2.0;
							const double ri =
								ro - static_cast<double>(2 * (f.thickness > 0 ? f.thickness : NK_PLAN_SLAB));
							const double fill =
								NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Flattened_Vault ? 0.5
																												: 1.0;
							const nk_int32 nh = NkPlanSegments(NK_PLAN_PI);
							// le point à l'abscisse « b » de l'axe, au rayon r, à l'angle ph (0 : côté A1, pi : côté
							// A0)
							auto point = [&](NkPlanSolid &s, nk_int64 b, double r, double ph) {
								const nk_int64 a = NkPlanRound(am + r * NkPlanCos(ph)),
											   z = z0 + NkPlanRound(r * NkPlanSin(ph) * fill);
								return alongX ? Vertex(s, b, a, z) : Vertex(s, a, b, z);
							};
							for (nk_int32 k = 0; k < nh; ++k) {
								const double pa = NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(nh);
								const double pb =
									k + 1 == nh ? NK_PLAN_PI
												: NK_PLAN_PI * static_cast<double>(k + 1) / static_cast<double>(nh);
								NkPlanSolid s;
								const nk_int32 o0 = point(s, B0, ro, pa), o1 = point(s, B0, ro, pb),
											   i1 = point(s, B0, ri, pb), i0 = point(s, B0, ri, pa);
								const nk_int32 p0 = point(s, B1, ro, pa), p1 = point(s, B1, ro, pb),
											   j1 = point(s, B1, ri, pb), j0 = point(s, B1, ri, pa);
								Face4(s, o0, o1, i1, i0);
								Face4(s, p0, p1, j1, j0);
								Face4(s, o0, o1, p1, p0);
								Face4(s, i0, i1, j1, j0);
								Face4(s, o0, i0, j0, p0);
								Face4(s, o1, i1, j1, p1);
								Place(m, s, NkPlanBoxKind::NK_PlanBoxKind_Roofing, om, rank);
							}
							if (NkPlanActiveMutation() !=
								NkPlanMutation::NK_PlanMutation_Shape_Vault_Without_Tympanum) {
								const nk_int32 og = Object(m, prefix + "pignon_" + f.id, MaterialOf(kMatWall));
								for (int end = 0; end < 2; ++end) {
									const nk_int64 line = alongX ? 2 * (end == 0 ? f.rect.x0 : f.rect.x1)
																 : 2 * (end == 0 ? f.rect.y0 : f.rect.y1);
									NkPlanSolid g;
									NkVector<nk_int32> faceA, faceB;
									for (nk_int32 k = 0; k <= nh; ++k) {
										const double ph =
											k == nh ? NK_PLAN_PI
													: NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(nh);
										faceA.PushBack(point(g, line - eM, ri, ph));
										faceB.PushBack(point(g, line + eM, ri, ph));
									}
									Face(g, faceA);
									Face(g, faceB);
									for (nk_int32 k = 0; k <= nh; ++k) {
										const nk_size a = static_cast<nk_size>(k),
													  b = static_cast<nk_size>(k == nh ? 0 : k + 1);
										Face4(g, faceA[a], faceA[b], faceB[b],
											  faceB[a]); // le dernier : le diamètre, sur le haut du mur
									}
									Place(m, g, NkPlanBoxKind::NK_PlanBoxKind_Wall, og, rank);
								}
							}
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
						case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof: {
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatTile));
							const nk_int64 X0 = 2 * (f.rect.x0 - f.overhang), Y0 = 2 * (f.rect.y0 - f.overhang);
							const nk_int64 X1 = 2 * (f.rect.x1 + f.overhang), Y1 = 2 * (f.rect.y1 + f.overhang);
							const nk_int64 L = X1 - X0, W = Y1 - Y0, z0 = zb + H;
							const double tg = NkPlanSin(NkPlanRadians(f.pitch)) / NkPlanCos(NkPlanRadians(f.pitch));
							bool four = f.kind == NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof;
							// le faîtage : parallèle à x (le long de L) ou à y ; un toit à quatre pans le met le long
							// du grand côté
							bool alongX = four ? L >= W : f.ridge == NkPlanOrientation::NK_PlanOrientation_H;
							if (four &&
								NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Hip_Roof_As_Gable)
								four = false;
							const nk_int64 span = alongX ? W : L; // la largeur que les pans franchissent
							nk_int64 hf = NkPlanRound(static_cast<double>(span) / 2.0 * tg);
							if (NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Roof_Pitch_Ignored)
								hf = 2 * NK_PLAN_UNITS_PER_METER;
							const nk_int64 setback =
								four ? span / 2 : 0; // les croupes : le faîtage recule d'une demi-portée
							if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Roof_Solid) {
								// (FORMES-2) LE TOIT EN COQUE : chaque pan est une dalle d'épaisseur « ep » (0,20 m par
								// défaut), son DESSOUS passe à z0 sur le NU EXTÉRIEUR du mur (le rectangle du toit
								// élargi de la demi-épaisseur des murs extérieurs) et monte de la pente vers le faîtage
								// ; au-delà du mur, le débord descend sous z0. Les pans ont le même dessin en plan
								// qu'avant (croupes à 45 degrés depuis les coins du débord). Un toit à deux pans ferme
								// ses bouts par deux PIGNONS maçonnés (la matière des murs), du haut du mur au-dessous
								// des pans. Le comble reste vide. (Première version, gardée sous la contre-épreuve «
								// forme_toit_plein » : un volume plein posé à z0, sans pignon.)
								const nk_int64 eM =
									doc.exteriorWall; // la demi-épaisseur des murs extérieurs, en demi-unités
								const nk_int64 Xb0 = 2 * f.rect.x0 - eM, Xb1 = 2 * f.rect.x1 + eM,
											   Yb0 = 2 * f.rect.y0 - eM, Yb1 = 2 * f.rect.y1 + eM;
								const double halfSpan = static_cast<double>(alongX ? Yb1 - Yb0 : Xb1 - Xb0) / 2.0;
								const double tgE =
									NkPlanActiveMutation() ==
												NkPlanMutation::NK_PlanMutation_Shape_Roof_Pitch_Ignored &&
											halfSpan > 0.0
										? static_cast<double>(2 * NK_PLAN_UNITS_PER_METER) / halfSpan
										: tg;
								const nk_int64 dz = NkPlanRound(
									static_cast<double>(2 * (f.thickness > 0 ? f.thickness : NK_PLAN_SLAB)) /
									NkPlanCos(NkPlanRadians(f.pitch)));
								const nk_int64 ym = (Y0 + Y1) / 2, xm = (X0 + X1) / 2;
								// le dessous d'un pan au point q : 0 sud (monte avec y), 1 nord, 2 est, 3 ouest (monte
								// avec x)
								auto below = [&](const NkPlanPoint &q, int side) {
									const nk_int64 d = side == 0   ? q.y - Yb0
													   : side == 1 ? Yb1 - q.y
													   : side == 2 ? Xb1 - q.x
																   : q.x - Xb0;
									return z0 + NkPlanRound(static_cast<double>(d) * tgE);
								};
								auto slope = [&](NkPlanPoint a, NkPlanPoint b, NkPlanPoint c, NkPlanPoint d,
												 bool fourVertices, int side) {
									NkPlanSolid p;
									const NkPlanPoint q[4] = {a, b, c, d};
									NkVector<nk_int32> bottom, top;
									for (int i = 0; i < (fourVertices ? 4 : 3); ++i) {
										const nk_int64 z = below(q[i], side);
										bottom.PushBack(Vertex(p, q[i].x, q[i].y, z));
										top.PushBack(Vertex(p, q[i].x, q[i].y, z + dz));
									}
									Face(p, bottom);
									Face(p, top);
									for (nk_size i = 0; i < bottom.Size(); ++i) {
										const nk_size j = (i + 1) % bottom.Size();
										Face4(p, bottom[i], bottom[j], top[j], top[i]);
									}
									Place(m, p, NkPlanBoxKind::NK_PlanBoxKind_Roofing, om, rank);
								};
								const NkPlanPoint c0{X0, Y0}, c1{X1, Y0}, c2{X1, Y1}, c3{X0, Y1};
								if (alongX) {
									const NkPlanPoint rA{X0 + setback, ym}, rB{X1 - setback, ym};
									slope(c0, c1, rB, rA, true, 0); // le pan sud
									slope(c2, c3, rA, rB, true, 1); // le pan nord
									if (four) {
										slope(c1, c2, rB, rB, false, 2); // la croupe est
										slope(c3, c0, rA, rA, false, 3); // la croupe ouest
									}
								} else {
									const NkPlanPoint rA{xm, Y0 + setback}, rB{xm, Y1 - setback};
									slope(c1, c2, rB, rA, true, 2); // le pan est
									slope(c3, c0, rA, rB, true, 3); // le pan ouest
									if (four) {
										slope(c0, c1, rA, rA, false, 0); // la croupe sud
										slope(c2, c3, rB, rB, false, 1); // la croupe nord
									}
								}
								if (!four) {
									// les pignons : sur l'épaisseur du mur de chaque bout, du haut du mur (z0)
									// au-dessous des pans
									const nk_int32 og =
										Object(m, prefix + "pignon_" + f.id,
											   MaterialOf(NkPlanActiveMutation() ==
																  NkPlanMutation::NK_PlanMutation_Shape_Tiled_Gable
															  ? kMatTile
															  : kMatWall));
									for (int end = 0; end < 2; ++end) {
										const nk_int64 line = alongX ? 2 * (end == 0 ? f.rect.x0 : f.rect.x1)
																	 : 2 * (end == 0 ? f.rect.y0 : f.rect.y1);
										NkPlanSolid g;
										nk_int32 v[6];
										for (int c = 0; c < 2; ++c) {
											const nk_int64 t = line + (c == 0 ? -eM : eM);
											if (alongX) {
												v[3 * c] = Vertex(g, t, Yb0, z0);
												v[3 * c + 1] = Vertex(g, t, Yb1, z0);
												v[3 * c + 2] = Vertex(g, t, ym, below(NkPlanPoint{t, ym}, 0));
											} else {
												v[3 * c] = Vertex(g, Xb0, t, z0);
												v[3 * c + 1] = Vertex(g, Xb1, t, z0);
												v[3 * c + 2] = Vertex(g, xm, t, below(NkPlanPoint{xm, t}, 3));
											}
										}
										Face4(g, v[0], v[1], v[2], -1);
										Face4(g, v[3], v[4], v[5], -1);
										Face4(g, v[0], v[1], v[4], v[3]);
										Face4(g, v[1], v[2], v[5], v[4]);
										Face4(g, v[2], v[0], v[3], v[5]);
										Place(m, g, NkPlanBoxKind::NK_PlanBoxKind_Wall, og, rank);
									}
								}
								(void)hf;
								break;
							}
							NkPlanSolid s;
							const nk_int32 b0 = Vertex(s, X0, Y0, z0), b1 = Vertex(s, X1, Y0, z0),
										   b2 = Vertex(s, X1, Y1, z0), b3 = Vertex(s, X0, Y1, z0);
							nk_int32 rA, rB;
							if (alongX) {
								const nk_int64 ym = (Y0 + Y1) / 2;
								rA = Vertex(s, X0 + setback, ym, z0 + hf);
								rB = Vertex(s, X1 - setback, ym, z0 + hf);
								Face4(s, b0, b1, b2, b3);
								Face4(s, b0, b1, rB, rA); // le pan sud
								Face4(s, b1, b2, rB, -1); // le pignon ou la croupe est
								Face4(s, b2, b3, rA, rB); // le pan nord
								Face4(s, b3, b0, rA, -1); // ouest
							} else {
								const nk_int64 xm = (X0 + X1) / 2;
								rA = Vertex(s, xm, Y0 + setback, z0 + hf);
								rB = Vertex(s, xm, Y1 - setback, z0 + hf);
								Face4(s, b0, b1, b2, b3);
								Face4(s, b0, b1, rA, -1); // sud
								Face4(s, b1, b2, rB, rA); // le pan est
								Face4(s, b2, b3, rB, -1); // nord
								Face4(s, b3, b0, rA, rB); // le pan ouest
							}
							Place(m, s, NkPlanBoxKind::NK_PlanBoxKind_Roofing, om, rank);
							break;
						}
						case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair: {
							// des marches en secteur de couronne, de la k-ième fraction de la hauteur à la suivante,
							// autour d'un noyau plein (si le rayon intérieur n'est pas nul)
							const nk_int32 om = Object(m, nameObject, MaterialOf(kMatStep));
							const double direction =
								NkPlanActiveMutation() ==
											NkPlanMutation::NK_PlanMutation_Shape_Stair_Direction_Ignored &&
										f.a1 < 0
									? -1.0
									: 1.0;
							const double sweep = NkPlanRadians(f.a1) * direction, startAngle = NkPlanRadians(f.a0);
							const double r0 = static_cast<double>(2 * f.r), r1 = static_cast<double>(2 * f.r2);
							for (nk_int32 k = 0; k < f.steps; ++k) {
								const double u =
									startAngle + sweep * static_cast<double>(k) / static_cast<double>(f.steps);
								const double v =
									startAngle + sweep * static_cast<double>(k + 1) / static_cast<double>(f.steps);
								const nk_int64 z0 = zb + H * k / f.steps, z1 = zb + H * (k + 1) / f.steps;
								const nk_int32 ns = NkPlanSegments(v - u);
								for (nk_int32 j = 0; j < ns; ++j) {
									const double a = u + (v - u) * static_cast<double>(j) / static_cast<double>(ns);
									const double b = u + (v - u) * static_cast<double>(j + 1) / static_cast<double>(ns);
									Cell(m, cx2, cy2, r0, r1, a < b ? a : b, a < b ? b : a, z0, z1,
										 NkPlanBoxKind::NK_PlanBoxKind_Step, om, rank);
								}
							}
							if (f.r > 0) {
								NkVector<NkPlanPoint> base;
								for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_PER_TURN; ++k)
									base.PushBack(Polar(cx2, cy2, r0,
														2.0 * NK_PLAN_PI * static_cast<double>(k) /
															static_cast<double>(NK_PLAN_SEGMENTS_PER_TURN)));
								Prism(m, base, zb, zb + H, NkPlanBoxKind::NK_PlanBoxKind_Column,
									  Object(m, prefix + "noyau_" + f.id, MaterialOf(kMatFrame)), rank);
							}
							break;
						}
					}
				}
			}

		} // namespace

		void NkPlanBuildModel(const NkPlanDocument &doc, NkPlanModel &m) {
			m = NkPlanModel();
			const bool solid = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Openings_Filled;
			nk_int32 rank = -1;
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib) {
				const NkPlanBuilding &bldg = doc.buildings[ib];
				for (nk_size in = 0; in < bldg.levels.Size(); ++in) {
					const NkPlanLevel &n = bldg.levels[in];
					++rank;
					const NkString prefix = bldg.id + "_" + n.id + "_";
					const nk_int64 zb = 2 * n.z;
					// (23/12, après le premier rendu dans NKCraft) les murs EXTÉRIEURS montent sur toute la hauteur
					// d'étage : ils traversent la tranche de la dalle et la façade est d'un seul plan. Les cloisons
					// s'arrêtent sous la dalle, qui passe dessus. Première version : tous les murs à « 2 * n.h - 2 *
					// NK_PLAN_SLAB », et la dalle ne couvrait que la pièce, jusqu'à l'axe du mur : une rainure de 0,10
					// × 0,20 m tout autour de chaque plancher, vue en bandes sur le rendu.
					nk_int64 underSlab =
						2 * n.h - 2 * NK_PLAN_SLAB; // le haut des cloisons, des ouvertures et des murets
					if (underSlab <= 0)
						underSlab = 2 * n.h;
					const nk_int64 hm = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Groove
											? underSlab
											: 2 * n.h; // murs ext.
					const nk_int64 hLowWall =
						2 * NK_PLAN_LOW_WALL_HEIGHT < underSlab ? 2 * NK_PLAN_LOW_WALL_HEIGHT : underSlab;
					NkVector<NkPlanDerivedWall> M;
					NkPlanWalls(doc, n, M);

					// 1. les ouvertures : leur empreinte au travers du mur plein qu'elles percent
					NkVector<Opening> O;
					auto add = [&](NkPlanOrientation s, nk_int64 pos, nk_int64 center, nk_int64 width, nk_int64 bottom,
								   nk_int64 top, const NkString &name, int kind) {
						if (NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Storeys_Without_Openings &&
							n.z > 0)
							return; // le défaut craint : les ouvertures des étages perdues en route (murs pleins)
						const nk_int64 e = ThicknessOn(M, s, pos, center - width / 2, center + width / 2);
						if (e <= 0 || width <= 0) {
							m.unplacedOpenings.PushBack(n.id + "/" + name);
							return;
						}
						Opening o;
						if (s == NkPlanOrientation::NK_PlanOrientation_V)
							o.r = NkPlanRect{2 * pos - e, 2 * center - width, 2 * pos + e, 2 * center + width};
						else
							o.r = NkPlanRect{2 * center - width, 2 * pos - e, 2 * center + width, 2 * pos + e};
						o.bottom = bottom < 0 ? 0 : bottom;
						o.top =
							top > underSlab ? underSlab : top; // (première version : bornée à hm, alors sous la dalle)
						o.name = name;
						o.orientation = s;
						o.pos = pos;
						o.kind = kind;
						if (o.top <= o.bottom) {
							m.unplacedOpenings.PushBack(n.id + "/" + name + " (au-dessus des murs)");
							return;
						}
						O.PushBack(o);
					};
					// une pièce ouverte (terrasse, galerie...) ou « dehors » : l'extérieur, pour la menuiserie
					auto exterior = [&](const NkString &id) {
						if (id == "dehors")
							return true;
						const nk_int32 i = NkPlanRoomIndex(n, id);
						return i >= 0 && NkPlanIsOpenType(doc, n.rooms[static_cast<nk_size>(i)].type);
					};
					for (nk_size k = 0; k < n.doors.Size(); ++k) {
						const NkPlanDoor &p = n.doors[k];
						const int kind =
							p.type == "baie" || p.type == "coulissante" ? 1 : (exterior(p.a) || exterior(p.b) ? 2 : 3);
						add(p.orientation, p.pos, p.center, p.width, 0, 2 * NK_PLAN_DOOR_HEIGHT,
							NkString("porte_") + p.type + "_" + IntegerText(static_cast<nk_int64>(k + 1)), kind);
					}
					for (nk_size k = 0; k < n.windows.Size(); ++k) {
						const NkPlanWindow &w = n.windows[k];
						add(w.orientation, w.pos, w.center, w.width, 2 * w.sill, 2 * (w.sill + w.height),
							NkString("fenetre_") + IntegerText(static_cast<nk_int64>(k + 1)), 0);
					}

					// 2. la grille : tous les bords des murs et des ouvertures
					NkVector<nk_int64> X, Y;
					for (nk_size i = 0; i < M.Size(); ++i) {
						X.PushBack(M[i].r2.x0);
						X.PushBack(M[i].r2.x1);
						Y.PushBack(M[i].r2.y0);
						Y.PushBack(M[i].r2.y1);
					}
					for (nk_size i = 0; i < O.Size(); ++i) {
						X.PushBack(O[i].r.x0);
						X.PushBack(O[i].r.x1);
						Y.PushBack(O[i].r.y0);
						Y.PushBack(O[i].r.y1);
					}
					// (version 4) les bouts des hauteurs particulières coupent la grille
					for (nk_size i = 0; i < n.wallHeights.Size(); ++i) {
						const NkPlanWallHeight &p = n.wallHeights[i];
						NkVector<nk_int64> &V = p.orientation == NkPlanOrientation::NK_PlanOrientation_V ? Y : X;
						V.PushBack(2 * p.de);
						V.PushBack(2 * p.a);
					}
					SortUnique(X);
					SortUnique(Y);
					// (23/12) des matières que le lecteur de NKCraft reconnaît à leur nom (Classer : platre_, pierre_,
					// bois_, beton_, ceramique_), décrites dans le .mtl (NkPlanModelMtl). Première version : « enduit
					// », « sol », « dalle », sans .mtl : tout sortait blanc (Kd 0,8).
					const nk_int32 objWalls = Object(m, prefix + "murs", MaterialOf(kMatWall));
					nk_int32 objLowWalls = -1;
					auto inside = [](const NkPlanRect &r, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
						return r.x0 <= x0 && x1 <= r.x1 && r.y0 <= y0 && y1 <= r.y1;
					};
					// une rangée de cases de même nature : la poser en boîtes. Classe 3 : un mur extérieur (pleine
					// hauteur), 2 : une cloison (sous la dalle), 1 : un muret
					// (version 4) « haut » : le haut de la case (sa classe, ou la hauteur particulière du mur) ; avant
					// :
					//   const nk_int64 haut = classe == 3 ? hm : underSlab;
					auto place = [&](int category, nk_int64 top, nk_int32 op, nk_int64 x0, nk_int64 y0, nk_int64 x1,
									 nk_int64 y1) {
						if (category >= 2 && op < 0)
							Box(m, x0, y0, zb, x1, y1, zb + top, NkPlanBoxKind::NK_PlanBoxKind_Wall, objWalls, rank);
						else if (category >= 2) {
							Opening &o = O[static_cast<nk_size>(op)];
							o.pierced = true;
							if (o.object < 0 && (o.bottom > 0 || o.top < top))
								o.object = Object(m, prefix + "ouverture_" + o.name, MaterialOf(kMatWall));
							Box(m, x0, y0, zb, x1, y1, zb + (o.bottom < top ? o.bottom : top),
								NkPlanBoxKind::NK_PlanBoxKind_Around_Opening, o.object, rank);
							if (o.top < top)
								Box(m, x0, y0, zb + o.top, x1, y1, zb + top,
									NkPlanBoxKind::NK_PlanBoxKind_Around_Opening, o.object, rank);
						} else if (category == 1) {
							if (objLowWalls < 0)
								objLowWalls = Object(m, prefix + "murets", MaterialOf(kMatLowWall));
							Box(m, x0, y0, zb, x1, y1, zb + top, NkPlanBoxKind::NK_PlanBoxKind_Low_Wall, objLowWalls,
								rank);
						}
					};

					// les rangées de chaque ligne de la grille, puis fusionnées d'une ligne à la suivante quand elles
					// ont les mêmes bords et la même nature (première version : posées ligne par ligne ; un mur le long
					// de y sortait en dizaines de tronçons, visibles en coutures sur la vue)
					struct Row {
							nk_int64 x0, y0, x1, y1;
							int category;
							nk_int32 op;
							nk_int64 top;
					};

					NkVector<Row> R;
					auto row = [&R](int category, nk_int64 top, nk_int32 op, nk_int64 x0, nk_int64 y0, nk_int64 x1,
									nk_int64 y1) {
						for (nk_size k = 0; k < R.Size(); ++k)
							if (R[k].y1 == y0 && R[k].x0 == x0 && R[k].x1 == x1 && R[k].category == category &&
								R[k].op == op && R[k].top == top) {
								R[k].y1 = y1;
								return;
							}
						R.PushBack(Row{x0, y0, x1, y1, category, op, top});
					};
					for (nk_size j = 0; j + 1 < Y.Size(); ++j) {
						int classR = 0;
						nk_int32 opR = -1;
						nk_int64 start = 0, topR = 0;
						for (nk_size i = 0; i + 1 < X.Size(); ++i) {
							int category = 0; // le mur le plus haut qui couvre la case l'emporte (première version : le
											  // premier, 1 ou 2)
							// (version 4) le haut de la case : le plus haut des murs qui la couvrent, chacun à sa
							// hauteur d'usage ou à sa hauteur particulière (« hauteur_mur ») ; au coin, le mur resté
							// haut l'emporte
							nk_int64 top = 0;
							for (nk_size w = 0; w < M.Size(); ++w)
								if (inside(M[w].r2, X[i], Y[j], X[i + 1], Y[j + 1])) {
									const int c = M[w].kind == NkPlanWallKind::NK_PlanWallKind_Low_Wall
													  ? 1
													  : (M[w].kind == NkPlanWallKind::NK_PlanWallKind_Exterior ? 3 : 2);
									category = c > category ? c : category;
									nk_int64 h = c == 3 ? hm : (c == 2 ? underSlab : hLowWall);
									const bool vertical = M[w].orientation == NkPlanOrientation::NK_PlanOrientation_V;
									const nk_int64 le = vertical ? (Y[j] + Y[j + 1]) / 2 : (X[i] + X[i + 1]) / 2;
									for (nk_size k = 0;
										 k < n.wallHeights.Size() &&
										 NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Wall_Height_Ignored;
										 ++k) {
										const NkPlanWallHeight &p = n.wallHeights[k];
										if (p.orientation == M[w].orientation && p.pos == M[w].pos &&
											le >= 2 * p.de - M[w].thickness && le <= 2 * p.a + M[w].thickness)
											h = 2 * p.h;
									}
									top = h > top ? h : top;
								}
							nk_int32 op = -1;
							if (category >= 2 && !solid)
								for (nk_size k = 0; k < O.Size() && op < 0; ++k)
									if (inside(O[k].r, X[i], Y[j], X[i + 1], Y[j + 1]))
										op = static_cast<nk_int32>(k);
							if (category != classR || op != opR || top != topR) {
								if (classR)
									row(classR, topR, opR, start, Y[j], X[i], Y[j + 1]);
								classR = category;
								topR = top;
								opR = op;
								start = X[i];
							}
						}
						if (classR && !X.Empty())
							row(classR, topR, opR, start, Y[j], X[X.Size() - 1], Y[j + 1]);
					}
					for (nk_size k = 0; k < R.Size(); ++k)
						place(R[k].category, R[k].top, R[k].op, R[k].x0, R[k].y0, R[k].x1, R[k].y1);
					for (nk_size k = 0; k < O.Size(); ++k)
						if (O[k].pierced)
							++m.openings;
						else
							m.unplacedOpenings.PushBack(n.id + "/" + O[k].name + " (aucune case de mur)");

					// 2 bis. (23/12) LA MENUISERIE de chaque ouverture percée, au milieu de l'épaisseur du mur :
					//   - un cadre : deux montants, une traverse haute, et une traverse basse sauf pour une porte ;
					//   - un VERRE dans une fenêtre et dans une porte vitrée (baie, coulissante) ;
					//   - un vantail de bois dans une porte pleine qui donne dehors ;
					//   - une porte intérieure reste un passage.
					// Tout tient dans le trou : les boîtes restent disjointes. (Première version : des trous nus, vus
					// sur le premier rendu.)
					if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Model_Without_Glazing)
						for (nk_size k = 0; k < O.Size(); ++k) {
							const Opening &o = O[k];
							if (!o.pierced || o.kind == 3)
								continue;
							const bool v = o.orientation == NkPlanOrientation::NK_PlanOrientation_V;
							const nk_int64 a0 = v ? o.r.y0 : o.r.x0, a1 = v ? o.r.y1 : o.r.x1, mil = 2 * o.pos;
							const nk_int64 e2 =
								(v ? o.r.x1 - o.r.x0 : o.r.y1 - o.r.y0) / 2; // la demi-épaisseur du trou
							// les demi-profondeurs, en demi-unités (= la profondeur entière en unités), bornées par le
							// mur
							const nk_int64 dFrame = NK_PLAN_FRAME_DEPTH < e2 ? NK_PLAN_FRAME_DEPTH : e2;
							const nk_int64 dGlass = NK_PLAN_GLASS < e2 ? NK_PLAN_GLASS : e2,
										   dLeaf = NK_PLAN_DOOR_LEAF < e2 ? NK_PLAN_DOOR_LEAF : e2;
							const nk_int64 t = 2 * NK_PLAN_FRAME, z0 = zb + o.bottom, z1 = zb + o.top;
							if (a1 - a0 <= 2 * t || z1 - z0 <= 2 * t)
								continue; // trop petite pour un cadre
							auto placeM = [&](nk_int64 b0, nk_int64 b1, nk_int64 d, nk_int64 h0, nk_int64 h1,
											  NkPlanBoxKind g, nk_int32 ob) {
								if (v)
									Box(m, mil - d, b0, h0, mil + d, b1, h1, g, ob, rank);
								else
									Box(m, b0, mil - d, h0, b1, mil + d, h1, g, ob, rank);
							};
							const NkPlanBoxKind gm = NkPlanBoxKind::NK_PlanBoxKind_Joinery;
							const nk_int32 oc = Object(m, prefix + "menuiserie_" + o.name, MaterialOf(kMatFrame));
							const bool door = o.kind != 0;
							placeM(a0, a0 + t, dFrame, z0, z1, gm, oc); // les montants
							placeM(a1 - t, a1, dFrame, z0, z1, gm, oc);
							placeM(a0 + t, a1 - t, dFrame, z1 - t, z1, gm, oc); // la traverse haute
							if (!door)
								placeM(a0 + t, a1 - t, dFrame, z0, z0 + t, gm, oc); // la traverse basse (l'appui)
							const nk_int64 v0 = door ? z0 : z0 + t, v1 = z1 - t;
							if (o.kind == 2)
								placeM(a0 + t, a1 - t, dLeaf, v0, v1, gm,
									   Object(m, prefix + "vantail_" + o.name, MaterialOf(kMatLeaf)));
							else {
								placeM(a0 + t, a1 - t, dGlass, v0, v1, NkPlanBoxKind::NK_PlanBoxKind_Glazing,
									   Object(m, prefix + "vitrage_" + o.name, MaterialOf(kMatGlass)));
								++m.glazings;
							}
						}

					// 3. les dalles (23/12). Sous chaque pièce (sauf le vide), MOINS les murs extérieurs du niveau du
					// dessous qui traversent sa tranche ; un TOIT sur chaque pièce fermée, là où aucune pièce du niveau
					// du dessus ne pose sa dalle, moins les murs extérieurs de ce niveau. Première version : la dalle
					// sur toute la pièce, et le plafond au DERNIER niveau seulement (un niveau en retrait laissait le
					// dessous ouvert au ciel).
					const bool lastOnly =
						NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Roof_Last_Only;
					const bool last = in + 1 == bldg.levels.Size();
					NkVector<NkPlanRect> below, above, here;
					for (nk_size i = 0; i < M.Size(); ++i)
						if (M[i].kind == NkPlanWallKind::NK_PlanWallKind_Exterior)
							here.PushBack(M[i].r2);
					for (nk_size j = 0; j < bldg.levels.Size(); ++j) {
						const NkPlanLevel &v = bldg.levels[j];
						if (j == in)
							continue;
						if (v.z + v.h == n.z) { // ses murs extérieurs montent jusqu'à notre sol
							NkVector<NkPlanDerivedWall> Mv;
							NkPlanWalls(doc, v, Mv);
							for (nk_size i = 0; i < Mv.Size(); ++i)
								if (Mv[i].kind == NkPlanWallKind::NK_PlanWallKind_Exterior)
									below.PushBack(Mv[i].r2);
							// (23/12, soir, version 3) la TRÉMIE de ses escaliers droits : au-dessus des marches dont
							// le dessus monte à moins de 2,30 m sous notre sol (2,10 m d'échappée et la dalle), notre
							// sol est ouvert, sur toute la largeur de la volée (première version : notre sol passait
							// au-dessus, l'escalier finissait dans la dalle). Même règle que la trémie d'un escalier
							// tournant.
							if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Stairwell_Missing)
								for (nk_size k = 0; k < v.rooms.Size(); ++k) {
									const NkPlanRoom &q = v.rooms[k];
									if (!(q.type == "escalier") && !(q.type == "escalier_ext"))
										continue;
									NkPlanRect V;
									bool longY = false, towardPlus = true;
									if (!NkPlanStraightFlight(doc, v, Mv, q, V, longY, towardPlus))
										continue;
									const nk_int64 nm = NkPlanStraightStairSteps(v);
									nk_int64 k0 = nm;
									for (nk_int64 s = 0; s < nm && k0 == nm; ++s)
										if (v.h * (s + 1) > (v.h - 23000) * nm)
											k0 = s;
									const nk_int64 lo = 2 * (longY ? V.y0 : V.x0), hi = 2 * (longY ? V.y1 : V.x1),
												   run = hi - lo;
									const nk_int64 a = towardPlus ? lo + run * k0 / nm : lo,
												   b = towardPlus ? hi : hi - run * k0 / nm;
									if (k0 < nm)
										below.PushBack(longY ? NkPlanRect{2 * V.x0, a, 2 * V.x1, b}
															 : NkPlanRect{a, 2 * V.y0, b, 2 * V.y1});
								}
						}
						// ses pièces posent leur dalle sur nous ; un « vide » aussi est retiré de notre toit (une
						// double hauteur ne
						// se ferme pas à mi-hauteur), sans dalle à lui (limite connue : le haut d'un vide reste ouvert)
						if (v.z == n.z + n.h)
							for (nk_size k = 0; k < v.rooms.Size(); ++k)
								for (nk_size r = 0; r < v.rooms[k].rects.Size(); ++r) {
									const NkPlanRect &a = v.rooms[k].rects[r];
									above.PushBack(NkPlanRect{2 * a.x0, 2 * a.y0, 2 * a.x1, 2 * a.y1});
								}
					}
					for (nk_size i = 0; i < here.Size(); ++i)
						above.PushBack(here[i]);
					NkVector<NkPlanRect> cells;
					for (nk_size k = 0; k < n.rooms.Size(); ++k) {
						const NkPlanRoom &q = n.rooms[k];
						if (q.type == "vide")
							continue;
						const nk_int32 os = Object(m, prefix + "sol_" + q.id, FloorMaterial(doc, q));
						for (nk_size r = 0; r < q.rects.Size(); ++r) {
							Split(
								NkPlanRect{2 * q.rects[r].x0, 2 * q.rects[r].y0, 2 * q.rects[r].x1, 2 * q.rects[r].y1},
								below, cells);
							for (nk_size c = 0; c < cells.Size(); ++c)
								Box(m, cells[c].x0, cells[c].y0, zb - 2 * NK_PLAN_SLAB, cells[c].x1, cells[c].y1, zb,
									NkPlanBoxKind::NK_PlanBoxKind_Floor, os, rank);
						}
						if (NkPlanIsOpenType(doc, q.type) || (lastOnly && !last))
							continue;
						nk_int32 op = -1;
						for (nk_size r = 0; r < q.rects.Size(); ++r) {
							Split(
								NkPlanRect{2 * q.rects[r].x0, 2 * q.rects[r].y0, 2 * q.rects[r].x1, 2 * q.rects[r].y1},
								lastOnly ? here : above, cells);
							for (nk_size c = 0; c < cells.Size(); ++c) {
								if (op < 0)
									op = Object(m, prefix + "toit_" + q.id,
												MaterialOf(kMatRoof)); // (première version : « dalle_plafond_ »)
								Box(m, cells[c].x0, cells[c].y0, zb + 2 * n.h - 2 * NK_PLAN_SLAB, cells[c].x1,
									cells[c].y1, zb + 2 * n.h, NkPlanBoxKind::NK_PlanBoxKind_Ceiling, op, rank);
							}
						}
					}

					// 3 bis. (FORMES-2) LES GARDE-CORPS des pièces ouvertes (terrasse, loggia...) dont le sol est à 1 m
					// au moins au-dessus du terrain, sur leurs bords libres : 1,00 m de haut, 0,05 m d'épaisseur, en
					// dedans du bord ; pas quand un muret sépare déjà la pièce de dehors. LES ACROTÈRES des toits plats
					// : 0,50 m au-dessus du haut des murs extérieurs, de leur épaisseur, sur les bords libres des
					// pièces fermées couvertes de leur dalle de toit (pas sous un toit en pente ni sous une voûte du
					// niveau, pas là où une pièce du niveau du dessus se pose). Contre-épreuves «
					// forme_garde_corps_absent », « forme_acrotere_absent ». (Avant : ni l'un ni l'autre.)
					{
						NkVector<NkPlanRect> none, high;
						// (FORMES-3) la hauteur des acrotères : la ligne « acrotere » du plan si elle est écrite (0 :
						// aucun), sinon le défaut (avant : NK_PLAN_PARAPET_HEIGHT toujours ; gardé sous «
						// forme_acrotere_ligne_ignoree »)
						const nk_int64 hA =
							doc.hasParapet &&
									NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Parapet_Line_Ignored
								? doc.parapetHeight
								: NK_PLAN_PARAPET_HEIGHT;
						for (nk_size j = 0; j < bldg.levels.Size(); ++j)
							if (j != in && bldg.levels[j].z == n.z + n.h)
								for (nk_size k = 0; k < bldg.levels[j].rooms.Size(); ++k)
									for (nk_size r = 0; r < bldg.levels[j].rooms[k].rects.Size(); ++r) {
										const NkPlanRect &a = bldg.levels[j].rooms[k].rects[r];
										high.PushBack(NkPlanRect{2 * a.x0, 2 * a.y0, 2 * a.x1, 2 * a.y1});
									}
						NkVector<FreeEdge> G, A;
						NkVector<nk_int32> objG, objA;
						for (nk_size k = 0; k < n.rooms.Size(); ++k) {
							const NkPlanRoom &q = n.rooms[k];
							objG.PushBack(-1);
							objA.PushBack(-1);
							if (q.type == "vide")
								continue;
							if (NkPlanIsOpenType(doc, q.type)) {
								if (n.z < NK_PLAN_RAILING_DROP ||
									NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Railing_Missing)
									continue;
								bool lowWall = false;
								for (nk_size i = 0; i < n.lowWalls.Size(); ++i)
									lowWall = lowWall || (n.lowWalls[i].a == q.id && n.lowWalls[i].b == "dehors") ||
											  (n.lowWalls[i].b == q.id && n.lowWalls[i].a == "dehors");
								if (lowWall)
									continue;
								const nk_size before = G.Size();
								FreeEdges(n, k, none, 0, G);
								if (G.Size() > before)
									objG[k] = Object(m, prefix + "garde_corps_" + q.id, MaterialOf(kMatFrame));
							} else {
								if ((lastOnly && !last) ||
									NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Parapet_Missing ||
									hA <= 0)
									continue;
								bool underRoof = false;
								for (nk_size i = 0; i < n.shapes.Size() && !underRoof; ++i) {
									const NkPlanShape &t = n.shapes[i];
									if (t.kind != NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof &&
										t.kind != NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof &&
										t.kind != NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof)
										continue;
									for (nk_size r = 0; r < q.rects.Size() && !underRoof; ++r) {
										const nk_int64 x2 = q.rects[r].x0 + q.rects[r].x1,
													   y2 = q.rects[r].y0 + q.rects[r].y1; // le centre, demi-unités
										underRoof = 2 * t.rect.x0 < x2 && x2 < 2 * t.rect.x1 && 2 * t.rect.y0 < y2 &&
													y2 < 2 * t.rect.y1;
									}
								}
								if (underRoof)
									continue;
								const nk_size before = A.Size();
								FreeEdges(n, k, high, doc.exteriorWall, A);
								if (A.Size() > before)
									objA[k] = Object(m, prefix + "acrotere_" + q.id, MaterialOf(kMatWall));
							}
						}
						// (premier essai : sur l'axe du bord, sans « dedans » ; voir PlaceEdges)
						// g = l'épaisseur en unités = la demi-épaisseur en demi-unités : t = 2 g demi-unités = 0,05 m
						// (le premier essai, sur l'axe, gardé sous la contre-épreuve « forme_garde_corps_sur_axe »)
						PlaceEdges(m, G, NK_PLAN_RAILING_THICKNESS, zb, zb + 2 * NK_PLAN_RAILING_HEIGHT,
								   NkPlanBoxKind::NK_PlanBoxKind_Joinery, objG, rank,
								   NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Shape_Railing_On_Axis);
						// (avant FORMES-3 : jusqu'à zb + 2 n.h + 2 NK_PLAN_PARAPET_HEIGHT, quelle que soit la ligne du
						// plan)
						PlaceEdges(m, A, doc.exteriorWall, zb + 2 * n.h, zb + 2 * n.h + 2 * hA,
								   NkPlanBoxKind::NK_PlanBoxKind_Wall, objA, rank);
					}

					// 4. (23/12, soir, version 3) les marches des escaliers droits, puis les formes du niveau
					Shapes(m, doc, bldg, in, M, prefix, zb, underSlab, rank);
				}
			}
		}

		NkString NkPlanModelMtl(const NkPlanModel &m) {
			NkString o("# NKPlan : les matières de la maquette (Kd : couleur ; Pr : rugosité), lues par NKCraft à côté "
					   "du .obj\n");
			for (const MtlMaterial &x : kMaterials) {
				bool used = false;
				for (nk_size ob = 0; ob < m.materials.Size() && !used; ++ob)
					used = m.materials[ob] == x.name;
				if (!used)
					continue;
				o += NkString("newmtl ") + x.name + "\nKd " + Thousandths(x.r) + " " + Thousandths(x.g) + " " +
					 Thousandths(x.b) + "\nPr " + Thousandths(x.pr) + "\n";
				if (x.d < 1000)
					o += NkString("d ") + Thousandths(x.d) + "\n";
			}
			return o;
		}

		NkString NkPlanModelObj(const NkPlanDocument &doc, const NkPlanModel &m, const char *mtllib) {
			const bool missing = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Missing_Face;
			// les 12 triangles d'une boîte, tournés vers l'extérieur (sommets 0..3 en bas, 4..7 en haut, voir
			// l'en-tête)
			static const int kFaces[12][3] = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}, {0, 1, 5}, {0, 5, 4},
											  {3, 7, 6}, {3, 6, 2}, {0, 4, 7}, {0, 7, 3}, {1, 2, 6}, {1, 6, 5}};
			NkString o;
			o += "# NKPlan : maquette de « ";
			o += doc.title;
			o += " » (mètres, Y vers le haut ; X = x du plan, Z = -y)\n";
			o += "# boîtes disjointes, chacune fermée ; ouvertures percées : ";
			o += IntegerText(m.openings);
			o += "\n";
			if (mtllib && mtllib[0]) {
				o += "mtllib ";
				o += mtllib;
				o += "\n";
			}
			// les six normales sortantes (une par face de boîte). Ordre .obj STANDARD (anti-horaire autour de `vn`) :
			// le lecteur de NKCraft (NkRenduRealiste::LireObj) le lit sur `vn` et le remet dans l'ordre du moteur ;
			// SANS `vn`, il garde l'ordre tel quel et chaque face serait vue de dos (première version : sans `vn`)
			o += "vn 0 -1 0\nvn 0 1 0\nvn 0 0 1\nvn 0 0 -1\nvn -1 0 0\nvn 1 0 0\n";
			nk_int64 base = 1;
			nk_int64 normals =
				7; // (version 3) le rang de la prochaine `vn` : celles des faces des solides suivent les six
			const bool flipped = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Flipped_Solids;
			for (nk_size ob = 0; ob < m.objects.Size(); ++ob) {
				bool empty = true;
				for (nk_size i = 0; i < m.boxes.Size() && empty; ++i)
					empty = m.boxes[i].object != static_cast<nk_int32>(ob);
				for (nk_size i = 0; i < m.solids.Size() && empty; ++i) // (version 3) un objet fait de solides seulement
					empty = m.solids[i].object != static_cast<nk_int32>(ob);
				if (empty)
					continue;
				o += "o ";
				o += m.objects[ob];
				o += "\nusemtl ";
				o += m.materials[ob];
				o += "\n";
				for (nk_size i = 0; i < m.boxes.Size(); ++i) {
					const NkPlanBox &b = m.boxes[i];
					if (b.object != static_cast<nk_int32>(ob))
						continue;
					const nk_int64 xs[8] = {b.x0, b.x1, b.x1, b.x0, b.x0, b.x1, b.x1, b.x0};
					const nk_int64 ys[8] = {b.y0, b.y0, b.y1, b.y1, b.y0, b.y0, b.y1, b.y1};
					const nk_int64 zs[8] = {b.z0, b.z0, b.z0, b.z0, b.z1, b.z1, b.z1, b.z1};
					for (int k = 0; k < 8; ++k) {
						o += "v ";
						o += MetersHalfUnits(xs[k]);
						o += " ";
						o += MetersHalfUnits(zs[k]);
						o += " ";
						o += MetersHalfUnits(-ys[k]);
						o += "\n";
					}
					for (int t = 0; t < (missing ? 11 : 12); ++t) {
						// kFaces va par paires : bas (-Y), haut (+Y), sud y0 (+Z), nord y1 (-Z), ouest (-X), est (+X)
						const NkString vn =
							NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Model_Without_Normals
								? NkString()
								: NkString("//") + IntegerText(t / 2 + 1);
						o += "f ";
						o += IntegerText(base + kFaces[t][0]);
						o += vn;
						o += " ";
						o += IntegerText(base + kFaces[t][1]);
						o += vn;
						o += " ";
						o += IntegerText(base + kFaces[t][2]);
						o += vn;
						o += "\n";
					}
					base += 8;
				}
				// (version 3) les solides de l'objet : leurs sommets, puis chaque face en éventail de triangles, avec
				// SA normale (unitaire, écrite juste avant elle). Contre-épreuve « forme_solides_retournes » : tout à
				// l'envers.
				for (nk_size i = 0; i < m.solids.Size(); ++i) {
					const NkPlanSolid &s = m.solids[i];
					if (s.object != static_cast<nk_int32>(ob))
						continue;
					for (nk_size k = 0; k < s.vertices.Size(); ++k)
						o += NkString("v ") + MetersHalfUnits(s.vertices[k].x) + " " +
							 MetersHalfUnits(s.vertices[k].z) + " " + MetersHalfUnits(-s.vertices[k].y) + "\n";
					for (nk_size p = 0; p < s.faces.Size(); p += static_cast<nk_size>(s.faces[p]) + 1) {
						double nx, ny, nz, cx, cy, cz;
						FaceNormal(s, p, nx, ny, nz, cx, cy, cz);
						const double l = NkPlanSqrt(nx * nx + ny * ny + nz * nz);
						if (l <= 0.0)
							continue;
						const double sg = flipped ? -1.0 : 1.0;
						// X = x, Y = z, Z = -y
						o += NkString("vn ") + Real4(sg * nx / l) + " " + Real4(sg * nz / l) + " " +
							 Real4(-sg * ny / l) + "\n";
						const nk_int32 n = s.faces[p];
						const NkString vn = NkString("//") + IntegerText(normals);
						for (nk_int32 t = 1; t + 1 < n; ++t) {
							nk_int32 a = s.faces[p + 1], b = s.faces[p + 1 + static_cast<nk_size>(t)],
									 c = s.faces[p + 2 + static_cast<nk_size>(t)];
							if (flipped) {
								const nk_int32 x = b;
								b = c;
								c = x;
							}
							o += NkString("f ") + IntegerText(base + a) + vn + " " + IntegerText(base + b) + vn + " " +
								 IntegerText(base + c) + vn + "\n";
						}
						++normals;
					}
					base += static_cast<nk_int64>(s.vertices.Size());
				}
			}
			return o;
		}

		NkString NkPlanModelViews(const NkPlanDocument &doc, const NkPlanModel &m) {
			NkString h;
			h += "<!doctype html>\n<html lang=\"fr\"><head><meta charset=\"utf-8\"><title>";
			h += Xml(doc.title);
			h += " : maquette</title>\n<style>@page{size:420mm 297mm;margin:0}body{margin:0;font-family:'Segoe "
				 "UI',sans-serif}"
				 ".p{width:420mm;height:297mm;box-sizing:border-box;padding:10mm 12mm;page-break-after:always}"
				 "h1{font-size:7mm;color:#0A4F57;margin:0 0 "
				 "1mm}h2{font-size:4mm;color:#555;font-weight:normal;margin:0 0 3mm}"
				 "svg{width:396mm;height:255mm}</style></head><body>\n";
			nk_int32 rank = -1;
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib)
				for (nk_size in = 0; in < doc.buildings[ib].levels.Size(); ++in) {
					++rank;
					const NkPlanLevel &n = doc.buildings[ib].levels[in];
					// les boîtes du niveau, sans les plafonds ; les dalles d'abord, puis du plus loin au plus près
					NkVector<nk_size> idx;
					for (nk_size i = 0; i < m.boxes.Size(); ++i)
						if (m.boxes[i].level == rank && m.boxes[i].kind != NkPlanBoxKind::NK_PlanBoxKind_Ceiling)
							idx.PushBack(i);
					auto before = [&m](nk_size a, nk_size b) { // vrai si a se peint avant b
						const NkPlanBox &A = m.boxes[a], &B = m.boxes[b];
						const bool sa = A.kind == NkPlanBoxKind::NK_PlanBoxKind_Floor,
								   sb = B.kind == NkPlanBoxKind::NK_PlanBoxKind_Floor;
						if (sa != sb)
							return sa;
						const nk_int64 ka = A.x0 + A.y0, kb = B.x0 + B.y0;
						if (ka != kb)
							return ka > kb;
						return A.z0 < B.z0;
					};
					for (nk_size i = 1; i < idx.Size(); ++i) {
						const nk_size x = idx[i];
						nk_size j = i;
						while (j > 0 && before(x, idx[j - 1])) {
							idx[j] = idx[j - 1];
							--j;
						}
						idx[j] = x;
					}
					// vue depuis le sud-ouest, en surplomb : sx = (x - y)·0,866 ; sy = -(x + y)·0,5 - z
					auto SX = [](nk_int64 x, nk_int64 y) {
						// Abscisse isométrique.
						return (x - y) * 866 / 1000;
					};
					auto SY = [](nk_int64 x, nk_int64 y, nk_int64 z) {
						// Ordonnée isométrique.
						return -(x + y) / 2 - z;
					};
					nk_int64 mnx = 0, mny = 0, mxx = 1, mxy = 1;
					bool first = true;
					for (nk_size k = 0; k < idx.Size(); ++k) {
						const NkPlanBox &b = m.boxes[idx[k]];
						const nk_int64 xs[2] = {b.x0, b.x1}, ys[2] = {b.y0, b.y1}, zs[2] = {b.z0, b.z1};
						for (int a = 0; a < 2; ++a)
							for (int c = 0; c < 2; ++c)
								for (int d = 0; d < 2; ++d) {
									const nk_int64 sx = SX(xs[a], ys[c]), sy = SY(xs[a], ys[c], zs[d]);
									if (first || sx < mnx)
										mnx = sx;
									if (first || sy < mny)
										mny = sy;
									if (first || sx > mxx)
										mxx = sx;
									if (first || sy > mxy)
										mxy = sy;
									first = false;
								}
					}
					const nk_int64 margin = (mxx - mnx) / 40 + 1;
					h += "<div class=\"p\"><h1>";
					h += Xml(doc.title);
					h += "</h1><h2>";
					h += Xml(doc.buildings[ib].name);
					h += " · ";
					h += Xml(n.name);
					h +=
						" · maquette (murs, ouvertures percées, dalles de sol ; plafonds ôtés pour voir dedans)</h2>\n";
					h += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"") + IntegerText(mnx - margin) +
						 " " + IntegerText(mny - margin) + " " + IntegerText(mxx - mnx + 2 * margin) + " " +
						 IntegerText(mxy - mny + 2 * margin) +
						 "\" preserveAspectRatio=\"xMidYMid meet\" data-boites=\"" +
						 IntegerText(static_cast<nk_int64>(idx.Size())) + "\">\n";
					const NkString stroke = IntegerText((mxx - mnx) / 1500 + 1);
					auto poly = [&](const nk_int64(*p)[3], const char *color) {
						h += "<polygon points=\"";
						for (int k = 0; k < 4; ++k) {
							h += IntegerText(SX(p[k][0], p[k][1]));
							h += ",";
							h += IntegerText(SY(p[k][0], p[k][1], p[k][2]));
							h += k < 3 ? " " : "";
						}
						h += "\" fill=\"";
						h += color;
						h += "\" stroke=\"#3A3A3A\" stroke-width=\"";
						h += stroke;
						h += "\" stroke-linejoin=\"round\"/>\n";
					};
					for (nk_size k = 0; k < idx.Size(); ++k) {
						const NkPlanBox &b = m.boxes[idx[k]];
						const bool floor = b.kind == NkPlanBoxKind::NK_PlanBoxKind_Floor;
						const nk_int64 above[4][3] = {
							{b.x0, b.y0, b.z1}, {b.x1, b.y0, b.z1}, {b.x1, b.y1, b.z1}, {b.x0, b.y1, b.z1}};
						const nk_int64 west[4][3] = {
							{b.x0, b.y0, b.z0}, {b.x0, b.y1, b.z0}, {b.x0, b.y1, b.z1}, {b.x0, b.y0, b.z1}};
						const nk_int64 south[4][3] = {
							{b.x0, b.y0, b.z0}, {b.x1, b.y0, b.z0}, {b.x1, b.y0, b.z1}, {b.x0, b.y0, b.z1}};
						// (23/12) le verre bleu clair, la menuiserie sombre
						const bool glass = b.kind == NkPlanBoxKind::NK_PlanBoxKind_Glazing,
								   frame = b.kind == NkPlanBoxKind::NK_PlanBoxKind_Joinery;
						poly(west, glass ? "#9FC3DA" : (frame ? "#5A5A5E" : (floor ? "#B9A784" : "#CFC9BF")));
						poly(south, glass ? "#8DB4CE" : (frame ? "#4A4A4E" : (floor ? "#A8966F" : "#B5AEA2")));
						poly(above, glass ? "#BFD9EE" : (frame ? "#6E6E72" : (floor ? "#E3D3B0" : "#F4F1EC")));
					}
					h += "</svg></div>\n";
				}
			h += "</body></html>\n";
			return h;
		}

	} // namespace plan
} // namespace nkentseu
