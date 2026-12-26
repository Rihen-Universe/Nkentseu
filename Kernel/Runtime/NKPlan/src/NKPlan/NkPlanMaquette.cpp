// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanMaquette.cpp — la maquette 3D (voir l'en-tête). Par niveau : une grille faite de tous les bords des
// murs et des ouvertures ; chaque case est un mur plein, un muret ou rien ; une case de mur prise dans une ouverture
// garde seulement ce qui est sous (allège) et au-dessus (linteau). Les cases voisines de même nature sont fusionnées
// en rangées. Aucun flottant.
// =============================================================================
#include "NKPlan/NkPlanMaquette.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanFormes.h"

namespace nkentseu {
	namespace plan {

		namespace {

			NkString EntierTexte(nk_int64 v) {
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
			NkString MetresDemi(nk_int64 v) {
				const nk_int64 u = v * 5; // en centièmes de millimètre (1e-5 m)
				const bool neg = u < 0;
				const nk_int64 a = neg ? -u : u;
				NkString s;
				if (neg)
					s.Append("-");
				s.Append(EntierTexte(a / 100000));
				nk_int64 f = a % 100000;
				if (f) {
					char d[7] = {'.', '0', '0', '0', '0', '0', 0};
					for (int k = 5; k >= 1; --k) {
						d[k] = static_cast<char>('0' + static_cast<int>(f % 10));
						f /= 10;
					}
					int fin = 5;
					while (fin > 1 && d[fin] == '0')
						d[fin--] = 0;
					s.Append(d);
				}
				return s;
			}

			/// (version 3) Un réel à quatre décimales au plus, sans zéro inutile (les normales des faces des solides : le banc
			/// lit les nombres de l'OBJ en demi-unités, cinq décimales au plus, multiples de 0,00005).
			NkString Reel4(double v) {
				nk_int64 u = v >= 0.0 ? static_cast<nk_int64>(v * 10000.0 + 0.5) : -static_cast<nk_int64>(-v * 10000.0 + 0.5);
				NkString s;
				if (u < 0) {
					s.Append("-");
					u = -u;
				}
				s.Append(EntierTexte(u / 10000));
				nk_int64 f = u % 10000;
				if (f) {
					char d[6] = {'.', '0', '0', '0', '0', 0};
					for (int k = 4; k >= 1; --k) {
						d[k] = static_cast<char>('0' + static_cast<int>(f % 10));
						f /= 10;
					}
					int fin = 4;
					while (fin > 1 && d[fin] == '0')
						d[fin--] = 0;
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
			void TrierUniques(NkVector<nk_int64> &v) {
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

			nk_int32 Objet(NkPlanMaquette &m, const NkString &nom, const char *matiere) {
				m.objets.PushBack(nom);
				m.matieres.PushBack(NkString(matiere));
				return static_cast<nk_int32>(m.objets.Size()) - 1;
			}

			void Boite(NkPlanMaquette &m, nk_int64 x0, nk_int64 y0, nk_int64 z0, nk_int64 x1, nk_int64 y1, nk_int64 z1,
					   NkPlanGenreBoite g, nk_int32 objet, nk_int32 niveau) {
				if (x1 <= x0 || y1 <= y0 || z1 <= z0)
					return; // jamais de boîte plate : elle donnerait des faces dégénérées
				NkPlanBoite b;
				b.x0 = x0;
				b.y0 = y0;
				b.z0 = z0;
				b.x1 = x1;
				b.y1 = y1;
				b.z1 = z1;
				b.genre = g;
				b.objet = objet;
				b.niveau = niveau;
				m.boites.PushBack(b);
			}

			/// L'épaisseur du mur PLEIN (muret exclu) le plus épais sur la ligne (sens, pos), entre a et z (unités).
			nk_int64 EpaisseurSur(const NkVector<NkPlanMurDeduit> &M, NkPlanSens s, nk_int64 pos, nk_int64 a, nk_int64 z) {
				nk_int64 e = 0;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (M[i].genre != NkPlanGenreMur::NK_MURET && M[i].sens == s && M[i].pos == pos && M[i].a < z && a < M[i].b &&
						M[i].epaisseur > e)
						e = M[i].epaisseur;
				return e;
			}

			/// Les cases de `r` hors de tous les rectangles `obst` (demi-unités), en blocs disjoints : des rangées le long de
			/// x, fusionnées d'une ligne de la grille à la suivante quand elles ont les mêmes bords.
			void Decouper(const NkPlanRect &r, const NkVector<NkPlanRect> &obst, NkVector<NkPlanRect> &sortie) {
				sortie.Clear();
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
				TrierUniques(X);
				TrierUniques(Y);
				auto ajouter = [&sortie](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
					for (nk_size k = 0; k < sortie.Size(); ++k)
						if (sortie[k].y1 == y0 && sortie[k].x0 == x0 && sortie[k].x1 == x1) {
							sortie[k].y1 = y1;
							return;
						}
					sortie.PushBack(NkPlanRect{x0, y0, x1, y1});
				};
				for (nk_size j = 0; j + 1 < Y.Size(); ++j) {
					bool libreR = false;
					nk_int64 debut = 0;
					for (nk_size i = 0; i + 1 < X.Size(); ++i) {
						bool libre = true;
						for (nk_size k = 0; k < O.Size() && libre; ++k)
							if (O[k].x0 <= X[i] && X[i + 1] <= O[k].x1 && O[k].y0 <= Y[j] && Y[j + 1] <= O[k].y1)
								libre = false;
						if (libre != libreR) {
							if (libreR)
								ajouter(debut, Y[j], X[i], Y[j + 1]);
							libreR = libre;
							debut = X[i];
						}
					}
					if (libreR)
						ajouter(debut, Y[j], X[X.Size() - 1], Y[j + 1]);
				}
			}

			// ---------------- les matières (23/12) : un nom que le lecteur de NKCraft classe (NkRenduRealiste, Classer :
			// platre_ -> enduit, pierre_, bois_, beton_, ceramique_), sa couleur (Kd) et sa rugosité (Pr), en millièmes
			struct MatiereMtl {
				const char *nom;
				int r, g, b, pr;
				int d; ///< l'opacité (« d » du .mtl), en millièmes
			};
			// (23/12, soir, version 3) les tuiles des toits en pente, la pierre des coupoles et des colonnes, le bois des marches
			enum { kMatMur, kMatMuret, kMatToit, kMatParquet, kMatDallage, kMatCarrelage, kMatBetonSol, kMatCadre, kMatVerre, kMatVantail,
				   kMatTuile, kMatCoupole, kMatColonne, kMatMarche };
			const MatiereMtl kMatieres[] = {
				{"platre_facade", 720, 660, 560, 900, 1000},	   {"pierre_muret", 580, 540, 470, 850, 1000},
				{"beton_toiture", 380, 380, 370, 900, 1000},	   {"bois_parquet", 500, 340, 200, 600, 1000},
				{"pierre_dallage", 630, 590, 530, 800, 1000},	   {"ceramique_carrelage", 820, 800, 760, 300, 1000},
				{"beton_sol", 550, 550, 530, 850, 1000},		   {"metal_menuiserie", 200, 200, 210, 450, 1000},
				{"verre_vitrage", 800, 880, 900, 50, 300},		   {"bois_porte", 420, 270, 150, 600, 1000},
				{"ceramique_tuile", 640, 320, 210, 750, 1000},	   {"pierre_coupole", 830, 810, 770, 700, 1000},
				{"pierre_colonne", 880, 860, 820, 600, 1000},	   {"bois_marche", 560, 390, 240, 600, 1000},
			};
			const char *MatiereDe(int k) {
				return NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_MATIERE_UNIQUE ? kMatieres[kMatMur].nom : kMatieres[k].nom;
			}
			bool Commence(const NkString &s, const char *debut) {
				nk_size k = 0;
				while (debut[k]) {
					if (k >= s.Length() || s.CStr()[k] != debut[k])
						return false;
					++k;
				}
				return true;
			}
			/// Le sol d'une pièce (ou d'une salle de la version 3) : sa « matiere » si le plan la dit, sinon d'après son type.
			/// (Avant le 23/12 au soir : « MatiereSol(doc, q) » lisait la pièce ; elle passe ses deux champs.)
			const char *MatiereSolDe(const NkPlanDocument &doc, const NkString &type, const NkString &matiere) {
				NkPlanPiece q;
				q.type = type;
				q.matiere = matiere;
				const NkString &t = q.matiere;
				if (Commence(t, "pierre") || Commence(t, "dallage"))
					return MatiereDe(kMatDallage);
				if (Commence(t, "carrel") || Commence(t, "ceram") || Commence(t, "faience"))
					return MatiereDe(kMatCarrelage);
				if (Commence(t, "bois") || Commence(t, "parquet"))
					return MatiereDe(kMatParquet);
				if (Commence(t, "beton"))
					return MatiereDe(kMatBetonSol);
				if (NkPlanTypeOuvert(doc, q.type))
					return MatiereDe(kMatDallage);
				if (q.type == "eau")
					return MatiereDe(kMatCarrelage);
				if (q.type == "garage" || q.type == "tech" || q.type == "gaine")
					return MatiereDe(kMatBetonSol);
				return MatiereDe(kMatParquet);
			}
			/// Des millièmes en « 0.720 ».
			NkString Milliemes(int v) {
				NkString s = EntierTexte(v / 1000);
				const char d[5] = {'.', static_cast<char>('0' + (v / 100) % 10), static_cast<char>('0' + (v / 10) % 10),
								   static_cast<char>('0' + v % 10), 0};
				s.Append(d);
				return s;
			}

			struct Ouverture {
				NkPlanRect r; ///< son empreinte au sol (demi-unités)
				nk_int64 bas = 0, haut = 0;
				NkString nom;
				bool percee = false;
				nk_int32 objet = -1;
				NkPlanSens sens = NkPlanSens::NK_V; ///< (23/12) la ligne du mur percé, pour la menuiserie
				nk_int64 pos = 0;
				int sorte = 0; ///< 0 fenêtre, 1 porte vitrée (baie, coulissante), 2 porte pleine vers dehors, 3 porte intérieure
			};

			const char *MatiereSol(const NkPlanDocument &doc, const NkPlanPiece &q) {
				return MatiereSolDe(doc, q.type, q.matiere);
			}

			// ---------------- (23/12, soir, version 3) LES SOLIDES CONVEXES des formes
			/// Un sommet du solide ; un sommet déjà posé au même point est repris (la pointe d'une coupole, le centre
			/// d'une marche sans noyau) : les faces qui s'y réduisent à moins de trois sommets disparaissent.
			nk_int32 Sommet(NkPlanSolide &s, nk_int64 x, nk_int64 y, nk_int64 z) {
				for (nk_size i = 0; i < s.sommets.Size(); ++i)
					if (s.sommets[i].x == x && s.sommets[i].y == y && s.sommets[i].z == z)
						return static_cast<nk_int32>(i);
				NkPlanSommet3 p;
				p.x = x;
				p.y = y;
				p.z = z;
				s.sommets.PushBack(p);
				return static_cast<nk_int32>(s.sommets.Size()) - 1;
			}
			/// Une face, ses sommets dans l'ordre du tour (un sens ou l'autre : Orienter la tourne vers le dehors).
			void Face(NkPlanSolide &s, const NkVector<nk_int32> &ix) {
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
			void Face4(NkPlanSolide &s, nk_int32 a, nk_int32 b, nk_int32 c, nk_int32 d) {
				NkVector<nk_int32> v;
				v.PushBack(a);
				v.PushBack(b);
				v.PushBack(c);
				if (d >= 0)
					v.PushBack(d);
				Face(s, v);
			}
			/// La normale d'une face (méthode de Newell, non normée) et son centre ; « debut » : l'indice de son compte.
			void NormaleFace(const NkPlanSolide &s, nk_size debut, double &nx, double &ny, double &nz, double &cx, double &cy, double &cz) {
				const nk_int32 n = s.faces[debut];
				nx = ny = nz = cx = cy = cz = 0.0;
				for (nk_int32 i = 0; i < n; ++i) {
					const NkPlanSommet3 &a = s.sommets[static_cast<nk_size>(s.faces[debut + 1 + static_cast<nk_size>(i)])];
					const NkPlanSommet3 &b = s.sommets[static_cast<nk_size>(s.faces[debut + 1 + static_cast<nk_size>((i + 1) % n)])];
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
			void Orienter(NkPlanSolide &s) {
				double gx = 0.0, gy = 0.0, gz = 0.0;
				for (nk_size i = 0; i < s.sommets.Size(); ++i) {
					gx += static_cast<double>(s.sommets[i].x);
					gy += static_cast<double>(s.sommets[i].y);
					gz += static_cast<double>(s.sommets[i].z);
				}
				const double ns = static_cast<double>(s.sommets.Size());
				gx /= ns;
				gy /= ns;
				gz /= ns;
				for (nk_size p = 0; p < s.faces.Size(); p += static_cast<nk_size>(s.faces[p]) + 1) {
					double nx, ny, nz, cx, cy, cz;
					NormaleFace(s, p, nx, ny, nz, cx, cy, cz);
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
			void Poser(NkPlanMaquette &m, NkPlanSolide &s, NkPlanGenreBoite g, nk_int32 objet, nk_int32 niveau) {
				nk_size faces = 0;
				for (nk_size p = 0; p < s.faces.Size(); p += static_cast<nk_size>(s.faces[p]) + 1)
					++faces;
				if (faces < 4)
					return; // un solide plat : rien à poser
				s.genre = g;
				s.objet = objet;
				s.niveau = niveau;
				Orienter(s);
				m.solides.PushBack(s);
			}
			/// Un prisme droit : la base (demi-unités, convexe, dans l'ordre du tour), de z0 à z1.
			void Prisme(NkPlanMaquette &m, const NkVector<NkPlanPoint> &base, nk_int64 z0, nk_int64 z1, NkPlanGenreBoite g, nk_int32 objet,
						nk_int32 niveau) {
				if (z1 <= z0 || base.Size() < 3)
					return;
				NkPlanSolide s;
				NkVector<nk_int32> bas, haut;
				for (nk_size i = 0; i < base.Size(); ++i) {
					bas.PushBack(Sommet(s, base[i].x, base[i].y, z0));
					haut.PushBack(Sommet(s, base[i].x, base[i].y, z1));
				}
				Face(s, bas);
				Face(s, haut);
				for (nk_size i = 0; i < base.Size(); ++i) {
					const nk_size j = (i + 1) % base.Size();
					Face4(s, bas[i], bas[j], haut[j], haut[i]);
				}
				Poser(m, s, g, objet, niveau);
			}
			NkPlanPoint Polaire(double cx2, double cy2, double r, double t) {
				return NkPlanPoint{NkPlanArrondi(cx2 + r * NkPlanCos(t)), NkPlanArrondi(cy2 + r * NkPlanSin(t))};
			}
			/// Une cellule de couronne : de r0 à r1 (demi-unités), de l'angle t0 à t1 (radians), de z0 à z1.
			void Cellule(NkPlanMaquette &m, double cx2, double cy2, double r0, double r1, double t0, double t1, nk_int64 z0, nk_int64 z1,
						 NkPlanGenreBoite g, nk_int32 objet, nk_int32 niveau) {
				NkVector<NkPlanPoint> b;
				b.PushBack(Polaire(cx2, cy2, r0, t0));
				b.PushBack(Polaire(cx2, cy2, r1, t0));
				b.PushBack(Polaire(cx2, cy2, r1, t1));
				b.PushBack(Polaire(cx2, cy2, r0, t1));
				// le centre d'une marche sans noyau : deux sommets confondus
				nk_size n = 0;
				NkVector<NkPlanPoint> u;
				for (nk_size i = 0; i < b.Size(); ++i)
					if (u.Empty() || !(u[u.Size() - 1].x == b[i].x && u[u.Size() - 1].y == b[i].y))
						u.PushBack(b[i]);
				n = u.Size();
				if (n > 1 && u[0].x == u[n - 1].x && u[0].y == u[n - 1].y)
					u.Resize(n - 1);
				Prisme(m, u, z0, z1, g, objet, niveau);
			}
			/// Des angles triés et sans doublon (à 1e-9 près).
			void TrierAngles(NkVector<double> &t) {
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

			/// Une ouverture courbe, prête à percer : ses bornes (radians, ramenées dans l'étendue du mur), son bas et son
			/// haut (demi-unités au-dessus du sol du niveau), sa sorte (comme Ouverture).
			struct OuvertureCourbe {
				double t0 = 0.0, t1 = 0.0;
				nk_int64 bas = 0, haut = 0;
				int sorte = 0;
				NkString nom;
			};

			/// LE MUR COURBE d'une forme (une salle ronde ou un mur en arc), de l'angle « debut » à « fin » : des cellules de
			/// couronne de toute la hauteur d'étage, et, au droit de chaque ouverture, l'allège et le linteau, puis sa
			/// menuiserie (cadre, verre ou vantail) au milieu de l'épaisseur. Les bords des ouvertures et de leurs cadres
			/// sont des angles du découpage : aucune cellule n'est à cheval.
			void MurCourbe(NkPlanMaquette &m, const NkPlanDocument &doc, const NkPlanNiveau &n, const NkPlanForme &f, const NkString &prefixe,
						   nk_int64 zb, nk_int64 hauteur, double rAxe, double e, double debut, double fin, nk_int32 objetMur, nk_int32 rang) {
				const double cx2 = static_cast<double>(2 * f.cx), cy2 = static_cast<double>(2 * f.cy);
				const bool cercle = f.genre == NkPlanGenreForme::NK_SALLE_CERCLE;
				NkVector<OuvertureCourbe> O;
				if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_ARC_SANS_OUVERTURE)
					for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
						const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[i];
						if (!(q.forme == f.id))
							continue;
						OuvertureCourbe o;
						NkPlanOuvertureBornes(f, q, o.t0, o.t1);
						const double l = o.t1 - o.t0;
						while (o.t0 < debut - 1e-12)
							o.t0 += 2.0 * NK_PLAN_PI;
						while (o.t0 >= fin - 1e-12 && cercle)
							o.t0 -= 2.0 * NK_PLAN_PI;
						o.t1 = o.t0 + l;
						if (q.porte) {
							o.bas = 0;
							o.haut = 2 * (q.hauteur > 0 ? q.hauteur : NK_PLAN_PORTE_HAUTEUR);
							const bool vitree = q.type == "baie" || q.type == "coulissante";
							const bool interieure = !q.vers.Empty() && !(q.vers == "dehors") && !(q.vers == f.id);
							o.sorte = vitree ? 1 : (interieure ? 3 : 2);
						} else {
							o.bas = 2 * q.allege;
							o.haut = 2 * (q.allege + q.hauteur);
							o.sorte = 0;
						}
						if (o.haut > hauteur)
							o.haut = hauteur;
						o.nom = f.id + "_" + NkString(q.porte ? "porte_" : "fenetre_") + EntierTexte(static_cast<nk_int64>(O.Size() + 1));
						O.PushBack(o);
						++m.ouverturesCourbes;
					}
				const double t = 2.0 * static_cast<double>(NK_PLAN_CADRE); // le montant, en demi-unités sur l'axe
				const double dt = t / rAxe;
				NkVector<double> T;
				const nk_int32 ns = NkPlanSegments(fin - debut);
				for (nk_int32 k = 0; k <= ns; ++k)
					T.PushBack(debut + (fin - debut) * static_cast<double>(k) / static_cast<double>(ns));
				const bool menuiserie = NkPlanMutationActive() != NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE;
				for (nk_size i = 0; i < O.Size(); ++i) {
					T.PushBack(O[i].t0);
					T.PushBack(O[i].t1);
					if (menuiserie && O[i].sorte != 3 && O[i].t1 - O[i].t0 > 2.0 * dt) {
						T.PushBack(O[i].t0 + dt);
						T.PushBack(O[i].t1 - dt);
					}
				}
				TrierAngles(T);
				NkVector<nk_int32> objM, objV, objB; // les objets de menuiserie, de verre, de vantail de chaque ouverture
				for (nk_size i = 0; i < O.Size(); ++i) {
					objM.PushBack(-1);
					objV.PushBack(-1);
					objB.PushBack(-1);
				}
				const NkPlanGenreBoite gm = NkPlanGenreBoite::NK_MENUISERIE;
				for (nk_size k = 0; k + 1 < T.Size(); ++k) {
					const double a = T[k], b = T[k + 1], mi = (a + b) / 2.0;
					nk_size io = O.Size();
					for (nk_size i = 0; i < O.Size(); ++i)
						if (O[i].t0 < mi && mi < O[i].t1)
							io = i;
					if (io == O.Size()) {
						Cellule(m, cx2, cy2, rAxe - e, rAxe + e, a, b, zb, zb + hauteur, NkPlanGenreBoite::NK_MUR, objetMur, rang);
						continue;
					}
					const OuvertureCourbe &o = O[io];
					// l'allège et le linteau : des morceaux du mur
					Cellule(m, cx2, cy2, rAxe - e, rAxe + e, a, b, zb, zb + o.bas, NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, objetMur, rang);
					Cellule(m, cx2, cy2, rAxe - e, rAxe + e, a, b, zb + o.haut, zb + hauteur, NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, objetMur, rang);
					if (!menuiserie || o.sorte == 3 || o.t1 - o.t0 <= 2.0 * dt || o.haut - o.bas <= 2 * static_cast<nk_int64>(t))
						continue;
					const double dC = static_cast<double>(NK_PLAN_CADRE_PROFONDEUR) < e ? static_cast<double>(NK_PLAN_CADRE_PROFONDEUR) : e;
					const double dV = static_cast<double>(NK_PLAN_VERRE) < e ? static_cast<double>(NK_PLAN_VERRE) : e;
					const double dB = static_cast<double>(NK_PLAN_VANTAIL) < e ? static_cast<double>(NK_PLAN_VANTAIL) : e;
					if (objM[io] < 0)
						objM[io] = Objet(m, prefixe + "courbe_menuiserie_" + o.nom, MatiereDe(kMatCadre));
					const nk_int64 z0 = zb + o.bas, z1 = zb + o.haut, ti = static_cast<nk_int64>(t);
					const bool montant = mi < o.t0 + dt || mi > o.t1 - dt;
					if (montant) {
						Cellule(m, cx2, cy2, rAxe - dC, rAxe + dC, a, b, z0, z1, gm, objM[io], rang);
						continue;
					}
					const bool porte = o.sorte != 0;
					Cellule(m, cx2, cy2, rAxe - dC, rAxe + dC, a, b, z1 - ti, z1, gm, objM[io], rang); // la traverse haute
					if (!porte)
						Cellule(m, cx2, cy2, rAxe - dC, rAxe + dC, a, b, z0, z0 + ti, gm, objM[io], rang); // l'appui
					const nk_int64 v0 = porte ? z0 : z0 + ti, v1 = z1 - ti;
					if (o.sorte == 2) {
						if (objB[io] < 0)
							objB[io] = Objet(m, prefixe + "courbe_vantail_" + o.nom, MatiereDe(kMatVantail));
						Cellule(m, cx2, cy2, rAxe - dB, rAxe + dB, a, b, v0, v1, gm, objB[io], rang);
					} else {
						if (objV[io] < 0)
							objV[io] = Objet(m, prefixe + "courbe_vitrage_" + o.nom, MatiereDe(kMatVerre));
						Cellule(m, cx2, cy2, rAxe - dV, rAxe + dV, a, b, v0, v1, NkPlanGenreBoite::NK_VITRAGE, objV[io], rang);
					}
				}
				(void)doc;
			}

			/// (FORMES-2) LES MURS D'UNE SALLE POLYGONALE, côté par côté, percés de leurs ouvertures (« cote k centre c ») :
			/// chaque côté est découpé, perpendiculairement à son axe, aux bords des ouvertures et de leurs montants ; les
			/// morceaux des bouts gardent les onglets des angles (NkPlanFormeContour). Au droit d'une ouverture : l'allège et
			/// le linteau, puis la menuiserie au milieu de l'épaisseur, comme MurCourbe (mêmes objets, mêmes noms, même
			/// rang dans la forme). Contre-épreuve « forme_poly_sans_ouverture » : les côtés restent pleins.
			void MurPoly(NkPlanMaquette &m, const NkPlanNiveau &n, const NkPlanForme &f, const NkString &prefixe, nk_int64 zb, nk_int64 hauteur,
						 nk_int64 e, nk_int32 objetMur, nk_int32 rang) {
				struct OuverturePoly {
					OuvertureCourbe o; // t0, t1 : les bornes sur l'axe du côté, en demi-unités depuis son premier sommet
					nk_int32 cote = 0;
				};
				NkVector<OuverturePoly> O;
				nk_int32 rangOuverture = 0;
				if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_POLY_SANS_OUVERTURE)
					for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
						const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[i];
						if (!(q.forme == f.id) || q.cote <= 0)
							continue;
						OuverturePoly p;
						p.cote = q.cote;
						p.o.t0 = 2.0 * static_cast<double>(q.centre) - static_cast<double>(q.largeur);
						p.o.t1 = 2.0 * static_cast<double>(q.centre) + static_cast<double>(q.largeur);
						if (q.porte) {
							p.o.bas = 0;
							p.o.haut = 2 * (q.hauteur > 0 ? q.hauteur : NK_PLAN_PORTE_HAUTEUR);
							const bool vitree = q.type == "baie" || q.type == "coulissante";
							const bool interieure = !q.vers.Empty() && !(q.vers == "dehors") && !(q.vers == f.id);
							p.o.sorte = vitree ? 1 : (interieure ? 3 : 2);
						} else {
							p.o.bas = 2 * q.allege;
							p.o.haut = 2 * (q.allege + q.hauteur);
							p.o.sorte = 0;
						}
						if (p.o.haut > hauteur)
							p.o.haut = hauteur;
						p.o.nom = f.id + "_" + NkString(q.porte ? "porte_" : "fenetre_") + EntierTexte(static_cast<nk_int64>(++rangOuverture));
						O.PushBack(p);
						++m.ouverturesCourbes;
					}
				NkVector<nk_int32> objM, objV, objB; // les objets de menuiserie, de verre, de vantail de chaque ouverture
				for (nk_size i = 0; i < O.Size(); ++i) {
					objM.PushBack(-1);
					objV.PushBack(-1);
					objB.PushBack(-1);
				}
				const double t = 2.0 * static_cast<double>(NK_PLAN_CADRE); // le montant, en demi-unités sur l'axe
				const bool menuiserie = NkPlanMutationActive() != NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE;
				const NkPlanGenreBoite gm = NkPlanGenreBoite::NK_MENUISERIE;
				const double ed = static_cast<double>(e);
				const double dC = static_cast<double>(NK_PLAN_CADRE_PROFONDEUR) < ed ? static_cast<double>(NK_PLAN_CADRE_PROFONDEUR) : ed;
				const double dV = static_cast<double>(NK_PLAN_VERRE) < ed ? static_cast<double>(NK_PLAN_VERRE) : ed;
				const double dB = static_cast<double>(NK_PLAN_VANTAIL) < ed ? static_cast<double>(NK_PLAN_VANTAIL) : ed;
				for (nk_int32 k = 1; k <= static_cast<nk_int32>(f.points.Size()); ++k) {
					NkPlanCotePoly c;
					if (!NkPlanPolyCote(f, k, e, c))
						continue;
					// les coupes, sur l'axe : les bords des ouvertures du côté et de leurs montants
					NkVector<double> S;
					for (nk_size i = 0; i < O.Size(); ++i) {
						if (O[i].cote != k)
							continue;
						S.PushBack(O[i].o.t0);
						S.PushBack(O[i].o.t1);
						if (menuiserie && O[i].o.sorte != 3 && O[i].o.t1 - O[i].o.t0 > 2.0 * t) {
							S.PushBack(O[i].o.t0 + t);
							S.PushBack(O[i].o.t1 - t);
						}
					}
					TrierAngles(S);
					// la tranche de la coupe s : du nu « d » (vers le dehors) ; les deux bouts sont les onglets
					auto morceau = [&](nk_size a, nk_size b, double d0, double d1, nk_int64 z0, nk_int64 z1, NkPlanGenreBoite g, nk_int32 ob) {
						// a, b : indices dans la suite « début, S..., fin » ; d0 < d1 : la tranche dans l'épaisseur
						NkVector<NkPlanPoint> q;
						const nk_size bout = S.Size() + 1;
						const bool plein = d0 <= -ed && d1 >= ed; // toute l'épaisseur : les bouts prennent les onglets
						if (a == 0 && plein)
							q.PushBack(c.coins[0]);
						else
							q.PushBack(NkPlanCotePoint(c, a == 0 ? c.sMin : S[a - 1], d1));
						if (b == bout && plein) {
							q.PushBack(c.coins[1]);
							q.PushBack(c.coins[2]);
						} else {
							q.PushBack(NkPlanCotePoint(c, b == bout ? c.sMax : S[b - 1], d1));
							q.PushBack(NkPlanCotePoint(c, b == bout ? c.sMax : S[b - 1], d0));
						}
						if (a == 0 && plein)
							q.PushBack(c.coins[3]);
						else
							q.PushBack(NkPlanCotePoint(c, a == 0 ? c.sMin : S[a - 1], d0));
						Prisme(m, q, z0, z1, g, ob, rang);
					};
					const nk_size fin = S.Size() + 1;
					for (nk_size a = 0; a < fin; ++a) {
						const nk_size b = a + 1;
						const double sa = a == 0 ? c.sMin : S[a - 1], sb = b == fin ? c.sMax : S[b - 1], mi = (sa + sb) / 2.0;
						nk_size io = O.Size();
						for (nk_size i = 0; i < O.Size(); ++i)
							if (O[i].cote == k && O[i].o.t0 < mi && mi < O[i].o.t1)
								io = i;
						if (io == O.Size()) {
							morceau(a, b, -ed, ed, zb, zb + hauteur, NkPlanGenreBoite::NK_MUR, objetMur);
							continue;
						}
						const OuvertureCourbe &o = O[io].o;
						// l'allège et le linteau : des morceaux du mur
						morceau(a, b, -ed, ed, zb, zb + o.bas, NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, objetMur);
						morceau(a, b, -ed, ed, zb + o.haut, zb + hauteur, NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, objetMur);
						if (!menuiserie || o.sorte == 3 || o.t1 - o.t0 <= 2.0 * t || o.haut - o.bas <= 2 * static_cast<nk_int64>(t))
							continue;
						if (objM[io] < 0)
							objM[io] = Objet(m, prefixe + "courbe_menuiserie_" + o.nom, MatiereDe(kMatCadre));
						const nk_int64 z0 = zb + o.bas, z1 = zb + o.haut, ti = static_cast<nk_int64>(t);
						if (mi < o.t0 + t || mi > o.t1 - t) { // un montant
							morceau(a, b, -dC, dC, z0, z1, gm, objM[io]);
							continue;
						}
						const bool porte = o.sorte != 0;
						morceau(a, b, -dC, dC, z1 - ti, z1, gm, objM[io]); // la traverse haute
						if (!porte)
							morceau(a, b, -dC, dC, z0, z0 + ti, gm, objM[io]); // l'appui
						const nk_int64 v0 = porte ? z0 : z0 + ti, v1 = z1 - ti;
						if (o.sorte == 2) {
							if (objB[io] < 0)
								objB[io] = Objet(m, prefixe + "courbe_vantail_" + o.nom, MatiereDe(kMatVantail));
							morceau(a, b, -dB, dB, v0, v1, gm, objB[io]);
						} else {
							if (objV[io] < 0)
								objV[io] = Objet(m, prefixe + "courbe_vitrage_" + o.nom, MatiereDe(kMatVerre));
							morceau(a, b, -dV, dV, v0, v1, NkPlanGenreBoite::NK_VITRAGE, objV[io]);
						}
					}
				}
			}

			/// (FORMES-2) LE MUR D'UNE SALLE SPHÉRIQUE : une demi-sphère creuse posée au sol (zb), de rayon d'axe « rAxe » et
			/// de demi-épaisseur « e » (demi-unités), en cellules entre deux méridiens et deux parallèles (des troncs de
			/// pyramide de sommet le centre, comme la coupole). Les bords des ouvertures et de leurs cadres sont des
			/// méridiens et des parallèles du découpage (le parallèle de la hauteur z passe à z sur l'axe du mur) ; au droit
			/// d'une ouverture : l'allège et le linteau dans le mur, la menuiserie au milieu de l'épaisseur, comme MurCourbe
			/// (mêmes objets, mêmes noms). Contre-épreuve « forme_sphere_aplatie » : les hauteurs sont divisées par deux.
			void MurSphere(NkPlanMaquette &m, const NkPlanNiveau &n, const NkPlanForme &f, const NkString &prefixe, nk_int64 zb, double rAxe, double e,
						   nk_int32 objetMur, nk_int32 rang) {
				const double cx2 = static_cast<double>(2 * f.cx), cy2 = static_cast<double>(2 * f.cy);
				const double aplat = NkPlanMutationActive() == NkPlanMutation::NK_FORME_SPHERE_APLATIE ? 0.5 : 1.0;
				const double tour = 2.0 * NK_PLAN_PI;
				// le départ du tour : le bord de la première ouverture, pour qu'aucune ne soit coupée en deux par le tour
				double debut = 0.0;
				for (nk_size k = 0; k < n.ouverturesCourbes.Size(); ++k)
					if (n.ouverturesCourbes[k].forme == f.id) {
						double t1;
						NkPlanOuvertureBornes(f, n.ouverturesCourbes[k], debut, t1);
						break;
					}
				NkVector<OuvertureCourbe> O;
				for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
					const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[i];
					if (!(q.forme == f.id))
						continue;
					OuvertureCourbe o;
					NkPlanOuvertureBornes(f, q, o.t0, o.t1);
					const double l = o.t1 - o.t0;
					while (o.t0 < debut - 1e-12)
						o.t0 += tour;
					while (o.t0 >= debut + tour - 1e-12)
						o.t0 -= tour;
					o.t1 = o.t0 + l;
					if (q.porte) {
						o.bas = 0;
						o.haut = 2 * (q.hauteur > 0 ? q.hauteur : NK_PLAN_PORTE_HAUTEUR);
						const bool vitree = q.type == "baie" || q.type == "coulissante";
						const bool interieure = !q.vers.Empty() && !(q.vers == "dehors") && !(q.vers == f.id);
						o.sorte = vitree ? 1 : (interieure ? 3 : 2);
					} else {
						o.bas = 2 * q.allege;
						o.haut = 2 * (q.allege + q.hauteur);
						o.sorte = 0;
					}
					o.nom = f.id + "_" + NkString(q.porte ? "porte_" : "fenetre_") + EntierTexte(static_cast<nk_int64>(O.Size() + 1));
					O.PushBack(o);
					++m.ouverturesCourbes;
				}
				const double t = 2.0 * static_cast<double>(NK_PLAN_CADRE); // le montant, en demi-unités sur l'axe
				const double dt = t / rAxe;
				const bool menuiserie = NkPlanMutationActive() != NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE;
				auto phi = [&](double z) { return NkPlanAsin(z / rAxe); }; // le parallèle qui passe à z sur l'axe
				// les méridiens et les parallèles du découpage
				NkVector<double> T, F;
				for (nk_int32 k = 0; k <= NK_PLAN_SEGMENTS_TOUR; ++k)
					T.PushBack(debut + tour * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR));
				const nk_int32 P = NK_PLAN_SEGMENTS_TOUR / 4;
				for (nk_int32 j = 0; j <= P; ++j)
					F.PushBack(j == P ? NK_PLAN_PI / 2.0 : NK_PLAN_PI / 2.0 * static_cast<double>(j) / static_cast<double>(P));
				for (nk_size i = 0; i < O.Size(); ++i) {
					T.PushBack(O[i].t0);
					T.PushBack(O[i].t1);
					F.PushBack(phi(static_cast<double>(O[i].bas)));
					F.PushBack(phi(static_cast<double>(O[i].haut)));
					if (menuiserie && O[i].sorte != 3 && O[i].t1 - O[i].t0 > 2.0 * dt) {
						T.PushBack(O[i].t0 + dt);
						T.PushBack(O[i].t1 - dt);
						F.PushBack(phi(static_cast<double>(O[i].haut) - t));
						if (O[i].sorte == 0)
							F.PushBack(phi(static_cast<double>(O[i].bas) + t));
					}
				}
				TrierAngles(T);
				TrierAngles(F);
				auto cellule = [&](double r0, double r1, double ta, double tb, double pa, double pb, NkPlanGenreBoite g, nk_int32 ob) {
					NkPlanSolide s;
					auto point = [&](double r, double th, double ph) {
						return Sommet(s, NkPlanArrondi(cx2 + r * NkPlanCos(ph) * NkPlanCos(th)), NkPlanArrondi(cy2 + r * NkPlanCos(ph) * NkPlanSin(th)),
									  zb + NkPlanArrondi(r * NkPlanSin(ph) * aplat));
					};
					const nk_int32 o0 = point(r1, ta, pa), o1 = point(r1, tb, pa), o2 = point(r1, tb, pb), o3 = point(r1, ta, pb);
					const nk_int32 i0 = point(r0, ta, pa), i1 = point(r0, tb, pa), i2 = point(r0, tb, pb), i3 = point(r0, ta, pb);
					Face4(s, o0, o1, o2, o3);
					Face4(s, i0, i1, i2, i3);
					Face4(s, o0, o1, i1, i0);
					Face4(s, o1, o2, i2, i1);
					Face4(s, o2, o3, i3, i2);
					Face4(s, o3, o0, i0, i3);
					Poser(m, s, g, ob, rang);
				};
				NkVector<nk_int32> objM, objV, objB; // les objets de menuiserie, de verre, de vantail de chaque ouverture
				for (nk_size i = 0; i < O.Size(); ++i) {
					objM.PushBack(-1);
					objV.PushBack(-1);
					objB.PushBack(-1);
				}
				const NkPlanGenreBoite gm = NkPlanGenreBoite::NK_MENUISERIE;
				const double dC = static_cast<double>(NK_PLAN_CADRE_PROFONDEUR) < e ? static_cast<double>(NK_PLAN_CADRE_PROFONDEUR) : e;
				const double dV = static_cast<double>(NK_PLAN_VERRE) < e ? static_cast<double>(NK_PLAN_VERRE) : e;
				const double dB = static_cast<double>(NK_PLAN_VANTAIL) < e ? static_cast<double>(NK_PLAN_VANTAIL) : e;
				for (nk_size k = 0; k + 1 < T.Size(); ++k)
					for (nk_size j = 0; j + 1 < F.Size(); ++j) {
						const double ta = T[k], tb = T[k + 1], pa = F[j], pb = F[j + 1], mt = (ta + tb) / 2.0;
						const double mz = rAxe * NkPlanSin((pa + pb) / 2.0); // la hauteur du milieu, sur l'axe
						nk_size io = O.Size();
						for (nk_size i = 0; i < O.Size(); ++i)
							if (O[i].t0 < mt && mt < O[i].t1)
								io = i;
						if (io == O.Size()) {
							cellule(rAxe - e, rAxe + e, ta, tb, pa, pb, NkPlanGenreBoite::NK_MUR, objetMur);
							continue;
						}
						const OuvertureCourbe &o = O[io];
						if (mz < static_cast<double>(o.bas) || mz > static_cast<double>(o.haut)) { // l'allège, le linteau
							cellule(rAxe - e, rAxe + e, ta, tb, pa, pb, NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, objetMur);
							continue;
						}
						if (!menuiserie || o.sorte == 3 || o.t1 - o.t0 <= 2.0 * dt || static_cast<double>(o.haut - o.bas) <= 2.0 * t)
							continue;
						if (objM[io] < 0)
							objM[io] = Objet(m, prefixe + "courbe_menuiserie_" + o.nom, MatiereDe(kMatCadre));
						if (mt < o.t0 + dt || mt > o.t1 - dt) { // un montant
							cellule(rAxe - dC, rAxe + dC, ta, tb, pa, pb, gm, objM[io]);
							continue;
						}
						const bool porte = o.sorte != 0;
						if (mz > static_cast<double>(o.haut) - t || (!porte && mz < static_cast<double>(o.bas) + t)) { // traverse, appui
							cellule(rAxe - dC, rAxe + dC, ta, tb, pa, pb, gm, objM[io]);
							continue;
						}
						if (o.sorte == 2) {
							if (objB[io] < 0)
								objB[io] = Objet(m, prefixe + "courbe_vantail_" + o.nom, MatiereDe(kMatVantail));
							cellule(rAxe - dB, rAxe + dB, ta, tb, pa, pb, gm, objB[io]);
						} else {
							if (objV[io] < 0)
								objV[io] = Objet(m, prefixe + "courbe_vitrage_" + o.nom, MatiereDe(kMatVerre));
							cellule(rAxe - dV, rAxe + dV, ta, tb, pa, pb, NkPlanGenreBoite::NK_VITRAGE, objV[io]);
						}
					}
			}

			/// (FORMES-2) UN BORD LIBRE : un morceau de côté d'une pièce qui donne sur « dehors » à son niveau (aucune pièce
			/// du niveau de l'autre côté). Demi-unités : la ligne (le y d'un côté parallèle à x, sinon le x) et le morceau
			/// [a, b] le long du côté ; la pièce (son rang dans le niveau).
			struct BordLibre {
				bool selonX = true;
				nk_int64 ligne = 0, a = 0, b = 0;
				nk_int32 piece = -1;
				nk_int64 dehors = 1; ///< le sens du dehors sur l'axe perpendiculaire (+1 ou -1)
			};
			/// Les bords libres de la pièce « ip ». Un morceau n'est gardé que si le point pris « retrait + 1 » demi-unités
			/// en dedans n'est dans aucun des rectangles « couverts » (demi-unités), dont les bords découpent aussi les côtés.
			void BordsLibres(const NkPlanNiveau &n, nk_size ip, const NkVector<NkPlanRect> &couverts, nk_int64 retrait, NkVector<BordLibre> &sortie) {
				const NkPlanPiece &q = n.pieces[ip];
				auto dansUnePiece = [&n](nk_int64 x2, nk_int64 y2) {
					for (nk_size i = 0; i < n.pieces.Size(); ++i)
						for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
							const NkPlanRect &r = n.pieces[i].rects[k];
							if (2 * r.x0 < x2 && x2 < 2 * r.x1 && 2 * r.y0 < y2 && y2 < 2 * r.y1)
								return true;
						}
					return false;
				};
				auto couvert = [&couverts](nk_int64 x2, nk_int64 y2) {
					for (nk_size i = 0; i < couverts.Size(); ++i) {
						const NkPlanRect &r = couverts[i];
						if (r.x0 < x2 && x2 < r.x1 && r.y0 < y2 && y2 < r.y1)
							return true;
					}
					return false;
				};
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					const NkPlanRect R{2 * q.rects[k].x0, 2 * q.rects[k].y0, 2 * q.rects[k].x1, 2 * q.rects[k].y1};
					for (int cote = 0; cote < 4; ++cote) { // 0 sud, 1 nord, 2 ouest, 3 est
						const bool selonX = cote < 2;
						const nk_int64 ligne = cote == 0 ? R.y0 : (cote == 1 ? R.y1 : (cote == 2 ? R.x0 : R.x1));
						const nk_int64 pas = cote == 0 || cote == 2 ? -1 : 1; // vers le dehors
						const nk_int64 a0 = selonX ? R.x0 : R.y0, a1 = selonX ? R.x1 : R.y1;
						NkVector<nk_int64> C;
						C.PushBack(a0);
						C.PushBack(a1);
						auto ajouter = [&](nk_int64 v) {
							if (a0 < v && v < a1)
								C.PushBack(v);
						};
						for (nk_size i = 0; i < n.pieces.Size(); ++i)
							for (nk_size j = 0; j < n.pieces[i].rects.Size(); ++j) {
								const NkPlanRect &r = n.pieces[i].rects[j];
								ajouter(2 * (selonX ? r.x0 : r.y0));
								ajouter(2 * (selonX ? r.x1 : r.y1));
							}
						for (nk_size i = 0; i < couverts.Size(); ++i) {
							ajouter(selonX ? couverts[i].x0 : couverts[i].y0);
							ajouter(selonX ? couverts[i].x1 : couverts[i].y1);
						}
						TrierUniques(C);
						bool ouvert = false;
						BordLibre courant;
						for (nk_size i = 0; i + 1 < C.Size(); ++i) {
							const nk_int64 mi = (C[i] + C[i + 1]) / 2;
							const nk_int64 dx = ligne + pas, di = ligne - pas * (retrait + 1);
							const bool libre = !dansUnePiece(selonX ? mi : dx, selonX ? dx : mi) && !couvert(selonX ? mi : di, selonX ? di : mi);
							if (libre && ouvert)
								courant.b = C[i + 1];
							else if (libre) {
								courant.selonX = selonX;
								courant.ligne = ligne;
								courant.a = C[i];
								courant.b = C[i + 1];
								courant.piece = static_cast<nk_int32>(ip);
								courant.dehors = pas;
								ouvert = true;
							} else if (ouvert) {
								sortie.PushBack(courant);
								ouvert = false;
							}
						}
						if (ouvert)
							sortie.PushBack(courant);
					}
				}
			}
			/// Pose des bords libres en boîtes de demi-épaisseur « g » (demi-unités), de z0 à z1, dans l'objet de leur pièce.
			/// Aux angles, le bord parallèle à x prend le coin (prolongé de g) et le bord parallèle à y s'arrête avant
			/// (raccourci de g) : ni trou ni recouvrement, et le volume vaut la longueur des bords × 2 g × la hauteur.
			/// « dedans » (les garde-corps) : la boîte, d'épaisseur t = 2 g, va du bord VERS L'INTÉRIEUR (sa face extérieure sur
			/// le bord : rien ne dépasse le nez de la dalle). À un angle saillant, le bord parallèle à x garde sa longueur et
			/// le bord parallèle à y est raccourci de t ; à un angle rentrant, le bord parallèle à x est prolongé de t et le
			/// bord parallèle à y garde sa longueur. Volume : (longueur - t × saillants + t × rentrants) × t × hauteur.
			/// (Premier essai : les garde-corps sur l'axe du bord, comme les acrotères ; sur une terrasse sans mur dessous
			/// ils dépassaient la dalle de 2,5 cm, que le contrôle des façades d'un plan réel a relevés.)
			void PoserBords(NkPlanMaquette &m, const NkVector<BordLibre> &B, nk_int64 g, nk_int64 z0, nk_int64 z1, NkPlanGenreBoite genre,
							const NkVector<nk_int32> &objetDe, nk_int32 rang, bool dedans = false) {
				if (dedans) {
					const nk_int64 t = 2 * g;
					// le bord de l'autre sens qui a un bout au point (x, y), ou -1
					auto autre = [&B](nk_int64 x, nk_int64 y, bool parallelesX) {
						for (nk_size i = 0; i < B.Size(); ++i) {
							if (B[i].selonX != parallelesX)
								continue;
							const nk_int64 xa = B[i].selonX ? B[i].a : B[i].ligne, ya = B[i].selonX ? B[i].ligne : B[i].a;
							const nk_int64 xb = B[i].selonX ? B[i].b : B[i].ligne, yb = B[i].selonX ? B[i].ligne : B[i].b;
							if ((xa == x && ya == y) || (xb == x && yb == y))
								return static_cast<nk_int32>(i);
						}
						return -1;
					};
					for (nk_size i = 0; i < B.Size(); ++i) {
						const BordLibre &l = B[i];
						const nk_int32 ob = objetDe[static_cast<nk_size>(l.piece)];
						if (ob < 0)
							continue;
						const nk_int64 p0 = l.dehors > 0 ? l.ligne - t : l.ligne, p1 = l.dehors > 0 ? l.ligne : l.ligne + t; // vers le dedans
						nk_int64 a = l.a, b = l.b;
						for (int bout = 0; bout < 2; ++bout) {
							const nk_int64 e = bout == 0 ? l.a : l.b, sens = bout == 0 ? 1 : -1; // le sens du bord depuis ce bout
							const nk_int32 k = l.selonX ? autre(e, l.ligne, false) : autre(l.ligne, e, true);
							if (k < 0)
								continue;
							const bool saillant = sens == -B[static_cast<nk_size>(k)].dehors; // le bord part vers le dedans de l'autre
							if (l.selonX && !saillant)
								(bout == 0 ? a : b) -= sens * t;
							else if (!l.selonX && saillant)
								(bout == 0 ? a : b) += sens * t;
						}
						if (b <= a)
							continue;
						if (l.selonX)
							Boite(m, a, p0, z0, b, p1, z1, genre, ob, rang);
						else
							Boite(m, p0, a, z0, p1, b, z1, genre, ob, rang);
					}
					return;
				}
				auto coin = [&B](nk_int64 x, nk_int64 y, bool parallelesX) {
					for (nk_size i = 0; i < B.Size(); ++i) {
						if (B[i].selonX != parallelesX)
							continue;
						const nk_int64 xa = B[i].selonX ? B[i].a : B[i].ligne, ya = B[i].selonX ? B[i].ligne : B[i].a;
						const nk_int64 xb = B[i].selonX ? B[i].b : B[i].ligne, yb = B[i].selonX ? B[i].ligne : B[i].b;
						if ((xa == x && ya == y) || (xb == x && yb == y))
							return true;
					}
					return false;
				};
				for (nk_size i = 0; i < B.Size(); ++i) {
					const BordLibre &l = B[i];
					const nk_int32 ob = objetDe[static_cast<nk_size>(l.piece)];
					if (ob < 0)
						continue;
					if (l.selonX) {
						const nk_int64 a = l.a - (coin(l.a, l.ligne, false) ? g : 0), b = l.b + (coin(l.b, l.ligne, false) ? g : 0);
						Boite(m, a, l.ligne - g, z0, b, l.ligne + g, z1, genre, ob, rang);
					} else {
						const nk_int64 a = l.a + (coin(l.ligne, l.a, true) ? g : 0), b = l.b - (coin(l.ligne, l.b, true) ? g : 0);
						if (b > a)
							Boite(m, l.ligne - g, a, z0, l.ligne + g, b, z1, genre, ob, rang);
					}
				}
			}

			/// Un point est-il dans une salle (sur son contour d'axe) ?
			bool DansSalle(const NkPlanForme &f, nk_int64 x2, nk_int64 y2) {
				NkVector<NkPlanPoint> c;
				NkPlanFormeContour(f, 0, c);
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
			NkPlanPoint CentreSalle(const NkPlanForme &f) {
				if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE)
					return NkPlanPoint{2 * f.cx, 2 * f.cy};
				nk_int64 sx = 0, sy = 0;
				for (nk_size i = 0; i < f.points.Size(); ++i) {
					sx += 2 * f.points[i].x;
					sy += 2 * f.points[i].y;
				}
				const nk_int64 n = static_cast<nk_int64>(f.points.Size() > 0 ? f.points.Size() : 1);
				return NkPlanPoint{sx / n, sy / n};
			}

			/// La trémie d'un escalier tournant dans le sol du niveau du dessus : les marches dont le dessus monte à moins
			/// de 2,30 m sous le sol d'arrivée (2,10 m d'échappée plus la dalle) sont dégagées, de l'axe au rayon extérieur.
			/// Rend faux si l'escalier n'en demande pas ; sinon ses bornes angulaires (ta < tb) et son rayon (demi-unités).
			bool Tremie(const NkPlanForme &s, nk_int64 hEtage, double &ta, double &tb, double &rayon) {
				const double sens = NkPlanMutationActive() == NkPlanMutation::NK_FORME_ESCALIER_SENS_IGNORE && s.a1 < 0 ? -1.0 : 1.0;
				const double balayage = NkPlanRadians(s.a1) * sens, depart = NkPlanRadians(s.a0);
				nk_int32 k0 = s.marches;
				for (nk_int32 k = 0; k < s.marches; ++k)
					if (static_cast<double>(hEtage) * static_cast<double>(k + 1) / static_cast<double>(s.marches) > static_cast<double>(hEtage - 23000)) {
						k0 = k;
						break;
					}
				if (k0 >= s.marches)
					return false;
				const double u = depart + balayage * static_cast<double>(k0) / static_cast<double>(s.marches), v = depart + balayage;
				ta = u < v ? u : v;
				tb = u < v ? v : u;
				rayon = static_cast<double>(2 * s.r2);
				return true;
			}

			/// LES FORMES d'un niveau (version 3), et les marches de ses escaliers droits.
			void Formes(NkPlanMaquette &m, const NkPlanDocument &doc, const NkPlanBatiment &bat, nk_size in, const NkVector<NkPlanMurDeduit> &M,
						const NkString &prefixe, nk_int64 zb, nk_int64 sousDalle, nk_int32 rang) {
				const NkPlanNiveau &n = bat.niveaux[in];
				const nk_int64 H = 2 * n.h;
				// 1. les marches des escaliers droits, sur la volée du dessin : des blocs pleins posés sur le sol, la k-ième
				// monte à (k + 1) / marches de la hauteur d'étage (première version, avant le 23/12 au soir : aucune marche)
				if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_MARCHES_ABSENTES)
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						if (!(q.type == "escalier") && !(q.type == "escalier_ext"))
							continue;
						NkPlanRect R;
						bool longY = false, versPlus = true;
						if (!NkPlanVoleeDroite(doc, n, M, q, R, longY, versPlus))
							continue;
						const nk_int64 nm = NkPlanMarchesDroites(n);
						const nk_int32 ob = Objet(m, prefixe + "marches_" + q.id, MatiereDe(kMatMarche));
						const nk_int64 lo = 2 * (longY ? R.y0 : R.x0), hi = 2 * (longY ? R.y1 : R.x1), course = hi - lo;
						for (nk_int64 k = 0; k < nm; ++k) {
							const nk_int64 a = versPlus ? lo + course * k / nm : hi - course * (k + 1) / nm;
							const nk_int64 b = versPlus ? lo + course * (k + 1) / nm : hi - course * k / nm;
							const nk_int64 z1 = zb + H * (k + 1) / nm;
							if (longY)
								Boite(m, 2 * R.x0, a, zb, 2 * R.x1, b, z1, NkPlanGenreBoite::NK_MARCHE, ob, rang);
							else
								Boite(m, a, 2 * R.y0, zb, b, 2 * R.y1, z1, NkPlanGenreBoite::NK_MARCHE, ob, rang);
						}
					}
				// les niveaux posés sur celui-ci, et celui du dessous (les trémies des escaliers tournants)
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanForme &f = n.formes[i];
					const double cx2 = static_cast<double>(2 * f.cx), cy2 = static_cast<double>(2 * f.cy);
					const NkString nomObjet = prefixe + "forme_" + f.id;
					switch (f.genre) {
						case NkPlanGenreForme::NK_SALLE_CERCLE:
						case NkPlanGenreForme::NK_SALLE_POLY: {
							const nk_int64 e = NkPlanFormeEpaisseur(doc, f); // la demi-épaisseur, en demi-unités
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatMur));
							if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE) {
								// le départ du tour : le bord d'une ouverture, pour qu'aucune ne soit coupée en deux par le tour
								double debut = 0.0;
								for (nk_size k = 0; k < n.ouverturesCourbes.Size(); ++k)
									if (n.ouverturesCourbes[k].forme == f.id) {
										double t0, t1;
										NkPlanOuvertureBornes(f, n.ouverturesCourbes[k], t0, t1);
										debut = t0;
										break;
									}
								// (FORMES-2) une salle sphérique : la demi-sphère posée au sol, qui la couvre aussi
								if (f.sphere)
									MurSphere(m, n, f, prefixe, zb, static_cast<double>(2 * NkPlanFormeRayon(f)), static_cast<double>(e), om, rang);
								else
									MurCourbe(m, doc, n, f, prefixe, zb, H, static_cast<double>(2 * NkPlanFormeRayon(f)), static_cast<double>(e), debut,
											  debut + 2.0 * NK_PLAN_PI, om, rang);
							} else {
								// (FORMES-2) un mur par côté, percé de ses ouvertures : MurPoly. Avant (côtés toujours pleins) :
								// NkVector<NkPlanPoint> dehors, dedans;
								// NkPlanFormeContour(f, -e, dehors);
								// NkPlanFormeContour(f, e, dedans);
								// for (nk_size k = 0; k < dehors.Size(); ++k) {
								//	const nk_size j = (k + 1) % dehors.Size();
								//	NkVector<NkPlanPoint> q;
								//	q.PushBack(dehors[k]);
								//	q.PushBack(dehors[j]);
								//	q.PushBack(dedans[j]);
								//	q.PushBack(dedans[k]);
								//	Prisme(m, q, zb, zb + H, NkPlanGenreBoite::NK_MUR, om, rang);
								// }
								MurPoly(m, n, f, prefixe, zb, H, e, om, rang);
							}
							// le sol (au nu intérieur), percé de la trémie d'un escalier tournant du niveau du dessous
							NkVector<NkPlanPoint> sol;
							NkPlanFormeSol(doc, f, sol);
							const nk_int32 os = Objet(m, prefixe + "sol_" + f.id, MatiereSolDe(doc, f.type, f.matiere));
							double ta = 0.0, tb = 0.0, rt = 0.0;
							bool tremie = false;
							for (nk_size j = 0; j < bat.niveaux.Size() && !tremie; ++j) {
								const NkPlanNiveau &v = bat.niveaux[j];
								if (j == in || v.z + v.h != n.z)
									continue;
								for (nk_size k = 0; k < v.formes.Size() && !tremie; ++k)
									if (v.formes[k].genre == NkPlanGenreForme::NK_ESCALIER_TOURNANT && NkPlanMutationActive() != NkPlanMutation::NK_FORME_TREMIE_ABSENTE &&
										DansSalle(f, 2 * v.formes[k].cx, 2 * v.formes[k].cy) && Tremie(v.formes[k], v.h, ta, tb, rt)) {
										tremie = true;
										// la trémie est centrée sur l'escalier ; la salle ronde, sur le même centre (sinon pas de trémie)
										if (f.genre != NkPlanGenreForme::NK_SALLE_CERCLE || v.formes[k].cx != f.cx || v.formes[k].cy != f.cy)
											tremie = false;
									}
							}
							if (!tremie)
								Prisme(m, sol, zb - 2 * NK_PLAN_DALLE, zb, NkPlanGenreBoite::NK_SOL, os, rang);
							else {
								// des secteurs : ceux de la trémie gardent seulement leur part au-delà du rayon de l'escalier
								const double rs = static_cast<double>(2 * NkPlanFormeRayon(f) - e);
								NkVector<double> T;
								for (nk_int32 k = 0; k <= NK_PLAN_SEGMENTS_TOUR; ++k)
									T.PushBack(2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR));
								const bool toutLeTour = tb - ta >= 2.0 * NK_PLAN_PI - 1e-9;
								if (!toutLeTour) {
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
								TrierAngles(T);
								for (nk_size k = 0; k + 1 < T.Size(); ++k) {
									const double mi = (T[k] + T[k + 1]) / 2.0;
									const bool dans = toutLeTour || (mi > ta && mi < tb) || (mi + 2.0 * NK_PLAN_PI > ta && mi + 2.0 * NK_PLAN_PI < tb);
									if (!dans)
										Cellule(m, cx2, cy2, 0.0, rs, T[k], T[k + 1], zb - 2 * NK_PLAN_DALLE, zb, NkPlanGenreBoite::NK_SOL, os, rang);
									else if (rt < rs)
										Cellule(m, cx2, cy2, rt, rs, T[k], T[k + 1], zb - 2 * NK_PLAN_DALLE, zb, NkPlanGenreBoite::NK_SOL, os, rang);
								}
							}
							// le toit (une dalle), si la salle est fermée et que rien ne se pose sur elle au niveau du dessus
							// (FORMES-2) une salle sphérique n'en a pas : sa demi-sphère la couvre
							if (!NkPlanTypeOuvert(doc, f.type) && !f.sphere) {
								const NkPlanPoint c = CentreSalle(f);
								bool dessus = false;
								for (nk_size j = 0; j < bat.niveaux.Size() && !dessus; ++j) {
									const NkPlanNiveau &v = bat.niveaux[j];
									if (j == in || v.z != n.z + n.h)
										continue;
									for (nk_size k = 0; k < v.formes.Size() && !dessus; ++k)
										dessus = (v.formes[k].genre == NkPlanGenreForme::NK_SALLE_CERCLE || v.formes[k].genre == NkPlanGenreForme::NK_SALLE_POLY) &&
												 DansSalle(v.formes[k], c.x, c.y);
									for (nk_size k = 0; k < v.pieces.Size() && !dessus; ++k)
										for (nk_size r = 0; r < v.pieces[k].rects.Size(); ++r) {
											const NkPlanRect &a = v.pieces[k].rects[r];
											if (2 * a.x0 < c.x && c.x < 2 * a.x1 && 2 * a.y0 < c.y && c.y < 2 * a.y1)
												dessus = true;
										}
								}
								if (!dessus)
									Prisme(m, sol, zb + H - 2 * NK_PLAN_DALLE, zb + H, NkPlanGenreBoite::NK_PLAFOND,
										   Objet(m, prefixe + "toit_" + f.id, MatiereDe(kMatToit)), rang);
							}
							break;
						}
						case NkPlanGenreForme::NK_MUR_ARC: {
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatMur));
							MurCourbe(m, doc, n, f, prefixe, zb, H, static_cast<double>(2 * f.r), static_cast<double>(NkPlanFormeEpaisseur(doc, f)),
									  NkPlanRadians(f.a0), NkPlanRadians(f.a1), om, rang);
							break;
						}
						case NkPlanGenreForme::NK_COLONNE: {
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatColonne));
							const nk_int64 h = f.hauteur > 0 ? 2 * f.hauteur : sousDalle;
							NkVector<NkPlanPoint> base;
							if (NkPlanMutationActive() == NkPlanMutation::NK_FORME_COLONNE_CARREE) {
								const nk_int64 r = 2 * f.r;
								base.PushBack(NkPlanPoint{2 * f.cx - r, 2 * f.cy - r});
								base.PushBack(NkPlanPoint{2 * f.cx + r, 2 * f.cy - r});
								base.PushBack(NkPlanPoint{2 * f.cx + r, 2 * f.cy + r});
								base.PushBack(NkPlanPoint{2 * f.cx - r, 2 * f.cy + r});
							} else
								for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k)
									base.PushBack(Polaire(cx2, cy2, static_cast<double>(2 * f.r),
														  2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR)));
							Prisme(m, base, zb, zb + h, NkPlanGenreBoite::NK_COLONNE, om, rang);
							break;
						}
						case NkPlanGenreForme::NK_COUPOLE: {
							// une demi-sphère creuse posée sur le haut du niveau : des cellules entre deux méridiens et deux
							// parallèles, chacune un tronc de pyramide de sommet le centre (convexe)
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatCoupole));
							const double R = static_cast<double>(2 * f.r), ri = R - static_cast<double>(2 * NkPlanFormeEpaisseur(doc, f));
							const double aplat = NkPlanMutationActive() == NkPlanMutation::NK_FORME_COUPOLE_APLATIE ? 0.5 : 1.0;
							const nk_int32 P = NK_PLAN_SEGMENTS_TOUR / 4; // parallèles : le même pas que les méridiens
							const nk_int64 z0 = zb + H;
							auto point = [&](NkPlanSolide &s, double r, double th, double ph) {
								return Sommet(s, NkPlanArrondi(cx2 + r * NkPlanCos(ph) * NkPlanCos(th)), NkPlanArrondi(cy2 + r * NkPlanCos(ph) * NkPlanSin(th)),
											  z0 + NkPlanArrondi(r * NkPlanSin(ph) * aplat));
							};
							for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k)
								for (nk_int32 j = 0; j < P; ++j) {
									const double t0 = 2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR);
									const double t1 = 2.0 * NK_PLAN_PI * static_cast<double>(k + 1) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR);
									const double p0 = NK_PLAN_PI / 2.0 * static_cast<double>(j) / static_cast<double>(P);
									const double p1 = j + 1 == P ? NK_PLAN_PI / 2.0 : NK_PLAN_PI / 2.0 * static_cast<double>(j + 1) / static_cast<double>(P);
									NkPlanSolide s;
									const nk_int32 o0 = point(s, R, t0, p0), o1 = point(s, R, t1, p0), o2 = point(s, R, t1, p1), o3 = point(s, R, t0, p1);
									const nk_int32 i0 = point(s, ri, t0, p0), i1 = point(s, ri, t1, p0), i2 = point(s, ri, t1, p1), i3 = point(s, ri, t0, p1);
									Face4(s, o0, o1, o2, o3);
									Face4(s, i0, i1, i2, i3);
									Face4(s, o0, o1, i1, i0);
									Face4(s, o1, o2, i2, i1);
									Face4(s, o2, o3, i3, i2);
									Face4(s, o3, o0, i0, i3);
									Poser(m, s, NkPlanGenreBoite::NK_TOITURE, om, rang);
								}
							break;
						}
						case NkPlanGenreForme::NK_TOIT_VOUTE: {
							// (FORMES-2) LA VOÛTE EN BERCEAU : un demi-cylindre creux d'axe parallèle au « faitage », posé sur
							// le haut des murs (z0) ; son extrados naît sur le NU EXTÉRIEUR des murs longs (rayon extérieur =
							// la demi-portée hors tout), son intrados « ep » plus bas (0,20 m par défaut). Elle se prolonge au-delà
							// des murs de bout du débord (au moins la demi-épaisseur des murs). Deux TYMPANS maçonnés (matière des
							// murs, objet « pignon_<id> ») ferment les bouts : des demi-disques de rayon l'intrados, sur
							// l'épaisseur du mur de chaque bout. Contre-épreuves : « forme_voute_aplatie » (hauteurs divisées par
							// deux), « forme_voute_sans_tympan ».
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatCoupole));
							const nk_int64 eM = doc.murExt, z0 = zb + H;
							const bool selonX = f.faitage == NkPlanSens::NK_H; // l'axe de la voûte, parallèle à x
							const nk_int64 A0 = (selonX ? 2 * f.rect.y0 : 2 * f.rect.x0) - eM, A1 = (selonX ? 2 * f.rect.y1 : 2 * f.rect.x1) + eM;
							const nk_int64 prolonge = 2 * f.debord > eM ? 2 * f.debord : eM;
							const nk_int64 B0 = (selonX ? 2 * f.rect.x0 : 2 * f.rect.y0) - prolonge, B1 = (selonX ? 2 * f.rect.x1 : 2 * f.rect.y1) + prolonge;
							const double ro = static_cast<double>(A1 - A0) / 2.0, am = static_cast<double>(A0 + A1) / 2.0;
							const double ri = ro - static_cast<double>(2 * (f.epaisseur > 0 ? f.epaisseur : NK_PLAN_DALLE));
							const double aplat = NkPlanMutationActive() == NkPlanMutation::NK_FORME_VOUTE_APLATIE ? 0.5 : 1.0;
							const nk_int32 nh = NkPlanSegments(NK_PLAN_PI);
							// le point à l'abscisse « b » de l'axe, au rayon r, à l'angle ph (0 : côté A1, pi : côté A0)
							auto point = [&](NkPlanSolide &s, nk_int64 b, double r, double ph) {
								const nk_int64 a = NkPlanArrondi(am + r * NkPlanCos(ph)), z = z0 + NkPlanArrondi(r * NkPlanSin(ph) * aplat);
								return selonX ? Sommet(s, b, a, z) : Sommet(s, a, b, z);
							};
							for (nk_int32 k = 0; k < nh; ++k) {
								const double pa = NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(nh);
								const double pb = k + 1 == nh ? NK_PLAN_PI : NK_PLAN_PI * static_cast<double>(k + 1) / static_cast<double>(nh);
								NkPlanSolide s;
								const nk_int32 o0 = point(s, B0, ro, pa), o1 = point(s, B0, ro, pb), i1 = point(s, B0, ri, pb), i0 = point(s, B0, ri, pa);
								const nk_int32 p0 = point(s, B1, ro, pa), p1 = point(s, B1, ro, pb), j1 = point(s, B1, ri, pb), j0 = point(s, B1, ri, pa);
								Face4(s, o0, o1, i1, i0);
								Face4(s, p0, p1, j1, j0);
								Face4(s, o0, o1, p1, p0);
								Face4(s, i0, i1, j1, j0);
								Face4(s, o0, i0, j0, p0);
								Face4(s, o1, i1, j1, p1);
								Poser(m, s, NkPlanGenreBoite::NK_TOITURE, om, rang);
							}
							if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_VOUTE_SANS_TYMPAN) {
								const nk_int32 og = Objet(m, prefixe + "pignon_" + f.id, MatiereDe(kMatMur));
								for (int bout = 0; bout < 2; ++bout) {
									const nk_int64 ligne = selonX ? 2 * (bout == 0 ? f.rect.x0 : f.rect.x1) : 2 * (bout == 0 ? f.rect.y0 : f.rect.y1);
									NkPlanSolide g;
									NkVector<nk_int32> faceA, faceB;
									for (nk_int32 k = 0; k <= nh; ++k) {
										const double ph = k == nh ? NK_PLAN_PI : NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(nh);
										faceA.PushBack(point(g, ligne - eM, ri, ph));
										faceB.PushBack(point(g, ligne + eM, ri, ph));
									}
									Face(g, faceA);
									Face(g, faceB);
									for (nk_int32 k = 0; k <= nh; ++k) {
										const nk_size a = static_cast<nk_size>(k), b = static_cast<nk_size>(k == nh ? 0 : k + 1);
										Face4(g, faceA[a], faceA[b], faceB[b], faceB[a]); // le dernier : le diamètre, sur le haut du mur
									}
									Poser(m, g, NkPlanGenreBoite::NK_MUR, og, rang);
								}
							}
							break;
						}
						case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
						case NkPlanGenreForme::NK_TOIT_QUATRE_PANS: {
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatTuile));
							const nk_int64 X0 = 2 * (f.rect.x0 - f.debord), Y0 = 2 * (f.rect.y0 - f.debord);
							const nk_int64 X1 = 2 * (f.rect.x1 + f.debord), Y1 = 2 * (f.rect.y1 + f.debord);
							const nk_int64 L = X1 - X0, W = Y1 - Y0, z0 = zb + H;
							const double tg = NkPlanSin(NkPlanRadians(f.pente)) / NkPlanCos(NkPlanRadians(f.pente));
							bool quatre = f.genre == NkPlanGenreForme::NK_TOIT_QUATRE_PANS;
							// le faîtage : parallèle à x (le long de L) ou à y ; un toit à quatre pans le met le long du grand côté
							bool selonX = quatre ? L >= W : f.faitage == NkPlanSens::NK_H;
							if (quatre && NkPlanMutationActive() == NkPlanMutation::NK_FORME_QUATRE_PANS_EN_DEUX)
								quatre = false;
							const nk_int64 portee = selonX ? W : L; // la largeur que les pans franchissent
							nk_int64 hf = NkPlanArrondi(static_cast<double>(portee) / 2.0 * tg);
							if (NkPlanMutationActive() == NkPlanMutation::NK_FORME_TOIT_PENTE_IGNOREE)
								hf = 2 * NK_PLAN_PAR_METRE;
							const nk_int64 recul = quatre ? portee / 2 : 0; // les croupes : le faîtage recule d'une demi-portée
							if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_TOIT_PLEIN) {
								// (FORMES-2) LE TOIT EN COQUE : chaque pan est une dalle d'épaisseur « ep » (0,20 m par défaut),
								// son DESSOUS passe à z0 sur le NU EXTÉRIEUR du mur (le rectangle du toit élargi de la demi-épaisseur
								// des murs extérieurs) et monte de la pente vers le faîtage ; au-delà du mur, le débord descend sous
								// z0. Les pans ont le même dessin en plan qu'avant (croupes à 45 degrés depuis les coins du débord).
								// Un toit à deux pans ferme ses bouts par deux PIGNONS maçonnés (la matière des murs), du haut du
								// mur au-dessous des pans. Le comble reste vide. (Première version, gardée sous la contre-épreuve
								// « forme_toit_plein » : un volume plein posé à z0, sans pignon.)
								const nk_int64 eM = doc.murExt; // la demi-épaisseur des murs extérieurs, en demi-unités
								const nk_int64 Xb0 = 2 * f.rect.x0 - eM, Xb1 = 2 * f.rect.x1 + eM, Yb0 = 2 * f.rect.y0 - eM, Yb1 = 2 * f.rect.y1 + eM;
								const double demiPortee = static_cast<double>(selonX ? Yb1 - Yb0 : Xb1 - Xb0) / 2.0;
								const double tgE = NkPlanMutationActive() == NkPlanMutation::NK_FORME_TOIT_PENTE_IGNOREE && demiPortee > 0.0
													   ? static_cast<double>(2 * NK_PLAN_PAR_METRE) / demiPortee
													   : tg;
								const nk_int64 dz = NkPlanArrondi(static_cast<double>(2 * (f.epaisseur > 0 ? f.epaisseur : NK_PLAN_DALLE)) / NkPlanCos(NkPlanRadians(f.pente)));
								const nk_int64 ym = (Y0 + Y1) / 2, xm = (X0 + X1) / 2;
								// le dessous d'un pan au point q : 0 sud (monte avec y), 1 nord, 2 est, 3 ouest (monte avec x)
								auto dessous = [&](const NkPlanPoint &q, int cote) {
									const nk_int64 d = cote == 0 ? q.y - Yb0 : cote == 1 ? Yb1 - q.y : cote == 2 ? Xb1 - q.x : q.x - Xb0;
									return z0 + NkPlanArrondi(static_cast<double>(d) * tgE);
								};
								auto pan = [&](NkPlanPoint a, NkPlanPoint b, NkPlanPoint c, NkPlanPoint d, bool quatreSommets, int cote) {
									NkPlanSolide p;
									const NkPlanPoint q[4] = {a, b, c, d};
									NkVector<nk_int32> bas, haut;
									for (int i = 0; i < (quatreSommets ? 4 : 3); ++i) {
										const nk_int64 z = dessous(q[i], cote);
										bas.PushBack(Sommet(p, q[i].x, q[i].y, z));
										haut.PushBack(Sommet(p, q[i].x, q[i].y, z + dz));
									}
									Face(p, bas);
									Face(p, haut);
									for (nk_size i = 0; i < bas.Size(); ++i) {
										const nk_size j = (i + 1) % bas.Size();
										Face4(p, bas[i], bas[j], haut[j], haut[i]);
									}
									Poser(m, p, NkPlanGenreBoite::NK_TOITURE, om, rang);
								};
								const NkPlanPoint c0{X0, Y0}, c1{X1, Y0}, c2{X1, Y1}, c3{X0, Y1};
								if (selonX) {
									const NkPlanPoint rA{X0 + recul, ym}, rB{X1 - recul, ym};
									pan(c0, c1, rB, rA, true, 0); // le pan sud
									pan(c2, c3, rA, rB, true, 1); // le pan nord
									if (quatre) {
										pan(c1, c2, rB, rB, false, 2); // la croupe est
										pan(c3, c0, rA, rA, false, 3); // la croupe ouest
									}
								} else {
									const NkPlanPoint rA{xm, Y0 + recul}, rB{xm, Y1 - recul};
									pan(c1, c2, rB, rA, true, 2); // le pan est
									pan(c3, c0, rA, rB, true, 3); // le pan ouest
									if (quatre) {
										pan(c0, c1, rA, rA, false, 0); // la croupe sud
										pan(c2, c3, rB, rB, false, 1); // la croupe nord
									}
								}
								if (!quatre) {
									// les pignons : sur l'épaisseur du mur de chaque bout, du haut du mur (z0) au-dessous des pans
									const nk_int32 og = Objet(m, prefixe + "pignon_" + f.id,
															  MatiereDe(NkPlanMutationActive() == NkPlanMutation::NK_FORME_PIGNON_TUILE ? kMatTuile : kMatMur));
									for (int bout = 0; bout < 2; ++bout) {
										const nk_int64 ligne = selonX ? 2 * (bout == 0 ? f.rect.x0 : f.rect.x1) : 2 * (bout == 0 ? f.rect.y0 : f.rect.y1);
										NkPlanSolide g;
										nk_int32 v[6];
										for (int c = 0; c < 2; ++c) {
											const nk_int64 t = ligne + (c == 0 ? -eM : eM);
											if (selonX) {
												v[3 * c] = Sommet(g, t, Yb0, z0);
												v[3 * c + 1] = Sommet(g, t, Yb1, z0);
												v[3 * c + 2] = Sommet(g, t, ym, dessous(NkPlanPoint{t, ym}, 0));
											} else {
												v[3 * c] = Sommet(g, Xb0, t, z0);
												v[3 * c + 1] = Sommet(g, Xb1, t, z0);
												v[3 * c + 2] = Sommet(g, xm, t, dessous(NkPlanPoint{xm, t}, 3));
											}
										}
										Face4(g, v[0], v[1], v[2], -1);
										Face4(g, v[3], v[4], v[5], -1);
										Face4(g, v[0], v[1], v[4], v[3]);
										Face4(g, v[1], v[2], v[5], v[4]);
										Face4(g, v[2], v[0], v[3], v[5]);
										Poser(m, g, NkPlanGenreBoite::NK_MUR, og, rang);
									}
								}
								(void)hf;
								break;
							}
							NkPlanSolide s;
							const nk_int32 b0 = Sommet(s, X0, Y0, z0), b1 = Sommet(s, X1, Y0, z0), b2 = Sommet(s, X1, Y1, z0), b3 = Sommet(s, X0, Y1, z0);
							nk_int32 rA, rB;
							if (selonX) {
								const nk_int64 ym = (Y0 + Y1) / 2;
								rA = Sommet(s, X0 + recul, ym, z0 + hf);
								rB = Sommet(s, X1 - recul, ym, z0 + hf);
								Face4(s, b0, b1, b2, b3);
								Face4(s, b0, b1, rB, rA); // le pan sud
								Face4(s, b1, b2, rB, -1); // le pignon ou la croupe est
								Face4(s, b2, b3, rA, rB); // le pan nord
								Face4(s, b3, b0, rA, -1); // ouest
							} else {
								const nk_int64 xm = (X0 + X1) / 2;
								rA = Sommet(s, xm, Y0 + recul, z0 + hf);
								rB = Sommet(s, xm, Y1 - recul, z0 + hf);
								Face4(s, b0, b1, b2, b3);
								Face4(s, b0, b1, rA, -1); // sud
								Face4(s, b1, b2, rB, rA); // le pan est
								Face4(s, b2, b3, rB, -1); // nord
								Face4(s, b3, b0, rA, rB); // le pan ouest
							}
							Poser(m, s, NkPlanGenreBoite::NK_TOITURE, om, rang);
							break;
						}
						case NkPlanGenreForme::NK_ESCALIER_TOURNANT: {
							// des marches en secteur de couronne, de la k-ième fraction de la hauteur à la suivante, autour d'un
							// noyau plein (si le rayon intérieur n'est pas nul)
							const nk_int32 om = Objet(m, nomObjet, MatiereDe(kMatMarche));
							const double sens = NkPlanMutationActive() == NkPlanMutation::NK_FORME_ESCALIER_SENS_IGNORE && f.a1 < 0 ? -1.0 : 1.0;
							const double balayage = NkPlanRadians(f.a1) * sens, depart = NkPlanRadians(f.a0);
							const double r0 = static_cast<double>(2 * f.r), r1 = static_cast<double>(2 * f.r2);
							for (nk_int32 k = 0; k < f.marches; ++k) {
								const double u = depart + balayage * static_cast<double>(k) / static_cast<double>(f.marches);
								const double v = depart + balayage * static_cast<double>(k + 1) / static_cast<double>(f.marches);
								const nk_int64 z0 = zb + H * k / f.marches, z1 = zb + H * (k + 1) / f.marches;
								const nk_int32 ns = NkPlanSegments(v - u);
								for (nk_int32 j = 0; j < ns; ++j) {
									const double a = u + (v - u) * static_cast<double>(j) / static_cast<double>(ns);
									const double b = u + (v - u) * static_cast<double>(j + 1) / static_cast<double>(ns);
									Cellule(m, cx2, cy2, r0, r1, a < b ? a : b, a < b ? b : a, z0, z1, NkPlanGenreBoite::NK_MARCHE, om, rang);
								}
							}
							if (f.r > 0) {
								NkVector<NkPlanPoint> base;
								for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k)
									base.PushBack(Polaire(cx2, cy2, r0, 2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR)));
								Prisme(m, base, zb, zb + H, NkPlanGenreBoite::NK_COLONNE, Objet(m, prefixe + "noyau_" + f.id, MatiereDe(kMatCadre)), rang);
							}
							break;
						}
					}
				}
			}

		} // namespace

		void NkPlanMaquetteConstruire(const NkPlanDocument &doc, NkPlanMaquette &m) {
			m = NkPlanMaquette();
			const bool pleine = NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_OUVERTURE_PLEINE;
			nk_int32 rang = -1;
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib) {
				const NkPlanBatiment &bat = doc.batiments[ib];
				for (nk_size in = 0; in < bat.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = bat.niveaux[in];
					++rang;
					const NkString prefixe = bat.id + "_" + n.id + "_";
					const nk_int64 zb = 2 * n.z;
					// (23/12, après le premier rendu dans NKCraft) les murs EXTÉRIEURS montent sur toute la hauteur d'étage :
					// ils traversent la tranche de la dalle et la façade est d'un seul plan. Les cloisons s'arrêtent sous la
					// dalle, qui passe dessus. Première version : tous les murs à « 2 * n.h - 2 * NK_PLAN_DALLE », et la dalle
					// ne couvrait que la pièce, jusqu'à l'axe du mur : une rainure de 0,10 × 0,20 m tout autour de chaque
					// plancher, vue en bandes sur le rendu.
					nk_int64 sousDalle = 2 * n.h - 2 * NK_PLAN_DALLE; // le haut des cloisons, des ouvertures et des murets
					if (sousDalle <= 0)
						sousDalle = 2 * n.h;
					const nk_int64 hm = NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_RAINURE ? sousDalle : 2 * n.h; // murs ext.
					const nk_int64 hMuret = 2 * NK_PLAN_MURET_HAUTEUR < sousDalle ? 2 * NK_PLAN_MURET_HAUTEUR : sousDalle;
					NkVector<NkPlanMurDeduit> M;
					NkPlanMurs(doc, n, M);

					// 1. les ouvertures : leur empreinte au travers du mur plein qu'elles percent
					NkVector<Ouverture> O;
					auto ajouter = [&](NkPlanSens s, nk_int64 pos, nk_int64 centre, nk_int64 largeur, nk_int64 bas, nk_int64 haut,
									   const NkString &nom, int sorte) {
						if (NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_ETAGES_SANS_OUVERTURE && n.z > 0)
							return; // le défaut craint : les ouvertures des étages perdues en route (murs pleins)
						const nk_int64 e = EpaisseurSur(M, s, pos, centre - largeur / 2, centre + largeur / 2);
						if (e <= 0 || largeur <= 0) {
							m.sansMur.PushBack(n.id + "/" + nom);
							return;
						}
						Ouverture o;
						if (s == NkPlanSens::NK_V)
							o.r = NkPlanRect{2 * pos - e, 2 * centre - largeur, 2 * pos + e, 2 * centre + largeur};
						else
							o.r = NkPlanRect{2 * centre - largeur, 2 * pos - e, 2 * centre + largeur, 2 * pos + e};
						o.bas = bas < 0 ? 0 : bas;
						o.haut = haut > sousDalle ? sousDalle : haut; // (première version : bornée à hm, alors sous la dalle)
						o.nom = nom;
						o.sens = s;
						o.pos = pos;
						o.sorte = sorte;
						if (o.haut <= o.bas) {
							m.sansMur.PushBack(n.id + "/" + nom + " (au-dessus des murs)");
							return;
						}
						O.PushBack(o);
					};
					// une pièce ouverte (terrasse, galerie...) ou « dehors » : l'extérieur, pour la menuiserie
					auto exterieur = [&](const NkString &id) {
						if (id == "dehors")
							return true;
						const nk_int32 i = NkPlanPieceIndex(n, id);
						return i >= 0 && NkPlanTypeOuvert(doc, n.pieces[static_cast<nk_size>(i)].type);
					};
					for (nk_size k = 0; k < n.portes.Size(); ++k) {
						const NkPlanPorte &p = n.portes[k];
						const int sorte = p.type == "baie" || p.type == "coulissante" ? 1 : (exterieur(p.a) || exterieur(p.b) ? 2 : 3);
						ajouter(p.sens, p.pos, p.centre, p.largeur, 0, 2 * NK_PLAN_PORTE_HAUTEUR,
								NkString("porte_") + p.type + "_" + EntierTexte(static_cast<nk_int64>(k + 1)), sorte);
					}
					for (nk_size k = 0; k < n.fenetres.Size(); ++k) {
						const NkPlanFenetre &w = n.fenetres[k];
						ajouter(w.sens, w.pos, w.centre, w.largeur, 2 * w.allege, 2 * (w.allege + w.hauteur),
								NkString("fenetre_") + EntierTexte(static_cast<nk_int64>(k + 1)), 0);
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
					for (nk_size i = 0; i < n.hauteursMurs.Size(); ++i) {
						const NkPlanHauteurMur &p = n.hauteursMurs[i];
						NkVector<nk_int64> &V = p.sens == NkPlanSens::NK_V ? Y : X;
						V.PushBack(2 * p.de);
						V.PushBack(2 * p.a);
					}
					TrierUniques(X);
					TrierUniques(Y);
					// (23/12) des matières que le lecteur de NKCraft reconnaît à leur nom (Classer : platre_, pierre_, bois_,
					// beton_, ceramique_), décrites dans le .mtl (NkPlanMaquetteMtl). Première version : « enduit », « sol »,
					// « dalle », sans .mtl : tout sortait blanc (Kd 0,8).
					const nk_int32 objMurs = Objet(m, prefixe + "murs", MatiereDe(kMatMur));
					nk_int32 objMurets = -1;
					auto dedans = [](const NkPlanRect &r, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
						return r.x0 <= x0 && x1 <= r.x1 && r.y0 <= y0 && y1 <= r.y1;
					};
					// une rangée de cases de même nature : la poser en boîtes. Classe 3 : un mur extérieur (pleine
					// hauteur), 2 : une cloison (sous la dalle), 1 : un muret
					// (version 4) « haut » : le haut de la case (sa classe, ou la hauteur particulière du mur) ; avant :
					//   const nk_int64 haut = classe == 3 ? hm : sousDalle;
					auto poser = [&](int classe, nk_int64 haut, nk_int32 op, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
						if (classe >= 2 && op < 0)
							Boite(m, x0, y0, zb, x1, y1, zb + haut, NkPlanGenreBoite::NK_MUR, objMurs, rang);
						else if (classe >= 2) {
							Ouverture &o = O[static_cast<nk_size>(op)];
							o.percee = true;
							if (o.objet < 0 && (o.bas > 0 || o.haut < haut))
								o.objet = Objet(m, prefixe + "ouverture_" + o.nom, MatiereDe(kMatMur));
							Boite(m, x0, y0, zb, x1, y1, zb + (o.bas < haut ? o.bas : haut), NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, o.objet, rang);
							if (o.haut < haut)
								Boite(m, x0, y0, zb + o.haut, x1, y1, zb + haut, NkPlanGenreBoite::NK_AUTOUR_OUVERTURE, o.objet, rang);
						} else if (classe == 1) {
							if (objMurets < 0)
								objMurets = Objet(m, prefixe + "murets", MatiereDe(kMatMuret));
							Boite(m, x0, y0, zb, x1, y1, zb + haut, NkPlanGenreBoite::NK_MURET, objMurets, rang);
						}
					};
					// les rangées de chaque ligne de la grille, puis fusionnées d'une ligne à la suivante quand elles ont
					// les mêmes bords et la même nature (première version : posées ligne par ligne ; un mur le long de y
					// sortait en dizaines de tronçons, visibles en coutures sur la vue)
					struct Rangee {
						nk_int64 x0, y0, x1, y1;
						int classe;
						nk_int32 op;
						nk_int64 haut;
					};
					NkVector<Rangee> R;
					auto rangee = [&R](int classe, nk_int64 haut, nk_int32 op, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
						for (nk_size k = 0; k < R.Size(); ++k)
							if (R[k].y1 == y0 && R[k].x0 == x0 && R[k].x1 == x1 && R[k].classe == classe && R[k].op == op && R[k].haut == haut) {
								R[k].y1 = y1;
								return;
							}
						R.PushBack(Rangee{x0, y0, x1, y1, classe, op, haut});
					};
					for (nk_size j = 0; j + 1 < Y.Size(); ++j) {
						int classeR = 0;
						nk_int32 opR = -1;
						nk_int64 debut = 0, hautR = 0;
						for (nk_size i = 0; i + 1 < X.Size(); ++i) {
							int classe = 0; // le mur le plus haut qui couvre la case l'emporte (première version : le premier, 1 ou 2)
							// (version 4) le haut de la case : le plus haut des murs qui la couvrent, chacun à sa hauteur d'usage ou à
							// sa hauteur particulière (« hauteur_mur ») ; au coin, le mur resté haut l'emporte
							nk_int64 haut = 0;
							for (nk_size w = 0; w < M.Size(); ++w)
								if (dedans(M[w].r2, X[i], Y[j], X[i + 1], Y[j + 1])) {
									const int c = M[w].genre == NkPlanGenreMur::NK_MURET ? 1 : (M[w].genre == NkPlanGenreMur::NK_EXT ? 3 : 2);
									classe = c > classe ? c : classe;
									nk_int64 h = c == 3 ? hm : (c == 2 ? sousDalle : hMuret);
									const bool vertical = M[w].sens == NkPlanSens::NK_V;
									const nk_int64 le = vertical ? (Y[j] + Y[j + 1]) / 2 : (X[i] + X[i + 1]) / 2;
									for (nk_size k = 0; k < n.hauteursMurs.Size() && NkPlanMutationActive() != NkPlanMutation::NK_HAUTEUR_MUR_IGNOREE; ++k) {
										const NkPlanHauteurMur &p = n.hauteursMurs[k];
										if (p.sens == M[w].sens && p.pos == M[w].pos && le >= 2 * p.de - M[w].epaisseur && le <= 2 * p.a + M[w].epaisseur)
											h = 2 * p.h;
									}
									haut = h > haut ? h : haut;
								}
							nk_int32 op = -1;
							if (classe >= 2 && !pleine)
								for (nk_size k = 0; k < O.Size() && op < 0; ++k)
									if (dedans(O[k].r, X[i], Y[j], X[i + 1], Y[j + 1]))
										op = static_cast<nk_int32>(k);
							if (classe != classeR || op != opR || haut != hautR) {
								if (classeR)
									rangee(classeR, hautR, opR, debut, Y[j], X[i], Y[j + 1]);
								classeR = classe;
								hautR = haut;
								opR = op;
								debut = X[i];
							}
						}
						if (classeR && !X.Empty())
							rangee(classeR, hautR, opR, debut, Y[j], X[X.Size() - 1], Y[j + 1]);
					}
					for (nk_size k = 0; k < R.Size(); ++k)
						poser(R[k].classe, R[k].haut, R[k].op, R[k].x0, R[k].y0, R[k].x1, R[k].y1);
					for (nk_size k = 0; k < O.Size(); ++k)
						if (O[k].percee)
							++m.ouvertures;
						else
							m.sansMur.PushBack(n.id + "/" + O[k].nom + " (aucune case de mur)");

					// 2 bis. (23/12) LA MENUISERIE de chaque ouverture percée, au milieu de l'épaisseur du mur :
					//   - un cadre : deux montants, une traverse haute, et une traverse basse sauf pour une porte ;
					//   - un VERRE dans une fenêtre et dans une porte vitrée (baie, coulissante) ;
					//   - un vantail de bois dans une porte pleine qui donne dehors ;
					//   - une porte intérieure reste un passage.
					// Tout tient dans le trou : les boîtes restent disjointes. (Première version : des trous nus, vus sur
					// le premier rendu.)
					if (NkPlanMutationActive() != NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE)
						for (nk_size k = 0; k < O.Size(); ++k) {
							const Ouverture &o = O[k];
							if (!o.percee || o.sorte == 3)
								continue;
							const bool v = o.sens == NkPlanSens::NK_V;
							const nk_int64 a0 = v ? o.r.y0 : o.r.x0, a1 = v ? o.r.y1 : o.r.x1, mil = 2 * o.pos;
							const nk_int64 e2 = (v ? o.r.x1 - o.r.x0 : o.r.y1 - o.r.y0) / 2; // la demi-épaisseur du trou
							// les demi-profondeurs, en demi-unités (= la profondeur entière en unités), bornées par le mur
							const nk_int64 dCadre = NK_PLAN_CADRE_PROFONDEUR < e2 ? NK_PLAN_CADRE_PROFONDEUR : e2;
							const nk_int64 dVerre = NK_PLAN_VERRE < e2 ? NK_PLAN_VERRE : e2, dVantail = NK_PLAN_VANTAIL < e2 ? NK_PLAN_VANTAIL : e2;
							const nk_int64 t = 2 * NK_PLAN_CADRE, z0 = zb + o.bas, z1 = zb + o.haut;
							if (a1 - a0 <= 2 * t || z1 - z0 <= 2 * t)
								continue; // trop petite pour un cadre
							auto poserM = [&](nk_int64 b0, nk_int64 b1, nk_int64 d, nk_int64 h0, nk_int64 h1, NkPlanGenreBoite g, nk_int32 ob) {
								if (v)
									Boite(m, mil - d, b0, h0, mil + d, b1, h1, g, ob, rang);
								else
									Boite(m, b0, mil - d, h0, b1, mil + d, h1, g, ob, rang);
							};
							const NkPlanGenreBoite gm = NkPlanGenreBoite::NK_MENUISERIE;
							const nk_int32 oc = Objet(m, prefixe + "menuiserie_" + o.nom, MatiereDe(kMatCadre));
							const bool porte = o.sorte != 0;
							poserM(a0, a0 + t, dCadre, z0, z1, gm, oc);		  // les montants
							poserM(a1 - t, a1, dCadre, z0, z1, gm, oc);
							poserM(a0 + t, a1 - t, dCadre, z1 - t, z1, gm, oc); // la traverse haute
							if (!porte)
								poserM(a0 + t, a1 - t, dCadre, z0, z0 + t, gm, oc); // la traverse basse (l'appui)
							const nk_int64 v0 = porte ? z0 : z0 + t, v1 = z1 - t;
							if (o.sorte == 2)
								poserM(a0 + t, a1 - t, dVantail, v0, v1, gm, Objet(m, prefixe + "vantail_" + o.nom, MatiereDe(kMatVantail)));
							else {
								poserM(a0 + t, a1 - t, dVerre, v0, v1, NkPlanGenreBoite::NK_VITRAGE,
									   Objet(m, prefixe + "vitrage_" + o.nom, MatiereDe(kMatVerre)));
								++m.vitrages;
							}
						}

					// 3. les dalles (23/12). Sous chaque pièce (sauf le vide), MOINS les murs extérieurs du niveau du dessous
					// qui traversent sa tranche ; un TOIT sur chaque pièce fermée, là où aucune pièce du niveau du dessus ne
					// pose sa dalle, moins les murs extérieurs de ce niveau. Première version : la dalle sur toute la pièce,
					// et le plafond au DERNIER niveau seulement (un niveau en retrait laissait le dessous ouvert au ciel).
					const bool dernierSeul = NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_TOIT_DERNIER_SEUL;
					const bool dernier = in + 1 == bat.niveaux.Size();
					NkVector<NkPlanRect> dessous, dessus, ici;
					for (nk_size i = 0; i < M.Size(); ++i)
						if (M[i].genre == NkPlanGenreMur::NK_EXT)
							ici.PushBack(M[i].r2);
					for (nk_size j = 0; j < bat.niveaux.Size(); ++j) {
						const NkPlanNiveau &v = bat.niveaux[j];
						if (j == in)
							continue;
						if (v.z + v.h == n.z) { // ses murs extérieurs montent jusqu'à notre sol
							NkVector<NkPlanMurDeduit> Mv;
							NkPlanMurs(doc, v, Mv);
							for (nk_size i = 0; i < Mv.Size(); ++i)
								if (Mv[i].genre == NkPlanGenreMur::NK_EXT)
									dessous.PushBack(Mv[i].r2);
							// (23/12, soir, version 3) la TRÉMIE de ses escaliers droits : au-dessus des marches dont le dessus
							// monte à moins de 2,30 m sous notre sol (2,10 m d'échappée et la dalle), notre sol est ouvert, sur
							// toute la largeur de la volée (première version : notre sol passait au-dessus, l'escalier finissait
							// dans la dalle). Même règle que la trémie d'un escalier tournant.
							if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_TREMIE_ABSENTE)
								for (nk_size k = 0; k < v.pieces.Size(); ++k) {
									const NkPlanPiece &q = v.pieces[k];
									if (!(q.type == "escalier") && !(q.type == "escalier_ext"))
										continue;
									NkPlanRect V;
									bool longY = false, versPlus = true;
									if (!NkPlanVoleeDroite(doc, v, Mv, q, V, longY, versPlus))
										continue;
									const nk_int64 nm = NkPlanMarchesDroites(v);
									nk_int64 k0 = nm;
									for (nk_int64 s = 0; s < nm && k0 == nm; ++s)
										if (v.h * (s + 1) > (v.h - 23000) * nm)
											k0 = s;
									const nk_int64 lo = 2 * (longY ? V.y0 : V.x0), hi = 2 * (longY ? V.y1 : V.x1), course = hi - lo;
									const nk_int64 a = versPlus ? lo + course * k0 / nm : lo, b = versPlus ? hi : hi - course * k0 / nm;
									if (k0 < nm)
										dessous.PushBack(longY ? NkPlanRect{2 * V.x0, a, 2 * V.x1, b} : NkPlanRect{a, 2 * V.y0, b, 2 * V.y1});
								}
						}
						// ses pièces posent leur dalle sur nous ; un « vide » aussi est retiré de notre toit (une double hauteur ne
					// se ferme pas à mi-hauteur), sans dalle à lui (limite connue : le haut d'un vide reste ouvert)
					if (v.z == n.z + n.h)
							for (nk_size k = 0; k < v.pieces.Size(); ++k)
								for (nk_size r = 0; r < v.pieces[k].rects.Size(); ++r) {
									const NkPlanRect &a = v.pieces[k].rects[r];
									dessus.PushBack(NkPlanRect{2 * a.x0, 2 * a.y0, 2 * a.x1, 2 * a.y1});
								}
					}
					for (nk_size i = 0; i < ici.Size(); ++i)
						dessus.PushBack(ici[i]);
					NkVector<NkPlanRect> cases;
					for (nk_size k = 0; k < n.pieces.Size(); ++k) {
						const NkPlanPiece &q = n.pieces[k];
						if (q.type == "vide")
							continue;
						const nk_int32 os = Objet(m, prefixe + "sol_" + q.id, MatiereSol(doc, q));
						for (nk_size r = 0; r < q.rects.Size(); ++r) {
							Decouper(NkPlanRect{2 * q.rects[r].x0, 2 * q.rects[r].y0, 2 * q.rects[r].x1, 2 * q.rects[r].y1}, dessous, cases);
							for (nk_size c = 0; c < cases.Size(); ++c)
								Boite(m, cases[c].x0, cases[c].y0, zb - 2 * NK_PLAN_DALLE, cases[c].x1, cases[c].y1, zb, NkPlanGenreBoite::NK_SOL,
									  os, rang);
						}
						if (NkPlanTypeOuvert(doc, q.type) || (dernierSeul && !dernier))
							continue;
						nk_int32 op = -1;
						for (nk_size r = 0; r < q.rects.Size(); ++r) {
							Decouper(NkPlanRect{2 * q.rects[r].x0, 2 * q.rects[r].y0, 2 * q.rects[r].x1, 2 * q.rects[r].y1},
									 dernierSeul ? ici : dessus, cases);
							for (nk_size c = 0; c < cases.Size(); ++c) {
								if (op < 0)
									op = Objet(m, prefixe + "toit_" + q.id, MatiereDe(kMatToit)); // (première version : « dalle_plafond_ »)
								Boite(m, cases[c].x0, cases[c].y0, zb + 2 * n.h - 2 * NK_PLAN_DALLE, cases[c].x1, cases[c].y1, zb + 2 * n.h,
									  NkPlanGenreBoite::NK_PLAFOND, op, rang);
							}
						}
					}

					// 3 bis. (FORMES-2) LES GARDE-CORPS des pièces ouvertes (terrasse, loggia...) dont le sol est à 1 m au moins
					// au-dessus du terrain, sur leurs bords libres : 1,00 m de haut, 0,05 m d'épaisseur, en dedans du bord ; pas
					// quand un muret sépare déjà la pièce de dehors. LES ACROTÈRES des toits plats : 0,50 m au-dessus du haut des
					// murs extérieurs, de leur épaisseur, sur les bords libres des pièces fermées couvertes de leur dalle de toit
					// (pas sous un toit en pente ni sous une voûte du niveau, pas là où une pièce du niveau du dessus se pose).
					// Contre-épreuves « forme_garde_corps_absent », « forme_acrotere_absent ». (Avant : ni l'un ni l'autre.)
					{
						NkVector<NkPlanRect> aucun, hautes;
						// (FORMES-3) la hauteur des acrotères : la ligne « acrotere » du plan si elle est écrite (0 : aucun),
						// sinon le défaut (avant : NK_PLAN_ACROTERE_HAUTEUR toujours ; gardé sous « forme_acrotere_ligne_ignoree »)
						const nk_int64 hA = doc.aAcrotere && NkPlanMutationActive() != NkPlanMutation::NK_FORME_ACROTERE_LIGNE_IGNOREE ? doc.acrotere
																																	   : NK_PLAN_ACROTERE_HAUTEUR;
						for (nk_size j = 0; j < bat.niveaux.Size(); ++j)
							if (j != in && bat.niveaux[j].z == n.z + n.h)
								for (nk_size k = 0; k < bat.niveaux[j].pieces.Size(); ++k)
									for (nk_size r = 0; r < bat.niveaux[j].pieces[k].rects.Size(); ++r) {
										const NkPlanRect &a = bat.niveaux[j].pieces[k].rects[r];
										hautes.PushBack(NkPlanRect{2 * a.x0, 2 * a.y0, 2 * a.x1, 2 * a.y1});
									}
						NkVector<BordLibre> G, A;
						NkVector<nk_int32> objG, objA;
						for (nk_size k = 0; k < n.pieces.Size(); ++k) {
							const NkPlanPiece &q = n.pieces[k];
							objG.PushBack(-1);
							objA.PushBack(-1);
							if (q.type == "vide")
								continue;
							if (NkPlanTypeOuvert(doc, q.type)) {
								if (n.z < NK_PLAN_GARDE_CORPS_CHUTE || NkPlanMutationActive() == NkPlanMutation::NK_FORME_GARDE_CORPS_ABSENT)
									continue;
								bool muret = false;
								for (nk_size i = 0; i < n.murets.Size(); ++i)
									muret = muret || (n.murets[i].a == q.id && n.murets[i].b == "dehors") || (n.murets[i].b == q.id && n.murets[i].a == "dehors");
								if (muret)
									continue;
								const nk_size avant = G.Size();
								BordsLibres(n, k, aucun, 0, G);
								if (G.Size() > avant)
									objG[k] = Objet(m, prefixe + "garde_corps_" + q.id, MatiereDe(kMatCadre));
							} else {
								if ((dernierSeul && !dernier) || NkPlanMutationActive() == NkPlanMutation::NK_FORME_ACROTERE_ABSENT || hA <= 0)
									continue;
								bool sousToit = false;
								for (nk_size i = 0; i < n.formes.Size() && !sousToit; ++i) {
									const NkPlanForme &t = n.formes[i];
									if (t.genre != NkPlanGenreForme::NK_TOIT_DEUX_PANS && t.genre != NkPlanGenreForme::NK_TOIT_QUATRE_PANS &&
										t.genre != NkPlanGenreForme::NK_TOIT_VOUTE)
										continue;
									for (nk_size r = 0; r < q.rects.Size() && !sousToit; ++r) {
										const nk_int64 x2 = q.rects[r].x0 + q.rects[r].x1, y2 = q.rects[r].y0 + q.rects[r].y1; // le centre, demi-unités
										sousToit = 2 * t.rect.x0 < x2 && x2 < 2 * t.rect.x1 && 2 * t.rect.y0 < y2 && y2 < 2 * t.rect.y1;
									}
								}
								if (sousToit)
									continue;
								const nk_size avant = A.Size();
								BordsLibres(n, k, hautes, doc.murExt, A);
								if (A.Size() > avant)
									objA[k] = Objet(m, prefixe + "acrotere_" + q.id, MatiereDe(kMatMur));
							}
						}
						// (premier essai : sur l'axe du bord, sans « dedans » ; voir PoserBords)
						// g = l'épaisseur en unités = la demi-épaisseur en demi-unités : t = 2 g demi-unités = 0,05 m
						// (le premier essai, sur l'axe, gardé sous la contre-épreuve « forme_garde_corps_sur_axe »)
						PoserBords(m, G, NK_PLAN_GARDE_CORPS_EPAISSEUR, zb, zb + 2 * NK_PLAN_GARDE_CORPS_HAUTEUR, NkPlanGenreBoite::NK_MENUISERIE, objG, rang,
								   NkPlanMutationActive() != NkPlanMutation::NK_FORME_GARDE_CORPS_SUR_AXE);
						// (avant FORMES-3 : jusqu'à zb + 2 n.h + 2 NK_PLAN_ACROTERE_HAUTEUR, quelle que soit la ligne du plan)
						PoserBords(m, A, doc.murExt, zb + 2 * n.h, zb + 2 * n.h + 2 * hA, NkPlanGenreBoite::NK_MUR, objA, rang);
					}

					// 4. (23/12, soir, version 3) les marches des escaliers droits, puis les formes du niveau
					Formes(m, doc, bat, in, M, prefixe, zb, sousDalle, rang);
				}
			}
		}

		NkString NkPlanMaquetteMtl(const NkPlanMaquette &m) {
			NkString o("# NKPlan : les matières de la maquette (Kd : couleur ; Pr : rugosité), lues par NKCraft à côté du .obj\n");
			for (const MatiereMtl &x : kMatieres) {
				bool utilisee = false;
				for (nk_size ob = 0; ob < m.matieres.Size() && !utilisee; ++ob)
					utilisee = m.matieres[ob] == x.nom;
				if (!utilisee)
					continue;
				o += NkString("newmtl ") + x.nom + "\nKd " + Milliemes(x.r) + " " + Milliemes(x.g) + " " + Milliemes(x.b) + "\nPr " +
					 Milliemes(x.pr) + "\n";
				if (x.d < 1000)
					o += NkString("d ") + Milliemes(x.d) + "\n";
			}
			return o;
		}

		NkString NkPlanMaquetteObj(const NkPlanDocument &doc, const NkPlanMaquette &m, const char *mtllib) {
			const bool manque = NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_FACE_MANQUANTE;
			// les 12 triangles d'une boîte, tournés vers l'extérieur (sommets 0..3 en bas, 4..7 en haut, voir l'en-tête)
			static const int kFaces[12][3] = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}, {0, 1, 5}, {0, 5, 4},
											  {3, 7, 6}, {3, 6, 2}, {0, 4, 7}, {0, 7, 3}, {1, 2, 6}, {1, 6, 5}};
			NkString o;
			o += "# NKPlan : maquette de « ";
			o += doc.titre;
			o += " » (mètres, Y vers le haut ; X = x du plan, Z = -y)\n";
			o += "# boîtes disjointes, chacune fermée ; ouvertures percées : ";
			o += EntierTexte(m.ouvertures);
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
			nk_int64 normales = 7; // (version 3) le rang de la prochaine `vn` : celles des faces des solides suivent les six
			const bool retournes = NkPlanMutationActive() == NkPlanMutation::NK_FORME_SOLIDES_RETOURNES;
			for (nk_size ob = 0; ob < m.objets.Size(); ++ob) {
				bool vide = true;
				for (nk_size i = 0; i < m.boites.Size() && vide; ++i)
					vide = m.boites[i].objet != static_cast<nk_int32>(ob);
				for (nk_size i = 0; i < m.solides.Size() && vide; ++i) // (version 3) un objet fait de solides seulement
					vide = m.solides[i].objet != static_cast<nk_int32>(ob);
				if (vide)
					continue;
				o += "o ";
				o += m.objets[ob];
				o += "\nusemtl ";
				o += m.matieres[ob];
				o += "\n";
				for (nk_size i = 0; i < m.boites.Size(); ++i) {
					const NkPlanBoite &b = m.boites[i];
					if (b.objet != static_cast<nk_int32>(ob))
						continue;
					const nk_int64 xs[8] = {b.x0, b.x1, b.x1, b.x0, b.x0, b.x1, b.x1, b.x0};
					const nk_int64 ys[8] = {b.y0, b.y0, b.y1, b.y1, b.y0, b.y0, b.y1, b.y1};
					const nk_int64 zs[8] = {b.z0, b.z0, b.z0, b.z0, b.z1, b.z1, b.z1, b.z1};
					for (int k = 0; k < 8; ++k) {
						o += "v ";
						o += MetresDemi(xs[k]);
						o += " ";
						o += MetresDemi(zs[k]);
						o += " ";
						o += MetresDemi(-ys[k]);
						o += "\n";
					}
					for (int t = 0; t < (manque ? 11 : 12); ++t) {
						// kFaces va par paires : bas (-Y), haut (+Y), sud y0 (+Z), nord y1 (-Z), ouest (-X), est (+X)
						const NkString vn = NkPlanMutationActive() == NkPlanMutation::NK_MAQUETTE_SANS_NORMALES
												? NkString()
												: NkString("//") + EntierTexte(t / 2 + 1);
						o += "f ";
						o += EntierTexte(base + kFaces[t][0]);
						o += vn;
						o += " ";
						o += EntierTexte(base + kFaces[t][1]);
						o += vn;
						o += " ";
						o += EntierTexte(base + kFaces[t][2]);
						o += vn;
						o += "\n";
					}
					base += 8;
				}
				// (version 3) les solides de l'objet : leurs sommets, puis chaque face en éventail de triangles, avec SA
				// normale (unitaire, écrite juste avant elle). Contre-épreuve « forme_solides_retournes » : tout à l'envers.
				for (nk_size i = 0; i < m.solides.Size(); ++i) {
					const NkPlanSolide &s = m.solides[i];
					if (s.objet != static_cast<nk_int32>(ob))
						continue;
					for (nk_size k = 0; k < s.sommets.Size(); ++k)
						o += NkString("v ") + MetresDemi(s.sommets[k].x) + " " + MetresDemi(s.sommets[k].z) + " " + MetresDemi(-s.sommets[k].y) + "\n";
					for (nk_size p = 0; p < s.faces.Size(); p += static_cast<nk_size>(s.faces[p]) + 1) {
						double nx, ny, nz, cx, cy, cz;
						NormaleFace(s, p, nx, ny, nz, cx, cy, cz);
						const double l = NkPlanRacine(nx * nx + ny * ny + nz * nz);
						if (l <= 0.0)
							continue;
						const double sg = retournes ? -1.0 : 1.0;
						// X = x, Y = z, Z = -y
						o += NkString("vn ") + Reel4(sg * nx / l) + " " + Reel4(sg * nz / l) + " " + Reel4(-sg * ny / l) + "\n";
						const nk_int32 n = s.faces[p];
						const NkString vn = NkString("//") + EntierTexte(normales);
						for (nk_int32 t = 1; t + 1 < n; ++t) {
							nk_int32 a = s.faces[p + 1], b = s.faces[p + 1 + static_cast<nk_size>(t)], c = s.faces[p + 2 + static_cast<nk_size>(t)];
							if (retournes) {
								const nk_int32 x = b;
								b = c;
								c = x;
							}
							o += NkString("f ") + EntierTexte(base + a) + vn + " " + EntierTexte(base + b) + vn + " " + EntierTexte(base + c) + vn + "\n";
						}
						++normales;
					}
					base += static_cast<nk_int64>(s.sommets.Size());
				}
			}
			return o;
		}

		NkString NkPlanMaquetteVues(const NkPlanDocument &doc, const NkPlanMaquette &m) {
			NkString h;
			h += "<!doctype html>\n<html lang=\"fr\"><head><meta charset=\"utf-8\"><title>";
			h += Xml(doc.titre);
			h += " : maquette</title>\n<style>@page{size:420mm 297mm;margin:0}body{margin:0;font-family:'Segoe UI',sans-serif}"
				 ".p{width:420mm;height:297mm;box-sizing:border-box;padding:10mm 12mm;page-break-after:always}"
				 "h1{font-size:7mm;color:#0A4F57;margin:0 0 1mm}h2{font-size:4mm;color:#555;font-weight:normal;margin:0 0 3mm}"
				 "svg{width:396mm;height:255mm}</style></head><body>\n";
			nk_int32 rang = -1;
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib)
				for (nk_size in = 0; in < doc.batiments[ib].niveaux.Size(); ++in) {
					++rang;
					const NkPlanNiveau &n = doc.batiments[ib].niveaux[in];
					// les boîtes du niveau, sans les plafonds ; les dalles d'abord, puis du plus loin au plus près
					NkVector<nk_size> idx;
					for (nk_size i = 0; i < m.boites.Size(); ++i)
						if (m.boites[i].niveau == rang && m.boites[i].genre != NkPlanGenreBoite::NK_PLAFOND)
							idx.PushBack(i);
					auto avant = [&m](nk_size a, nk_size b) { // vrai si a se peint avant b
						const NkPlanBoite &A = m.boites[a], &B = m.boites[b];
						const bool sa = A.genre == NkPlanGenreBoite::NK_SOL, sb = B.genre == NkPlanGenreBoite::NK_SOL;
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
						while (j > 0 && avant(x, idx[j - 1])) {
							idx[j] = idx[j - 1];
							--j;
						}
						idx[j] = x;
					}
					// vue depuis le sud-ouest, en surplomb : sx = (x - y)·0,866 ; sy = -(x + y)·0,5 - z
					auto SX = [](nk_int64 x, nk_int64 y) { return (x - y) * 866 / 1000; };
					auto SY = [](nk_int64 x, nk_int64 y, nk_int64 z) { return -(x + y) / 2 - z; };
					nk_int64 mnx = 0, mny = 0, mxx = 1, mxy = 1;
					bool premier = true;
					for (nk_size k = 0; k < idx.Size(); ++k) {
						const NkPlanBoite &b = m.boites[idx[k]];
						const nk_int64 xs[2] = {b.x0, b.x1}, ys[2] = {b.y0, b.y1}, zs[2] = {b.z0, b.z1};
						for (int a = 0; a < 2; ++a)
							for (int c = 0; c < 2; ++c)
								for (int d = 0; d < 2; ++d) {
									const nk_int64 sx = SX(xs[a], ys[c]), sy = SY(xs[a], ys[c], zs[d]);
									if (premier || sx < mnx)
										mnx = sx;
									if (premier || sy < mny)
										mny = sy;
									if (premier || sx > mxx)
										mxx = sx;
									if (premier || sy > mxy)
										mxy = sy;
									premier = false;
								}
					}
					const nk_int64 marge = (mxx - mnx) / 40 + 1;
					h += "<div class=\"p\"><h1>";
					h += Xml(doc.titre);
					h += "</h1><h2>";
					h += Xml(doc.batiments[ib].nom);
					h += " · ";
					h += Xml(n.nom);
					h += " · maquette (murs, ouvertures percées, dalles de sol ; plafonds ôtés pour voir dedans)</h2>\n";
					h += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"") + EntierTexte(mnx - marge) + " " + EntierTexte(mny - marge) +
						 " " + EntierTexte(mxx - mnx + 2 * marge) + " " + EntierTexte(mxy - mny + 2 * marge) +
						 "\" preserveAspectRatio=\"xMidYMid meet\" data-boites=\"" + EntierTexte(static_cast<nk_int64>(idx.Size())) + "\">\n";
					const NkString trait = EntierTexte((mxx - mnx) / 1500 + 1);
					auto poly = [&](const nk_int64 (*p)[3], const char *couleur) {
						h += "<polygon points=\"";
						for (int k = 0; k < 4; ++k) {
							h += EntierTexte(SX(p[k][0], p[k][1]));
							h += ",";
							h += EntierTexte(SY(p[k][0], p[k][1], p[k][2]));
							h += k < 3 ? " " : "";
						}
						h += "\" fill=\"";
						h += couleur;
						h += "\" stroke=\"#3A3A3A\" stroke-width=\"";
						h += trait;
						h += "\" stroke-linejoin=\"round\"/>\n";
					};
					for (nk_size k = 0; k < idx.Size(); ++k) {
						const NkPlanBoite &b = m.boites[idx[k]];
						const bool sol = b.genre == NkPlanGenreBoite::NK_SOL;
						const nk_int64 dessus[4][3] = {{b.x0, b.y0, b.z1}, {b.x1, b.y0, b.z1}, {b.x1, b.y1, b.z1}, {b.x0, b.y1, b.z1}};
						const nk_int64 ouest[4][3] = {{b.x0, b.y0, b.z0}, {b.x0, b.y1, b.z0}, {b.x0, b.y1, b.z1}, {b.x0, b.y0, b.z1}};
						const nk_int64 sud[4][3] = {{b.x0, b.y0, b.z0}, {b.x1, b.y0, b.z0}, {b.x1, b.y0, b.z1}, {b.x0, b.y0, b.z1}};
						// (23/12) le verre bleu clair, la menuiserie sombre
						const bool verre = b.genre == NkPlanGenreBoite::NK_VITRAGE, cadre = b.genre == NkPlanGenreBoite::NK_MENUISERIE;
						poly(ouest, verre ? "#9FC3DA" : (cadre ? "#5A5A5E" : (sol ? "#B9A784" : "#CFC9BF")));
						poly(sud, verre ? "#8DB4CE" : (cadre ? "#4A4A4E" : (sol ? "#A8966F" : "#B5AEA2")));
						poly(dessus, verre ? "#BFD9EE" : (cadre ? "#6E6E72" : (sol ? "#E3D3B0" : "#F4F1EC")));
					}
					h += "</svg></div>\n";
				}
			h += "</body></html>\n";
			return h;
		}

	} // namespace plan
} // namespace nkentseu
