// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsValidateur.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le validateur (06/12/2026) : voir NkCsValidateur.h. Sans la bibliotheque standard (regle de Rodolf).
// -----------------------------------------------------------------------------
#include "NKCharacterStudio/NkCsValidateur.h"
#include "NKCharacterStudio/NkCsRig.h"
#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"

#include "NKAvatar/NkMakeHuman.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			struct V3 {
					float64 x = 0.0;
					float64 y = 0.0;
					float64 z = 0.0;
			};

			inline V3 Fv(float64 x, float64 y, float64 z) {
				V3 r;
				r.x = x;
				r.y = y;
				r.z = z;
				return r;
			}
			inline V3 Sub(const V3 &a, const V3 &b) {
				return Fv(a.x - b.x, a.y - b.y, a.z - b.z);
			}
			inline V3 Add(const V3 &a, const V3 &b) {
				return Fv(a.x + b.x, a.y + b.y, a.z + b.z);
			}
			inline V3 Mul(const V3 &a, float64 s) {
				return Fv(a.x * s, a.y * s, a.z * s);
			}
			inline float64 Dot(const V3 &a, const V3 &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}
			inline V3 Cross(const V3 &a, const V3 &b) {
				return Fv(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}
			inline float64 Len2(const V3 &a) {
				return Dot(a, a);
			}
			inline float64 Coord(const V3 &a, int32 axe) {
				return axe == 0 ? a.x : (axe == 1 ? a.y : a.z);
			}
			inline float64 Min2(float64 a, float64 b) {
				return a < b ? a : b;
			}
			inline float64 Max2(float64 a, float64 b) {
				return a > b ? a : b;
			}
			inline int32 AbsI(int32 a) {
				return a < 0 ? -a : a;
			}

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Le maillage de travail : des polygones (orientation, qualite) et leurs triangles (le reste), en metres.
			struct Maillage {
					NkVector<V3> p;
					NkVector<uint32> faceDebut;	  ///< NbFaces() + 1 bornes
					NkVector<uint32> faceSommets; ///< indices dans p
					NkVector<uint32> t;			  ///< 3 par triangle (eventail depuis le premier sommet de la face)

					uint32 NbFaces() const {
						return faceDebut.Size() > 0u ? (uint32)faceDebut.Size() - 1u : 0u;
					}
					uint32 NbTri() const {
						return (uint32)(t.Size() / 3u);
					}
			};

			/// Les triangles des polygones (un quad coupe par sa diagonale 0-2).
			void Trianguler(Maillage &m) {
				m.t.Clear();
				for (uint32 f = 0; f < m.NbFaces(); ++f) {
					const uint32 a = m.faceDebut[f];
					const uint32 b = m.faceDebut[f + 1u];
					for (uint32 k = a + 1u; k + 1u < b; ++k) {
						m.t.PushBack(m.faceSommets[a]);
						m.t.PushBack(m.faceSommets[k]);
						m.t.PushBack(m.faceSommets[k + 1u]);
					}
				}
			}

			/// Copie un maillage lu (toutes les faces, ou celles du groupe `groupe`), positions multipliees par `echelle`.
			void Depuis(const avatar::NkMhMaillage &src, float64 echelle, const char *groupe, Maillage &m) {
				m.p.Resize(src.sommets.Size());
				for (usize i = 0; i < src.sommets.Size(); ++i)
					m.p[i] = Fv((float64)src.sommets[i].x * echelle, (float64)src.sommets[i].y * echelle,
								(float64)src.sommets[i].z * echelle);
				m.faceDebut.Clear();
				m.faceSommets.Clear();
				m.faceDebut.PushBack(0u);
				for (uint32 f = 0; f < src.NbFaces(); ++f) {
					if (groupe && !(src.groupes[src.faceGroupe[f]] == NkString(groupe)))
						continue;
					for (uint32 c = src.faceDebut[f]; c < src.faceDebut[f + 1u]; ++c)
						m.faceSommets.PushBack(src.faceSommets[c]);
					m.faceDebut.PushBack((uint32)m.faceSommets.Size());
				}
				Trianguler(m);
			}

			// ---------------------------------------------------------------------------------------------------------
			// La grille des triangles : chaque triangle dans toutes les cellules que sa boite touche.
			// ---------------------------------------------------------------------------------------------------------
			struct Grille {
					float64 o[3] = {0.0, 0.0, 0.0};
					float64 h = 1.0;
					int32 n[3] = {1, 1, 1};
					NkVector<uint32> debut;
					NkVector<uint32> liste;
					NkVector<V3> bmin; ///< la boite de chaque triangle
					NkVector<V3> bmax;

					int32 Cel(float64 v, int32 axe) const {
						int32 i = (int32)math::NkFloor((v - o[axe]) / h);
						if (i < 0)
							i = 0;
						if (i >= n[axe])
							i = n[axe] - 1;
						return i;
					}
					uint32 Index(int32 x, int32 y, int32 z) const {
						return (uint32)((z * n[1] + y) * n[0] + x);
					}
			};

			void Construire(Grille &g, const Maillage &m) {
				const uint32 nt = m.NbTri();
				g.bmin.Resize(nt);
				g.bmax.Resize(nt);
				V3 lo = Fv(1e300, 1e300, 1e300);
				V3 hi = Fv(-1e300, -1e300, -1e300);
				float64 somme = 0.0;
				for (uint32 i = 0; i < nt; ++i) {
					const V3 &a = m.p[m.t[3u * i]];
					const V3 &b = m.p[m.t[3u * i + 1u]];
					const V3 &c = m.p[m.t[3u * i + 2u]];
					g.bmin[i] = Fv(Min2(a.x, Min2(b.x, c.x)), Min2(a.y, Min2(b.y, c.y)), Min2(a.z, Min2(b.z, c.z)));
					g.bmax[i] = Fv(Max2(a.x, Max2(b.x, c.x)), Max2(a.y, Max2(b.y, c.y)), Max2(a.z, Max2(b.z, c.z)));
					lo = Fv(Min2(lo.x, g.bmin[i].x), Min2(lo.y, g.bmin[i].y), Min2(lo.z, g.bmin[i].z));
					hi = Fv(Max2(hi.x, g.bmax[i].x), Max2(hi.y, g.bmax[i].y), Max2(hi.z, g.bmax[i].z));
					somme += math::NkSqrt(Len2(Sub(b, a)));
				}
				if (nt == 0u)
					return;
				// une cellule = deux aretes moyennes, au plus 128 cellules par axe
				g.h = 2.0 * somme / (float64)nt;
				for (int32 a = 0; a < 3; ++a) {
					const float64 etendue = Coord(hi, a) - Coord(lo, a);
					if (g.h * 128.0 < etendue)
						g.h = etendue / 128.0;
				}
				if (g.h <= 0.0)
					g.h = 1.0;
				for (int32 a = 0; a < 3; ++a) {
					g.o[a] = Coord(lo, a);
					g.n[a] = (int32)((Coord(hi, a) - Coord(lo, a)) / g.h) + 1;
				}
				const uint32 nc = (uint32)(g.n[0] * g.n[1] * g.n[2]);
				g.debut.Resize(nc + 1u);
				for (uint32 k = 0; k <= nc; ++k)
					g.debut[k] = 0u;
				// deux passes : compter, puis ranger
				for (int32 passe = 0; passe < 2; ++passe) {
					if (passe == 1) {
						for (uint32 k = 0; k < nc; ++k)
							g.debut[k + 1u] += g.debut[k];
						g.liste.Resize(g.debut[nc]);
					}
					NkVector<uint32> rempli;
					if (passe == 1) {
						rempli.Resize(nc);
						for (uint32 k = 0; k < nc; ++k)
							rempli[k] = g.debut[k];
					}
					for (uint32 i = 0; i < nt; ++i) {
						const int32 x0 = g.Cel(g.bmin[i].x, 0), x1 = g.Cel(g.bmax[i].x, 0);
						const int32 y0 = g.Cel(g.bmin[i].y, 1), y1 = g.Cel(g.bmax[i].y, 1);
						const int32 z0 = g.Cel(g.bmin[i].z, 2), z1 = g.Cel(g.bmax[i].z, 2);
						for (int32 z = z0; z <= z1; ++z)
							for (int32 y = y0; y <= y1; ++y)
								for (int32 x = x0; x <= x1; ++x) {
									const uint32 k = g.Index(x, y, z);
									if (passe == 0)
										++g.debut[k + 1u];
									else
										g.liste[rempli[k]++] = i;
								}
					}
				}
			}

			/// Le carre de la distance d'un point a un triangle (Ericson, Real-Time Collision Detection, 5.1.5).
			float64 DistCar(const V3 &p, const V3 &a, const V3 &b, const V3 &c) {
				const V3 ab = Sub(b, a);
				const V3 ac = Sub(c, a);
				const V3 ap = Sub(p, a);
				const float64 d1 = Dot(ab, ap);
				const float64 d2 = Dot(ac, ap);
				if (d1 <= 0.0 && d2 <= 0.0)
					return Len2(ap);
				const V3 bp = Sub(p, b);
				const float64 d3 = Dot(ab, bp);
				const float64 d4 = Dot(ac, bp);
				if (d3 >= 0.0 && d4 <= d3)
					return Len2(bp);
				const float64 vc = d1 * d4 - d3 * d2;
				if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
					const float64 v = d1 / (d1 - d3);
					return Len2(Sub(p, Add(a, Mul(ab, v))));
				}
				const V3 cp = Sub(p, c);
				const float64 d5 = Dot(ab, cp);
				const float64 d6 = Dot(ac, cp);
				if (d6 >= 0.0 && d5 <= d6)
					return Len2(cp);
				const float64 vb = d5 * d2 - d1 * d6;
				if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
					const float64 w = d2 / (d2 - d6);
					return Len2(Sub(p, Add(a, Mul(ac, w))));
				}
				const float64 va = d3 * d6 - d5 * d4;
				if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
					const float64 w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
					return Len2(Sub(p, Add(b, Mul(Sub(c, b), w))));
				}
				const float64 somme = va + vb + vc;
				if (somme <= 1e-300) // triangle degenere : le plus proche des sommets
					return Min2(Len2(ap), Min2(Len2(bp), Len2(cp)));
				const float64 v = vb / somme;
				const float64 w = vc / somme;
				return Len2(Sub(p, Add(a, Add(Mul(ab, v), Mul(ac, w)))));
			}

			/// La distance d'un point a la surface (les cellules par couronnes croissantes ; arret quand la couronne
			/// suivante est plus loin que le meilleur).
			float64 Proche(const Grille &g, const Maillage &m, const V3 &p) {
				if (g.debut.Size() == 0u)
					return 1e300;
				const int32 c[3] = {g.Cel(p.x, 0), g.Cel(p.y, 1), g.Cel(p.z, 2)};
				int32 rmax = g.n[0];
				if (g.n[1] > rmax)
					rmax = g.n[1];
				if (g.n[2] > rmax)
					rmax = g.n[2];
				float64 best = 1e300;
				for (int32 r = 0; r <= rmax; ++r) {
					for (int32 dz = -r; dz <= r; ++dz)
						for (int32 dy = -r; dy <= r; ++dy)
							for (int32 dx = -r; dx <= r; ++dx) {
								if (AbsI(dx) != r && AbsI(dy) != r && AbsI(dz) != r)
									continue;
								const int32 x = c[0] + dx;
								const int32 y = c[1] + dy;
								const int32 z = c[2] + dz;
								if (x < 0 || y < 0 || z < 0 || x >= g.n[0] || y >= g.n[1] || z >= g.n[2])
									continue;
								const uint32 k = g.Index(x, y, z);
								for (uint32 q = g.debut[k]; q < g.debut[k + 1u]; ++q) {
									const uint32 i = g.liste[q];
									const float64 d =
										DistCar(p, m.p[m.t[3u * i]], m.p[m.t[3u * i + 1u]], m.p[m.t[3u * i + 2u]]);
									if (d < best)
										best = d;
								}
							}
					const float64 borne = (float64)r * g.h;
					if (best <= borne * borne)
						break;
				}
				return math::NkSqrt(best);
			}

			/// Le segment [p0, p1] traverse-t-il le triangle (a, b, c) ? (Moller et Trumbore, borne a [0, 1].)
			bool SegTri(const V3 &p0, const V3 &p1, const V3 &a, const V3 &b, const V3 &c) {
				const V3 d = Sub(p1, p0);
				const V3 e1 = Sub(b, a);
				const V3 e2 = Sub(c, a);
				const V3 pv = Cross(d, e2);
				const float64 det = Dot(e1, pv);
				if (math::NkFabs(det) < 1e-30)
					return false;
				const float64 inv = 1.0 / det;
				const V3 tv = Sub(p0, a);
				const float64 u = Dot(tv, pv) * inv;
				if (u < 0.0 || u > 1.0)
					return false;
				const V3 qv = Cross(tv, e1);
				const float64 v = Dot(d, qv) * inv;
				if (v < 0.0 || u + v > 1.0)
					return false;
				const float64 t = Dot(e2, qv) * inv;
				return t >= 0.0 && t <= 1.0;
			}

			bool TriTri(const Maillage &m, uint32 i, uint32 j) {
				const uint32 *a = &m.t[3u * i];
				const uint32 *b = &m.t[3u * j];
				for (uint32 k = 0; k < 3u; ++k) {
					const V3 &s0 = m.p[a[k]];
					const V3 &s1 = m.p[a[(k + 1u) % 3u]];
					if (SegTri(s0, s1, m.p[b[0]], m.p[b[1]], m.p[b[2]]))
						return true;
					const V3 &r0 = m.p[b[k]];
					const V3 &r1 = m.p[b[(k + 1u) % 3u]];
					if (SegTri(r0, r1, m.p[a[0]], m.p[a[1]], m.p[a[2]]))
						return true;
				}
				return false;
			}

			/// Une region (NK_CS_REGION="x y z r", metres) : les paires dont le milieu y tombe sont comptees a part.
			struct Region {
					bool active = false;
					V3 c;
					float64 r = 0.0;
			};

			/// Les paires de triangles sans sommet commun qui se traversent. Chaque paire n'est testee que dans la cellule
			/// du coin bas de l'intersection de leurs boites.
			uint32 AutoIntersections(const Maillage &m, const Grille &g, const Region &reg, uint32 &dansRegion,
									 V3 *exemples, uint32 capEx, uint32 &nEx) {
				uint32 n = 0u;
				dansRegion = 0u;
				nEx = 0u;
				for (int32 z = 0; z < g.n[2]; ++z)
					for (int32 y = 0; y < g.n[1]; ++y)
						for (int32 x = 0; x < g.n[0]; ++x) {
							const uint32 k = g.Index(x, y, z);
							for (uint32 qa = g.debut[k]; qa < g.debut[k + 1u]; ++qa)
								for (uint32 qb = qa + 1u; qb < g.debut[k + 1u]; ++qb) {
									const uint32 i = g.liste[qa];
									const uint32 j = g.liste[qb];
									const V3 lo = Fv(Max2(g.bmin[i].x, g.bmin[j].x), Max2(g.bmin[i].y, g.bmin[j].y),
													 Max2(g.bmin[i].z, g.bmin[j].z));
									const V3 hi = Fv(Min2(g.bmax[i].x, g.bmax[j].x), Min2(g.bmax[i].y, g.bmax[j].y),
													 Min2(g.bmax[i].z, g.bmax[j].z));
									if (lo.x > hi.x || lo.y > hi.y || lo.z > hi.z)
										continue;
									if (g.Cel(lo.x, 0) != x || g.Cel(lo.y, 1) != y || g.Cel(lo.z, 2) != z)
										continue;
									const uint32 *a = &m.t[3u * i];
									const uint32 *b = &m.t[3u * j];
									bool commun = false;
									for (uint32 u = 0; u < 3u && !commun; ++u)
										for (uint32 v = 0; v < 3u; ++v)
											if (a[u] == b[v]) {
												commun = true;
												break;
											}
									if (commun || !TriTri(m, i, j))
										continue;
									++n;
									const V3 mil = Mul(Add(Add(m.p[a[0]], m.p[a[1]]), m.p[a[2]]), 1.0 / 3.0);
									if (reg.active && Len2(Sub(mil, reg.c)) <= reg.r * reg.r)
										++dansRegion;
									if (nEx < capEx)
										exemples[nEx++] = mil;
								}
						}
				return n;
			}

			/// L'orientation : chaque arete non orientee, ses faces et leurs sens.
			void Orientation(const Maillage &m, uint32 &incoherentes, uint32 &nonManifold, uint32 &bord) {
				incoherentes = 0u;
				nonManifold = 0u;
				bord = 0u;
				const uint32 nv = (uint32)m.p.Size();
				NkVector<uint32> debut;
				debut.Resize(nv + 1u);
				for (uint32 i = 0; i <= nv; ++i)
					debut[i] = 0u;
				for (int32 passe = 0; passe < 2; ++passe) {
					NkVector<uint32> rempli;
					NkVector<uint32> autre;
					NkVector<int32> sens;
					if (passe == 1) {
						for (uint32 i = 0; i < nv; ++i)
							debut[i + 1u] += debut[i];
						rempli.Resize(nv);
						for (uint32 i = 0; i < nv; ++i)
							rempli[i] = debut[i];
						autre.Resize(debut[nv]);
						sens.Resize(debut[nv]);
					}
					for (uint32 f = 0; f < m.NbFaces(); ++f) {
						const uint32 a = m.faceDebut[f];
						const uint32 b = m.faceDebut[f + 1u];
						for (uint32 c = a; c < b; ++c) {
							const uint32 u = m.faceSommets[c];
							const uint32 v = m.faceSommets[c + 1u < b ? c + 1u : a];
							const uint32 lo = u < v ? u : v;
							if (passe == 0)
								++debut[lo + 1u];
							else {
								autre[rempli[lo]] = u < v ? v : u;
								sens[rempli[lo]] = u < v ? 1 : -1;
								++rempli[lo];
							}
						}
					}
					if (passe == 0)
						continue;
					// les aretes de chaque sommet (le plus petit indice) : regrouper par l'autre bout
					for (uint32 i = 0; i < nv; ++i) {
						for (uint32 q = debut[i]; q < debut[i + 1u]; ++q) {
							bool vu = false;
							for (uint32 r = debut[i]; r < q; ++r)
								if (autre[r] == autre[q]) {
									vu = true;
									break;
								}
							if (vu)
								continue;
							uint32 nb = 0u;
							int32 s = 0;
							for (uint32 r = q; r < debut[i + 1u]; ++r)
								if (autre[r] == autre[q]) {
									++nb;
									s += sens[r];
								}
							if (nb == 1u)
								++bord;
							else if (nb == 2u) {
								if (s != 0)
									++incoherentes;
							} else
								++nonManifold;
						}
					}
				}
			}

			/// Le hachage d'un entier (une direction pseudo-aleatoire FIXE par sommet).
			float64 Hache(uint32 x) {
				x ^= x >> 16;
				x *= 0x7feb352du;
				x ^= x >> 15;
				x *= 0x846ca68bu;
				x ^= x >> 16;
				return (float64)x / 4294967295.0;
			}

			/// La contre-epreuve : abime le maillage expres (avant la triangulation pour `retourner`).
			void Abimer(Maillage &m, const char *abime) {
				if (!abime || !abime[0])
					return;
				const uint32 nv = (uint32)m.p.Size();
				float64 ymin = 1e300, ymax = -1e300;
				for (uint32 i = 0; i < nv; ++i) {
					ymin = Min2(ymin, m.p[i].y);
					ymax = Max2(ymax, m.p[i].y);
				}
				const float64 H = ymax - ymin;
				if (Egal(abime, "bruit")) {
					for (uint32 i = 0; i < nv; ++i) {
						V3 d = Fv(Hache(3u * i) - 0.5, Hache(3u * i + 1u) - 0.5, Hache(3u * i + 2u) - 0.5);
						const float64 l = math::NkSqrt(Len2(d));
						if (l > 1e-9)
							m.p[i] = Add(m.p[i], Mul(d, 0.002 / l));
					}
				} else if (Egal(abime, "symetrie")) {
					for (uint32 i = 0; i < nv; ++i)
						if (m.p[i].x > 0.002 && m.p[i].y > ymin + 0.9 * H)
							m.p[i].z += 0.004;
				} else if (Egal(abime, "retourner")) {
					uint32 faits = 0u;
					for (uint32 f = 0; f < m.NbFaces() && faits < 10u; f += 1000u, ++faits) {
						uint32 a = m.faceDebut[f];
						uint32 b = m.faceDebut[f + 1u] - 1u;
						while (a < b) {
							const uint32 s = m.faceSommets[a];
							m.faceSommets[a] = m.faceSommets[b];
							m.faceSommets[b] = s;
							++a;
							--b;
						}
					}
					Trianguler(m);
				} else if (Egal(abime, "traverser")) {
					// la main droite : les 3 % de sommets les plus a droite (x le plus petit), par un seuil cherche par
					// dichotomie ; la cuisse droite : le sommet le plus en avant (z) a x < 0, y entre 40 et 50 %
					float64 xmin = 1e300, xmax = -1e300;
					for (uint32 i = 0; i < nv; ++i) {
						xmin = Min2(xmin, m.p[i].x);
						xmax = Max2(xmax, m.p[i].x);
					}
					float64 lo = xmin, hi = xmax;
					for (int32 it = 0; it < 60; ++it) {
						const float64 s = 0.5 * (lo + hi);
						uint32 nb = 0u;
						for (uint32 i = 0; i < nv; ++i)
							if (m.p[i].x <= s)
								++nb;
						if ((float64)nb < 0.03 * (float64)nv)
							lo = s;
						else
							hi = s;
					}
					V3 centre;
					uint32 nb = 0u;
					for (uint32 i = 0; i < nv; ++i)
						if (m.p[i].x <= hi) {
							centre = Add(centre, m.p[i]);
							++nb;
						}
					int32 cuisse = -1;
					for (uint32 i = 0; i < nv; ++i)
						if (m.p[i].x < 0.0 && m.p[i].y > ymin + 0.40 * H && m.p[i].y < ymin + 0.50 * H &&
							(cuisse < 0 || m.p[i].z > m.p[(uint32)cuisse].z))
							cuisse = (int32)i;
					if (nb > 0u && cuisse >= 0) {
						const V3 dep = Sub(m.p[(uint32)cuisse], Mul(centre, 1.0 / (float64)nb));
						for (uint32 i = 0; i < nv; ++i)
							if (m.p[i].x <= hi)
								m.p[i] = Add(m.p[i], dep);
						NkPrintfSortie("VALIDER abime_traverser sommets=%u deplacement_mm=%.1f\n", (unsigned)nb,
									   1000.0 * math::NkSqrt(Len2(dep)));
					}
				}
			}

			bool LireObj(const char *chemin, Maillage &m) {
				static avatar::NkMhMaillage src;
				char pq[512] = {0};
				if (!avatar::NkMhLireMaillage(chemin, src, pq, sizeof(pq))) {
					NkPrintfSortie("[valider] ECHEC : %s\n", pq);
					return false;
				}
				Depuis(src, 1.0, nullptr, m);
				return true;
			}

			Region LireRegion() {
				Region r;
				const char *s = env::GetEnvVar("NK_CS_REGION");
				if (!s || !s[0])
					return r;
				float64 v[4] = {0.0, 0.0, 0.0, 0.0};
				int32 k = 0;
				while (*s && k < 4) {
					while (*s == ' ')
						++s;
					float64 signe = 1.0;
					if (*s == '-') {
						signe = -1.0;
						++s;
					}
					float64 x = 0.0;
					float64 f = 0.0;
					bool chiffre = false;
					while ((*s >= '0' && *s <= '9') || *s == '.') {
						if (*s == '.')
							f = 1.0;
						else if (f > 0.0) {
							f *= 0.1;
							x += f * (float64)(*s - '0');
						} else
							x = x * 10.0 + (float64)(*s - '0');
						chiffre = true;
						++s;
					}
					if (!chiffre)
						break;
					v[k++] = signe * x;
				}
				if (k == 4) {
					r.active = true;
					r.c = Fv(v[0], v[1], v[2]);
					r.r = v[3];
				}
				return r;
			}

			/// Les mesures d'un maillage seul : orientation, qualite, symetrie, auto-intersections.
			void MesurerSeul(const Maillage &m, const Grille &g, const char *prefixe) {
				uint32 inco = 0u, nonm = 0u, bord = 0u;
				Orientation(m, inco, nonm, bord);
				uint32 quads = 0u;
				float64 pireRapport = 1.0;
				for (uint32 f = 0; f < m.NbFaces(); ++f) {
					const uint32 a = m.faceDebut[f];
					const uint32 b = m.faceDebut[f + 1u];
					if (b - a == 4u)
						++quads;
					float64 lmin = 1e300, lmax = 0.0;
					for (uint32 c = a; c < b; ++c) {
						const float64 l =
							math::NkSqrt(Len2(Sub(m.p[m.faceSommets[c + 1u < b ? c + 1u : a]], m.p[m.faceSommets[c]])));
						lmin = Min2(lmin, l);
						lmax = Max2(lmax, l);
					}
					if (lmax > 0.0)
						pireRapport = Min2(pireRapport, lmin / lmax);
				}
				float64 symMoy = 0.0, symMax = 0.0;
				for (uint32 i = 0; i < (uint32)m.p.Size(); ++i) {
					const float64 d = Proche(g, m, Fv(-m.p[i].x, m.p[i].y, m.p[i].z));
					symMoy += d;
					symMax = Max2(symMax, d);
				}
				if (m.p.Size() > 0u)
					symMoy /= (float64)m.p.Size();
				const Region reg = LireRegion();
				V3 ex[5];
				uint32 nEx = 0u, dansRegion = 0u;
				const uint32 ai = AutoIntersections(m, g, reg, dansRegion, ex, 5u, nEx);
				NkPrintfSortie("VALIDER %ssommets=%u faces=%u triangles=%u part_quads=%.4f pire_rapport_aretes=%.4f\n",
							   prefixe, (unsigned)m.p.Size(), m.NbFaces(), m.NbTri(),
							   m.NbFaces() ? (float64)quads / (float64)m.NbFaces() : 0.0, pireRapport);
				NkPrintfSortie("VALIDER %saretes_incoherentes=%u aretes_non_manifold=%u aretes_de_bord=%u\n", prefixe,
							   inco, nonm, bord);
				NkPrintfSortie("VALIDER %ssymetrie_moy_mm=%.4f symetrie_max_mm=%.4f\n", prefixe, 1000.0 * symMoy,
							   1000.0 * symMax);
				NkPrintfSortie("VALIDER %sauto_intersections=%u%s", prefixe, ai, reg.active ? "" : "\n");
				if (reg.active)
					NkPrintfSortie(" dans_region=%u\n", dansRegion);
				for (uint32 k = 0; k < nEx; ++k)
					NkPrintfSortie("VALIDER %sexemple_intersection_m=%.4f,%.4f,%.4f\n", prefixe, ex[k].x, ex[k].y, ex[k].z);
			}

			// ---------------------------------------------------------------------------------------------------------
			// Le rig : transformations rigides par os (R 3x3 + t), composees du parent vers l'enfant.
			// ---------------------------------------------------------------------------------------------------------
			struct Rigide {
					float64 r[9] = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
					float64 t[3] = {0.0, 0.0, 0.0};
			};

			V3 Appliquer(const Rigide &m, const V3 &v) {
				return Fv(m.r[0] * v.x + m.r[1] * v.y + m.r[2] * v.z + m.t[0],
						  m.r[3] * v.x + m.r[4] * v.y + m.r[5] * v.z + m.t[1],
						  m.r[6] * v.x + m.r[7] * v.y + m.r[8] * v.z + m.t[2]);
			}

			/// a puis b : (b o a)
			Rigide Composer(const Rigide &b, const Rigide &a) {
				Rigide c;
				for (int32 i = 0; i < 3; ++i) {
					for (int32 j = 0; j < 3; ++j)
						c.r[3 * i + j] = b.r[3 * i] * a.r[j] + b.r[3 * i + 1] * a.r[3 + j] + b.r[3 * i + 2] * a.r[6 + j];
					c.t[i] = b.r[3 * i] * a.t[0] + b.r[3 * i + 1] * a.t[1] + b.r[3 * i + 2] * a.t[2] + b.t[i];
				}
				return c;
			}

			/// La rotation d'angle `rad` autour de l'axe unitaire `a` passant par `pivot` (Rodrigues).
			Rigide Rotation(const V3 &a, float64 rad, const V3 &pivot) {
				const float64 c = math::NkCos(rad);
				const float64 s = math::NkSin(rad);
				const float64 k = 1.0 - c;
				Rigide m;
				m.r[0] = c + k * a.x * a.x;
				m.r[1] = k * a.x * a.y - s * a.z;
				m.r[2] = k * a.x * a.z + s * a.y;
				m.r[3] = k * a.y * a.x + s * a.z;
				m.r[4] = c + k * a.y * a.y;
				m.r[5] = k * a.y * a.z - s * a.x;
				m.r[6] = k * a.z * a.x - s * a.y;
				m.r[7] = k * a.z * a.y + s * a.x;
				m.r[8] = c + k * a.z * a.z;
				// x -> R (x - pivot) + pivot
				Rigide sans;
				for (int32 i = 0; i < 9; ++i)
					sans.r[i] = m.r[i];
				const V3 rp = Appliquer(sans, pivot);
				m.t[0] = pivot.x - rp.x;
				m.t[1] = pivot.y - rp.y;
				m.t[2] = pivot.z - rp.z;
				return m;
			}

			// ---------------------------------------------------------------------------------------------------------
			// (06/12, nkcharacter-modele-5) Le skinning a quaternions duaux (DQS, Kavan et al. 2007), mesure contre le
			// lineaire sur criteres_rig.json : NK_CS_RIG_MODE = lineaire | dqs | mixte (voir NkCsRigMode).
			// ---------------------------------------------------------------------------------------------------------
			struct QuatDual {
					float64 r[4] = {1.0, 0.0, 0.0, 0.0}; ///< la rotation (w, x, y, z)
					float64 d[4] = {0.0, 0.0, 0.0, 0.0}; ///< la partie duale : 0,5 (0, t) r
			};

			/// R (lignes) -> quaternion (Shepperd), puis la partie duale de la translation.
			QuatDual VersQuatDual(const Rigide &m) {
				float64 w, x, y, z;
				const float64 tr = m.r[0] + m.r[4] + m.r[8];
				if (tr > 0.0) {
					const float64 s = 2.0 * math::NkSqrt(tr + 1.0);
					w = 0.25 * s;
					x = (m.r[7] - m.r[5]) / s;
					y = (m.r[2] - m.r[6]) / s;
					z = (m.r[3] - m.r[1]) / s;
				} else if (m.r[0] > m.r[4] && m.r[0] > m.r[8]) {
					const float64 s = 2.0 * math::NkSqrt(1.0 + m.r[0] - m.r[4] - m.r[8]);
					w = (m.r[7] - m.r[5]) / s;
					x = 0.25 * s;
					y = (m.r[1] + m.r[3]) / s;
					z = (m.r[2] + m.r[6]) / s;
				} else if (m.r[4] > m.r[8]) {
					const float64 s = 2.0 * math::NkSqrt(1.0 + m.r[4] - m.r[0] - m.r[8]);
					w = (m.r[2] - m.r[6]) / s;
					x = (m.r[1] + m.r[3]) / s;
					y = 0.25 * s;
					z = (m.r[5] + m.r[7]) / s;
				} else {
					const float64 s = 2.0 * math::NkSqrt(1.0 + m.r[8] - m.r[0] - m.r[4]);
					w = (m.r[3] - m.r[1]) / s;
					x = (m.r[2] + m.r[6]) / s;
					y = (m.r[5] + m.r[7]) / s;
					z = 0.25 * s;
				}
				QuatDual q;
				q.r[0] = w;
				q.r[1] = x;
				q.r[2] = y;
				q.r[3] = z;
				const float64 tx = m.t[0], ty = m.t[1], tz = m.t[2];
				q.d[0] = -0.5 * (tx * x + ty * y + tz * z);
				q.d[1] = 0.5 * (tx * w + ty * z - tz * y);
				q.d[2] = 0.5 * (ty * w + tz * x - tx * z);
				q.d[3] = 0.5 * (tz * w + tx * y - ty * x);
				return q;
			}

			/// La somme ponderee (deja alignee en signe) normalisee, appliquee a p : rotation r, translation
			/// t = 2 (w dv - d0 v + v x dv).
			V3 AppliquerQuatDual(const QuatDual &a, const V3 &p) {
				const float64 n = math::NkSqrt(a.r[0] * a.r[0] + a.r[1] * a.r[1] + a.r[2] * a.r[2] + a.r[3] * a.r[3]);
				if (n <= 1e-300)
					return p;
				const float64 w = a.r[0] / n, x = a.r[1] / n, y = a.r[2] / n, z = a.r[3] / n;
				const float64 d0 = a.d[0] / n, dx = a.d[1] / n, dy = a.d[2] / n, dz = a.d[3] / n;
				// p' = p + 2 w (v x p) + 2 v x (v x p)
				const float64 cx = y * p.z - z * p.y, cy = z * p.x - x * p.z, cz = x * p.y - y * p.x;
				const float64 ccx = y * cz - z * cy, ccy = z * cx - x * cz, ccz = x * cy - y * cx;
				const float64 tx = 2.0 * (w * dx - d0 * x + (y * dz - z * dy));
				const float64 ty = 2.0 * (w * dy - d0 * y + (z * dx - x * dz));
				const float64 tz = 2.0 * (w * dz - d0 * z + (x * dy - y * dx));
				return Fv(p.x + 2.0 * w * cx + 2.0 * ccx + tx, p.y + 2.0 * w * cy + 2.0 * ccy + ty,
						  p.z + 2.0 * w * cz + 2.0 * ccz + tz);
			}

			/// La part du DQS par os dans la voie « mixte » : la moitie sur les os du genou et du coude (cuisse basse,
			/// jambe haute, bras bas, avant-bras haut), le lineaire ailleurs (hanche, epaule, cou, poignet).
			float64 PartDqsMixte(const NkString &nom) {
				const char *const kCharnieres[] = {"upperleg02.", "lowerleg01.", "upperarm02.", "lowerarm01."};
				for (const char *pre : kCharnieres) {
					const char *a = nom.Data();
					const char *b = pre;
					while (*b && *a == *b) {
						++a;
						++b;
					}
					if (!*b)
						return 0.5;
				}
				return 0.0;
			}

			/// Une pose type : un os, un axe (0 : flexion, axe = direction de l'os x Z, l'enfant vers l'avant pour un
			/// angle positif ; 1 : Y ; 2 : Z), un angle en degres.
			struct Pose {
					const char *nom;
					const char *os;
					int32 axe;
					float64 deg;
					/// (06/12, nkcharacter-modele-6) 0 : la pose ci-dessus ; 1 : bras leve SUR LE COTE, 2 : DEVANT, `deg`
					/// etant alors l'angle du bras depuis le bras PENDANT (pas depuis le repos en A) : la rotation minimale
					/// qui porte la direction de l'os au repos sur la direction visee.
					int32 bras = 0;
			};

			/// (06/12, nkcharacter-modele-6) NK_CS_RIG_JEU=bras : le bras gauche leve (verdict de Rodolf sur la planche :
			/// « meme pour soulever les mains il y a trop de problemes »).
			const Pose kPosesBras[] = {
				{"bras_cote_60", "upperarm01.L", 0, 60.0, 1},	{"bras_cote_90", "upperarm01.L", 0, 90.0, 1},
				{"bras_cote_120", "upperarm01.L", 0, 120.0, 1}, {"bras_cote_160", "upperarm01.L", 0, 160.0, 1},
				{"bras_avant_60", "upperarm01.L", 0, 60.0, 2},	{"bras_avant_90", "upperarm01.L", 0, 90.0, 2},
				{"bras_avant_120", "upperarm01.L", 0, 120.0, 2}, {"bras_avant_160", "upperarm01.L", 0, 160.0, 2},
			};

			/// (06/12, nkcharacter-modele-6) Un reel ecrit en decimal (signe, chiffres, point, exposant e[+-]n), pour les
			/// variables de banc ; s'arrete au premier caractere inattendu.
			float64 NkCsLireReel(const char *s) {
				float64 signe = 1.0, v = 0.0, f = 0.1;
				if (*s == '-' || *s == '+')
					signe = *s++ == '-' ? -1.0 : 1.0;
				while (*s >= '0' && *s <= '9')
					v = 10.0 * v + (float64)(*s++ - '0');
				if (*s == '.' || *s == ',')
					for (++s; *s >= '0' && *s <= '9'; ++s, f *= 0.1)
						v += f * (float64)(*s - '0');
				if (*s == 'e' || *s == 'E') {
					++s;
					const bool neg = *s == '-';
					if (*s == '-' || *s == '+')
						++s;
					int32 e = 0;
					while (*s >= '0' && *s <= '9')
						e = 10 * e + (*s++ - '0');
					for (int32 k = 0; k < e; ++k)
						v = neg ? v * 0.1 : v * 10.0;
				}
				return signe * v;
			}

			/// (06/12, nkcharacter-modele-6) La rotation minimale (sans torsion) qui porte la direction unitaire `de` sur
			/// la direction unitaire `vers`, autour de `pivot`.
			Rigide RotationMinimale(const V3 &de, const V3 &vers, const V3 &pivot) {
				V3 axe = Cross(de, vers);
				const float64 s = math::NkSqrt(Len2(axe));
				const float64 c = Dot(de, vers);
				if (s <= 1e-12)
					return Rigide();
				axe = Mul(axe, 1.0 / s);
				return Rotation(axe, math::NkAtan2(s, c), pivot);
			}

			/// (06/12, nkcharacter-modele-7) La moitie d'une rotation rigide autour de `pivot` (qui doit etre un point fixe de
			/// `m`) : le quaternion q (w >= 0) devient normalise(1 + q), l'angle est divise par deux, l'axe garde.
			Rigide DemiRotation(const Rigide &m, const V3 &pivot) {
				const QuatDual q = VersQuatDual(m);
				float64 w = q.r[0], x = q.r[1], y = q.r[2], z = q.r[3];
				if (w < 0.0) {
					w = -w;
					x = -x;
					y = -y;
					z = -z;
				}
				const float64 sv = math::NkSqrt(x * x + y * y + z * z);
				if (sv <= 1e-12)
					return Rigide();
				const float64 angle = 2.0 * math::NkAtan2(sv, w);
				return Rotation(Fv(x / sv, y / sv, z / sv), 0.5 * angle, pivot);
			}

			const Pose kPoses[] = {
				{"coude_90", "lowerarm01.L", 0, 90.0}, {"genou_90", "lowerleg01.L", 0, -90.0},
				{"hanche_60", "upperleg01.L", 0, 60.0}, {"epaule_60", "upperarm01.L", 2, 60.0},
				{"cou_45", "neck01", 1, 45.0},		  {"poignet_45", "wrist.L", 0, 45.0},
			};

			int32 TrouverOs(const avatar::NkMhSquelette &S, const char *nom) {
				const NkString n(nom);
				for (usize k = 0; k < S.os.Size(); ++k)
					if (S.os[k].nom == n)
						return (int32)k;
				return -1;
			}

			float64 Volume(const Maillage &m) {
				float64 v = 0.0;
				for (uint32 i = 0; i < m.NbTri(); ++i)
					v += Dot(m.p[m.t[3u * i]], Cross(m.p[m.t[3u * i + 1u]], m.p[m.t[3u * i + 2u]]));
				return v / 6.0;
			}

			V3 Normale(const Maillage &m, uint32 i) {
				const V3 &a = m.p[m.t[3u * i]];
				return Cross(Sub(m.p[m.t[3u * i + 1u]], a), Sub(m.p[m.t[3u * i + 2u]], a));
			}

			/// (06/12, nkcharacter-modele-5) Ecrit <prefixe>_<nom>.obj : tous les sommets (metres) et les triangles de m
			/// (indices a partir de 1). Pour la planche du rig seulement : n'influence aucune mesure.
			void EcrireObjPose(const char *prefixe, const char *nom, const Maillage &m) {
				char chemin[700];
				NkSnprintf(chemin, sizeof(chemin), "%s_%s.obj", prefixe, nom);
				NkString t;
				char l[160];
				for (usize i = 0; i < m.p.Size(); ++i) {
					NkSnprintf(l, sizeof(l), "v %.6f %.6f %.6f\n", m.p[i].x, m.p[i].y, m.p[i].z);
					t.Append(l);
				}
				for (uint32 i = 0; i < m.NbTri(); ++i) {
					NkSnprintf(l, sizeof(l), "f %u %u %u\n", m.t[3u * i] + 1u, m.t[3u * i + 1u] + 1u, m.t[3u * i + 2u] + 1u);
					t.Append(l);
				}
				NkFile fs(chemin, NkFileMode::NK_WRITE_BINARY);
				if (fs.IsOpen()) {
					fs.Write(t.Data(), t.Length());
					fs.Close();
				}
			}

			/// (06/12, nkcharacter-modele-10) Le segment [p0, p1] coupe-t-il un triangle de `m` qui ne contient pas le
			/// sommet `ignore` ? (les cellules de la grille visitees par pas de h / 4 le long du segment)
			bool SegmentCoupe(const Grille &g, const Maillage &m, const V3 &p0, const V3 &p1, uint32 ignore) {
				const V3 d = Sub(p1, p0);
				const float64 l = math::NkSqrt(Len2(d));
				const int32 n = (int32)(l / (0.25 * g.h)) + 1;
				int64 dernier = -1;
				for (int32 s = 0; s <= n; ++s) {
					const V3 q = Add(p0, Mul(d, (float64)s / (float64)n));
					const uint32 k = g.Index(g.Cel(q.x, 0), g.Cel(q.y, 1), g.Cel(q.z, 2));
					if ((int64)k == dernier)
						continue;
					dernier = (int64)k;
					for (uint32 e = g.debut[k]; e < g.debut[k + 1u]; ++e) {
						const uint32 i = g.liste[e];
						const uint32 a = m.t[3u * i], b = m.t[3u * i + 1u], c = m.t[3u * i + 2u];
						if (a == ignore || b == ignore || c == ignore)
							continue;
						if (SegTri(p0, p1, m.p[a], m.p[b], m.p[c]))
							return true;
					}
				}
				return false;
			}

			/// (06/12, nkcharacter-modele-10) La distance au carre de p au segment [a, b] ; q : le point le plus proche.
			float64 DistSeg2(const V3 &p, const V3 &a, const V3 &b, V3 &q) {
				const V3 ab = Sub(b, a);
				const float64 l2 = Len2(ab);
				float64 t = l2 > 1e-30 ? Dot(Sub(p, a), ab) / l2 : 0.0;
				t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
				q = Add(a, Mul(ab, t));
				return Len2(Sub(p, q));
			}

			/// (06/12, nkcharacter-modele-10) LES POIDS DE L'EPAULE PAR DIFFUSION DE CHALEUR (NkCsRig.h, kNkCsRigChaleur ;
			/// Baran et Popovic 2007). La zone : les sommets du corps dont la part des os de l'epaule (clavicle, shoulder01,
			/// upperarm01, des deux cotes) depasse 1e-4 ; la couronne : leurs voisins hors zone (bord fixe) ; les candidats :
			/// les os qui pesent dans la zone ou sur la couronne. Chaque sommet de la zone est attache a l'os candidat le plus
			/// proche QU'IL VOIT (le segment du sommet a l'os ne coupe aucun triangle), H = c / d^2 (aucun os vu : H = 0) ;
			/// puis pour chaque candidat, Gauss-Seidel sur-relaxe (1,8) de (L + H) w = H p, L le laplacien 1/l^2 des aretes,
			/// la couronne tenue a ses poids lisses. Les poids de la zone sont remplaces, meme somme par sommet.
			void PoidsChaleurEpaule(const avatar::NkMhSquelette &S, const NkVector<math::NkVec3f> &J, const Maillage &repos,
									float64 c, avatar::NkMhPoids &Pl) {
				const uint32 nv = (uint32)repos.p.Size();
				const uint32 nos = (uint32)S.os.Size();
				const uint32 nt = repos.NbTri();
				static NkVector<uint8> estEpaule, zone;
				static NkVector<int32> jDe, attache;
				static NkVector<uint32> vDebut, vListe, lc, zl, rempli;
				static NkVector<float64> vPoids, wsum, wEp, hc, w, somme;
				estEpaule.Resize(nos);
				jDe.Resize(nos);
				for (uint32 b = 0; b < nos; ++b) {
					estEpaule[b] = 0u;
					jDe[b] = -1;
				}
				const char *const kEpaule[] = {"clavicle.L", "shoulder01.L", "upperarm01.L",
											   "clavicle.R", "shoulder01.R", "upperarm01.R"};
				for (const char *n : kEpaule) {
					const int32 b = TrouverOs(S, n);
					if (b >= 0)
						estEpaule[(uint32)b] = 1u;
				}
				// les voisins de chaque sommet (deux par triangle), poids 1 / l^2
				vDebut.Resize(nv + 1u);
				for (uint32 i = 0; i <= nv; ++i)
					vDebut[i] = 0u;
				for (uint32 i = 0; i < 3u * nt; ++i)
					vDebut[repos.t[i] + 1u] += 2u;
				for (uint32 i = 0; i < nv; ++i)
					vDebut[i + 1u] += vDebut[i];
				vListe.Resize(vDebut[nv]);
				vPoids.Resize(vDebut[nv]);
				rempli.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					rempli[i] = vDebut[i];
				for (uint32 i = 0; i < nt; ++i)
					for (uint32 e = 0; e < 3u; ++e) {
						const uint32 a = repos.t[3u * i + e];
						for (uint32 f = 1u; f <= 2u; ++f) {
							const uint32 b = repos.t[3u * i + (e + f) % 3u];
							const float64 l2 = Len2(Sub(repos.p[a], repos.p[b]));
							vListe[rempli[a]] = b;
							vPoids[rempli[a]++] = 1.0 / (l2 > 1e-12 ? l2 : 1e-12);
						}
					}
				// la zone et la couronne
				wsum.Resize(nv);
				wEp.Resize(nv);
				zone.Resize(nv);
				hc.Resize(nv);
				attache.Resize(nv);
				for (uint32 i = 0; i < nv; ++i) {
					wsum[i] = 0.0;
					wEp[i] = 0.0;
					zone[i] = 0u;
					hc[i] = 0.0;
					attache[i] = -1;
				}
				for (uint32 b = 0; b < nos; ++b)
					for (uint32 k = Pl.debut[b]; k < Pl.debut[b + 1u]; ++k) {
						wsum[Pl.sommets[k]] += (float64)Pl.poids[k];
						if (estEpaule[b])
							wEp[Pl.sommets[k]] += (float64)Pl.poids[k];
					}
				zl.Clear();
				for (uint32 i = 0; i < nv; ++i)
					if (vDebut[i + 1u] > vDebut[i] && wsum[i] > 0.0 && wEp[i] > 1e-4 * wsum[i]) {
						zone[i] = 1u;
						zl.PushBack(i);
					}
				uint32 nCour = 0u;
				for (usize z = 0; z < zl.Size(); ++z)
					for (uint32 k = vDebut[zl[z]]; k < vDebut[zl[z] + 1u]; ++k)
						if (zone[vListe[k]] == 0u) {
							zone[vListe[k]] = 2u;
							++nCour;
						}
				// les candidats
				lc.Clear();
				for (uint32 b = 0; b < nos; ++b)
					for (uint32 k = Pl.debut[b]; k < Pl.debut[b + 1u]; ++k)
						if (zone[Pl.sommets[k]] != 0u) {
							jDe[b] = (int32)lc.Size();
							lc.PushBack(b);
							break;
						}
				const uint32 nc = (uint32)lc.Size();
				// l'os vu le plus proche de chaque sommet de la zone
				static Grille g;
				Construire(g, repos);
				NkVector<float64> dc;
				NkVector<V3> qc;
				NkVector<uint8> pris;
				dc.Resize(nc);
				qc.Resize(nc);
				pris.Resize(nc);
				uint32 sansVu = 0u;
				for (usize z = 0; z < zl.Size(); ++z) {
					const uint32 i = zl[z];
					const V3 &p = repos.p[i];
					for (uint32 j = 0; j < nc; ++j) {
						const int32 ti = S.os[lc[j]].teteIndex, qi = S.os[lc[j]].queueIndex;
						pris[j] = 0u;
						dc[j] = 1e300;
						if (ti < 0 || qi < 0)
							continue;
						const math::NkVec3f &a = J[(uint32)ti];
						const math::NkVec3f &b = J[(uint32)qi];
						dc[j] = DistSeg2(p, Fv(0.1 * a.x, 0.1 * a.y, 0.1 * a.z), Fv(0.1 * b.x, 0.1 * b.y, 0.1 * b.z), qc[j]);
					}
					for (;;) {
						int32 jm = -1;
						for (uint32 j = 0; j < nc; ++j)
							if (!pris[j] && dc[j] < 1e299 && (jm < 0 || dc[j] < dc[(uint32)jm]))
								jm = (int32)j;
						if (jm < 0)
							break;
						pris[(uint32)jm] = 1u;
						const V3 dir = Sub(qc[(uint32)jm], p);
						const float64 l = math::NkSqrt(Len2(dir));
						const V3 p0 = l > 4e-4 ? Add(p, Mul(dir, 2e-4 / l)) : p;
						if (l <= 4e-4 || !SegmentCoupe(g, repos, p0, qc[(uint32)jm], i)) {
							attache[i] = jm;
							hc[i] = c / (dc[(uint32)jm] > 1e-8 ? dc[(uint32)jm] : 1e-8);
							break;
						}
					}
					if (attache[i] < 0)
						++sansVu;
				}
				// la diffusion, candidat par candidat (depart : les poids lisses normalises)
				w.Resize((usize)nc * nv);
				for (usize k = 0; k < w.Size(); ++k)
					w[k] = 0.0;
				for (uint32 j = 0; j < nc; ++j)
					for (uint32 k = Pl.debut[lc[j]]; k < Pl.debut[lc[j] + 1u]; ++k) {
						const uint32 v = Pl.sommets[k];
						if (wsum[v] > 0.0)
							w[(usize)j * nv + v] = (float64)Pl.poids[k] / wsum[v];
					}
				uint32 itMax = 0u;
				for (uint32 j = 0; j < nc; ++j) {
					float64 *wj = &w[(usize)j * nv];
					uint32 it = 0u;
					for (; it < 20000u; ++it) {
						float64 ecart = 0.0;
						for (usize z = 0; z < zl.Size(); ++z) {
							const uint32 i = zl[z];
							float64 num = attache[i] == (int32)j ? hc[i] : 0.0;
							float64 den = hc[i];
							for (uint32 k = vDebut[i]; k < vDebut[i + 1u]; ++k) {
								num += vPoids[k] * wj[vListe[k]];
								den += vPoids[k];
							}
							const float64 nouveau = wj[i] + 1.8 * (num / den - wj[i]);
							const float64 d = math::NkFabs(nouveau - wj[i]);
							if (d > ecart)
								ecart = d;
							wj[i] = nouveau;
						}
						if (ecart < 1e-9)
							break;
					}
					if (it > itMax)
						itMax = it;
				}
				// les nouveaux poids : la zone remplacee (meme somme par sommet), le reste garde
				somme.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					somme[i] = 0.0;
				for (usize z = 0; z < zl.Size(); ++z)
					for (uint32 j = 0; j < nc; ++j) {
						float64 &x = w[(usize)j * nv + zl[z]];
						if (x < 0.0)
							x = 0.0;
						somme[zl[z]] += x;
					}
				static avatar::NkMhPoids N;
				N.debut.Resize(nos + 1u);
				N.sommets.Clear();
				N.poids.Clear();
				N.debut[0] = 0u;
				for (uint32 b = 0; b < nos; ++b) {
					for (uint32 k = Pl.debut[b]; k < Pl.debut[b + 1u]; ++k)
						if (zone[Pl.sommets[k]] != 1u) {
							N.sommets.PushBack(Pl.sommets[k]);
							N.poids.PushBack(Pl.poids[k]);
						}
					if (jDe[b] >= 0)
						for (usize z = 0; z < zl.Size(); ++z) {
							const uint32 i = zl[z];
							const float64 x = somme[i] > 0.0 ? w[(usize)jDe[b] * nv + i] / somme[i] : 0.0;
							if (x > 1e-5) {
								N.sommets.PushBack(i);
								N.poids.PushBack((float32)(x * wsum[i]));
							}
						}
					N.debut[b + 1u] = (uint32)N.sommets.Size();
				}
				Pl.debut.Resize(N.debut.Size());
				for (usize k = 0; k < N.debut.Size(); ++k)
					Pl.debut[k] = N.debut[k];
				Pl.sommets.Resize(N.sommets.Size());
				Pl.poids.Resize(N.poids.Size());
				for (usize k = 0; k < N.sommets.Size(); ++k) {
					Pl.sommets[k] = N.sommets[k];
					Pl.poids[k] = N.poids[k];
				}
				NkPrintfSortie("RIGCHALEUR c=%.4f zone=%u couronne=%u candidats=%u sans_os_vu=%u iterations_max=%u\n", c,
							   (uint32)zl.Size(), nCour, nc, sansVu, itMax);
			}

			/// (07/12/2026, nkcharacter-modele-12) LES FORMES CORRECTRICES DE L'EPAULE ET DE L'AISSELLE (decision du
			/// coordinateur : garder les poids d0, la chaleur coupee). Mesure temoin (mesure_reference.py) : quatre rigs de
			/// reference tiennent le torse et le fut du bras (S1a <= 1,40, S1b <= 1,95 cm, S3 >= 0,845) quand nos poids les
			/// entrainent (2,48 ; 3,73 cm ; 0,725). La forme correctrice d'un sommet de la zone, pour un cote :
			///   delta = g(theta) * (mT * (Torse(r) - p) + mA * (Humerus(r) - p))
			/// p : le skinning, r : le repos, Torse : l'os parent de la clavicule, Humerus : upperarm02 ; g : l'elevation
			/// de l'humerus dans le repere du torse, 0 au repos, 1 a kNkCsRigCorrAngle. mT et mA sont des formes calculees
			/// pour CETTE identite (aucun modelage a la main) : harmoniques (laplacien 1/l^2) entre des ancres anatomiques :
			///  - torse (mT = 1) : plus de 7 cm sous la tete humerale, mediale, a plus de 1,8 rayon du fut de l'humerus ;
			///  - fut (mA = 1) : de 30 a 85 % de l'humerus, a moins de 1,5 rayon (v1 : 35 a 80 %, 1,25 rayon) ;
			///  - zero (mT = mA = 0) : le dessus de l'epaule, le cou et le haut du dos (au-dessus de la tete humerale), le
			///    coude (au-dela de 90 %), et tout ce qui est a plus de 30 cm de la tete humerale hors du torse.
			/// mT + mA <= 1 (principe du maximum). Sans zone (os absents), rien ne change.
			struct CorrEpaule {
					int32 iTorse = -1;
					int32 iHum1 = -1;
					int32 iHum2 = -1;
					V3 gh;
					V3 cd;
					float64 th0 = 0.0;
					NkVector<uint32> sommets;
					NkVector<float64> mT;
					NkVector<float64> mA;
			};

			float64 ElevationDeg(const V3 &d) {
				return math::NkAtan2(math::NkSqrt(d.x * d.x + d.z * d.z), -d.y) * (180.0 / 3.14159265358979323846);
			}

			void PreparerCorrEpaule(const avatar::NkMhSquelette &S, const NkVector<math::NkVec3f> &J, const Maillage &repos,
									const avatar::NkMhPoids &W, int32 cote, CorrEpaule &c) {
				c.sommets.Resize(0u);
				c.mT.Resize(0u);
				c.mA.Resize(0u);
				const char *const kNoms[2][4] = {{"clavicle.L", "upperarm01.L", "upperarm02.L", "lowerarm01.L"},
												 {"clavicle.R", "upperarm01.R", "upperarm02.R", "lowerarm01.R"}};
				const int32 iClav = TrouverOs(S, kNoms[cote][0]);
				c.iHum1 = TrouverOs(S, kNoms[cote][1]);
				c.iHum2 = TrouverOs(S, kNoms[cote][2]);
				const int32 iAvb = TrouverOs(S, kNoms[cote][3]);
				if (iClav < 0 || c.iHum1 < 0 || c.iHum2 < 0 || iAvb < 0 || S.os[(uint32)iClav].parentIndex < 0 ||
					S.os[(uint32)c.iHum1].teteIndex < 0 || S.os[(uint32)iAvb].teteIndex < 0)
					return;
				c.iTorse = S.os[(uint32)iClav].parentIndex;
				const math::NkVec3f &jg = J[(uint32)S.os[(uint32)c.iHum1].teteIndex];
				const math::NkVec3f &jc = J[(uint32)S.os[(uint32)iAvb].teteIndex];
				c.gh = Fv(0.1 * jg.x, 0.1 * jg.y, 0.1 * jg.z);
				c.cd = Fv(0.1 * jc.x, 0.1 * jc.y, 0.1 * jc.z);
				const V3 ab = Sub(c.cd, c.gh);
				const float64 Lh2 = Len2(ab);
				if (Lh2 < 1e-10)
					return;
				c.th0 = ElevationDeg(ab);
				const float64 sx = c.gh.x >= 0.0 ? 1.0 : -1.0;
				const uint32 nv = (uint32)repos.p.Size();
				const uint32 nos = (uint32)S.os.Size();
				static NkVector<int32> dom;
				static NkVector<float64> domW, sPos, rho, m[2];
				static NkVector<uint8> libre;
				static NkVector<uint32> vDebut, vListe, rempli, fut;
				static NkVector<float64> vPoids;
				dom.Resize(nv);
				domW.Resize(nv);
				sPos.Resize(nv);
				rho.Resize(nv);
				libre.Resize(nv);
				for (uint32 i = 0; i < nv; ++i) {
					dom[i] = -1;
					domW[i] = 0.0;
				}
				for (uint32 b = 0; b < nos; ++b)
					for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k)
						if ((float64)W.poids[k] > domW[W.sommets[k]]) {
							domW[W.sommets[k]] = (float64)W.poids[k];
							dom[W.sommets[k]] = (int32)b;
						}
				// la position le long de l'humerus (s) et la distance au segment (en rayons du fut, mediane)
				fut.Resize(0u);
				for (uint32 i = 0; i < nv; ++i) {
					const V3 d = Sub(repos.p[i], c.gh);
					const float64 s = Dot(d, ab) / Lh2;
					const float64 t = s < 0.0 ? 0.0 : (s > 1.0 ? 1.0 : s);
					sPos[i] = s;
					rho[i] = math::NkSqrt(Len2(Sub(d, Mul(ab, t))));
					if ((dom[i] == c.iHum1 || dom[i] == c.iHum2) && s >= 0.3 && s <= 0.9)
						fut.PushBack(i);
				}
				if (fut.Size() < 8u)
					return;
				// la mediane des rayons du fut (tri par insertion, quelques centaines de sommets)
				static NkVector<float64> rf;
				rf.Resize(fut.Size());
				for (usize k = 0; k < fut.Size(); ++k) {
					const float64 x = rho[fut[k]];
					usize j = k;
					while (j > 0u && rf[j - 1u] > x) {
						rf[j] = rf[j - 1u];
						--j;
					}
					rf[j] = x;
				}
				const float64 rb = rf[rf.Size() / 2u];
				if (rb < 1e-6)
					return;
				for (int32 q = 0; q < 2; ++q)
					m[q].Resize(nv);
				uint32 nLibre = 0u;
				for (uint32 i = 0; i < nv; ++i) {
					const V3 &r = repos.p[i];
					const float64 y = r.y - c.gh.y;
					const float64 rr = rho[i] / rb;
					const float64 s = sPos[i];
					const bool dansZone = Len2(Sub(r, c.gh)) < 0.30 * 0.30 && r.x * sx > -0.02;
					float64 t = 0.0, a = 0.0;
					bool l = false;
					if (!dansZone)
						t = y < -0.07 && r.x * sx > -0.02 ? 1.0 : 0.0;
					// v1 (gardee, raison : cTA rendait S3 rouge 5/28, le bord du fut, entre 1,25 et 1,5 rayon et de 30 a
					// 35 %, recevait la forme du torse et s'etranglait) : s >= 0.35 && s <= 0.8 && rr <= 1.25
					else if (s >= 0.30 && s <= 0.85 && rr <= 1.5)
						a = 1.0;
					else if (s > 0.9)
						t = 0.0;
					else if (y < -0.07 && rr >= 1.8 && (r.x - c.gh.x) * sx < -0.01)
						t = 1.0;
					else if (y >= 0.0 && !(rr <= 1.25 && s >= 0.0))
						t = 0.0;
					else
						l = true;
					m[0][i] = t;
					m[1][i] = a;
					libre[i] = l ? 1u : 0u;
					if (l)
						++nLibre;
				}
				// les voisins (deux par triangle), poids 1 / l^2, comme la diffusion de chaleur
				const uint32 nt = repos.NbTri();
				vDebut.Resize(nv + 1u);
				for (uint32 i = 0; i <= nv; ++i)
					vDebut[i] = 0u;
				for (uint32 i = 0; i < 3u * nt; ++i)
					vDebut[repos.t[i] + 1u] += 2u;
				for (uint32 i = 0; i < nv; ++i)
					vDebut[i + 1u] += vDebut[i];
				vListe.Resize(vDebut[nv]);
				vPoids.Resize(vDebut[nv]);
				rempli.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					rempli[i] = vDebut[i];
				for (uint32 i = 0; i < nt; ++i)
					for (uint32 e = 0; e < 3u; ++e) {
						const uint32 a = repos.t[3u * i + e];
						for (uint32 f = 1u; f <= 2u; ++f) {
							const uint32 b = repos.t[3u * i + (e + f) % 3u];
							const float64 l2 = Len2(Sub(repos.p[a], repos.p[b]));
							vListe[rempli[a]] = b;
							vPoids[rempli[a]++] = 1.0 / (l2 > 1e-12 ? l2 : 1e-12);
						}
					}
				// Gauss-Seidel sur-relaxe (1,8) sur les sommets libres, jusqu'a un pas < 1e-7
				uint32 it = 0u;
				for (; it < 4000u; ++it) {
					float64 pas = 0.0;
					for (uint32 i = 0; i < nv; ++i) {
						if (!libre[i] || vDebut[i + 1u] == vDebut[i])
							continue;
						for (int32 q = 0; q < 2; ++q) {
							float64 sw = 0.0, sm = 0.0;
							for (uint32 k = vDebut[i]; k < vDebut[i + 1u]; ++k) {
								sw += vPoids[k];
								sm += vPoids[k] * m[q][vListe[k]];
							}
							const float64 nouv = m[q][i] + 1.8 * (sm / sw - m[q][i]);
							const float64 dv = nouv > m[q][i] ? nouv - m[q][i] : m[q][i] - nouv;
							if (dv > pas)
								pas = dv;
							m[q][i] = nouv;
						}
					}
					if (pas < 1e-7)
						break;
				}
				for (uint32 i = 0; i < nv; ++i) {
					float64 t = m[0][i] < 0.0 ? 0.0 : (m[0][i] > 1.0 ? 1.0 : m[0][i]);
					float64 a = m[1][i] < 0.0 ? 0.0 : (m[1][i] > 1.0 ? 1.0 : m[1][i]);
					if (Len2(Sub(repos.p[i], c.gh)) >= 0.30 * 0.30 || (t <= 1e-6 && a <= 1e-6))
						continue;
					c.sommets.PushBack(i);
					c.mT.PushBack(t);
					c.mA.PushBack(a);
				}
				NkPrintfSortie("RIGCORRPREP cote=%d sommets=%u libres=%u iterations=%u rayon_fut_cm=%.3f theta0_deg=%.3f\n",
							   cote, (uint32)c.sommets.Size(), nLibre, it, 100.0 * rb, c.th0);
			}

			/// La forme correctrice d'un cote ajoutee a la pose (voir CorrEpaule) ; rend g.
			float64 AppliquerCorrEpaule(const CorrEpaule &c, const NkVector<Rigide> &M, const Maillage &repos,
										float64 gainT, float64 gainA, float64 angleDeg, Maillage &pose) {
				if (c.sommets.Size() == 0u || c.iTorse < 0 || (gainT <= 0.0 && gainA <= 0.0))
					return 0.0;
				const Rigide &Mt = M[(uint32)c.iTorse];
				const Rigide &Ma = M[(uint32)c.iHum2];
				const V3 d = Sub(Appliquer(Ma, c.cd), Appliquer(M[(uint32)c.iHum1], c.gh));
				// la direction de l'humerus dans le repere du torse (transposee de la rotation du torse)
				const V3 dl = Fv(Mt.r[0] * d.x + Mt.r[3] * d.y + Mt.r[6] * d.z, Mt.r[1] * d.x + Mt.r[4] * d.y + Mt.r[7] * d.z,
								 Mt.r[2] * d.x + Mt.r[5] * d.y + Mt.r[8] * d.z);
				const float64 den = angleDeg - c.th0;
				if (den <= 1e-6)
					return 0.0;
				float64 g = (ElevationDeg(dl) - c.th0) / den;
				g = g < 0.0 ? 0.0 : (g > 1.0 ? 1.0 : g);
				if (g <= 0.0)
					return 0.0;
				for (usize k = 0; k < c.sommets.Size(); ++k) {
					const uint32 v = c.sommets[k];
					const V3 &p = pose.p[v];
					const V3 vt = Mul(Sub(Appliquer(Mt, repos.p[v]), p), gainT * c.mT[k]);
					const V3 va = Mul(Sub(Appliquer(Ma, repos.p[v]), p), gainA * c.mA[k]);
					pose.p[v] = Add(p, Mul(Add(vt, va), g));
				}
				return g;
			}

		} // namespace

		int32 NkCsValider(const char *maillage, const char *brut) {
			const char *abime = env::GetEnvVar("NK_CS_ABIMER");
			if (abime && !abime[0])
				abime = nullptr;
			static Maillage m;
			if (!LireObj(maillage, m))
				return 2;
			Abimer(m, abime);
			if (abime)
				NkPrintfSortie("VALIDER abime=%s\n", abime);
			static Grille g;
			Construire(g, m);
			MesurerSeul(m, g, "");
			if (!brut || !brut[0])
				return 0;
			static Maillage b;
			if (!LireObj(brut, b))
				return 2;
			static Grille gb;
			Construire(gb, b);
			float64 ab = 0.0, ba = 0.0, abMax = 0.0, baMax = 0.0;
			for (uint32 i = 0; i < (uint32)m.p.Size(); ++i) {
				const float64 d = Proche(gb, b, m.p[i]);
				ab += d;
				abMax = Max2(abMax, d);
			}
			for (uint32 i = 0; i < (uint32)b.p.Size(); ++i) {
				const float64 d = Proche(g, m, b.p[i]);
				ba += d;
				baMax = Max2(baMax, d);
			}
			if (m.p.Size() > 0u)
				ab /= (float64)m.p.Size();
			if (b.p.Size() > 0u)
				ba /= (float64)b.p.Size();
			NkPrintfSortie("VALIDER chamfer_mm=%.4f hausdorff_mm=%.4f vers_brut_moy_mm=%.4f depuis_brut_moy_mm=%.4f\n",
						   500.0 * (ab + ba), 1000.0 * Max2(abMax, baMax), 1000.0 * ab, 1000.0 * ba);
			return 0;
		}

		int32 NkCsValiderRig(const char *donnees, const char *reglages) {
			const char *abime = env::GetEnvVar("NK_CS_ABIMER");
			const bool echanger = abime && Egal(abime, "poids");
			char pq[512] = {0};
			static avatar::NkAvMhDonnees d;
			if (!avatar::NkAvMhCharger(donnees, d, pq, sizeof(pq))) {
				NkPrintfSortie("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			static avatar::NkAvMhPersonnage per;
			if (reglages && !Egal(reglages, "-") && !avatar::NkAvMhLireReglages(reglages, per, pq, sizeof(pq))) {
				NkPrintfSortie("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			static NkVector<math::NkVec3f> G;
			avatar::NkAvMhBilan bilan;
			if (!avatar::NkAvMhConstruire(d, per.global, G, bilan, pq, sizeof(pq))) {
				NkPrintfSortie("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			const uint32 nv = (uint32)G.Size();
			static avatar::NkMhSquelette S;
			static avatar::NkMhPoids P;
			char chemin[600];
			NkSnprintf(chemin, sizeof(chemin), "%s/rigs/default.mhskel", donnees);
			if (!avatar::NkMhLireSquelette(chemin, nv, S, pq, sizeof(pq))) {
				NkPrintfSortie("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			NkSnprintf(chemin, sizeof(chemin), "%s/rigs/default_weights.mhw", donnees);
			// (07/12, nkcharacter-modele-13) NK_CS_RIG_MHW=<fichier .mhw> : des poids de depart transferes d'un rig de
			// reference (essai de banc ; seul UBC, CC0, peut etre livre) a la place des poids MakeHuman ; la suite (lissage,
			// trapeze, aide, formes correctrices) est la meme. Absent ou vide : rien ne change.
			// GARDE EN COMMENTAIRE (raison : jamais construit, memoire libre < 8 Go pendant toute la session ; le banc des
			// poids transferes passe sans lui, par un dossier de donnees a jonctions, NK_CS_DONNEES_BANC de
			// planche_bras.py). A reactiver avec la construction qui le prouve (contre-epreuve : absent = d0 au bit).
			// if (const char *mhw = env::GetEnvVar("NK_CS_RIG_MHW")) {
			// 	if (mhw[0]) {
			// 		NkSnprintf(chemin, sizeof(chemin), "%s", mhw);
			// 		NkPrintfSortie("RIGMHW %s\n", chemin);
			// 	}
			// }
			if (!avatar::NkMhLirePoids(chemin, S, nv, P, pq, sizeof(pq))) {
				NkPrintfSortie("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			// le repos : la forme (decimetres -> metres), les faces du corps, les articulations regressees
			static Maillage repos;
			{
				static avatar::NkMhMaillage src;
				src.sommets = G;
				src.faceDebut = d.base.faceDebut;
				src.faceSommets = d.base.faceSommets;
				src.faceGroupe = d.base.faceGroupe;
				src.groupes = d.base.groupes;
				Depuis(src, 0.1, "body", repos);
			}
			NkVector<math::NkVec3f> J;
			avatar::NkMhPositionsArticulations(S, G, J);
			// (06/12, nkcharacter-modele-4) NK_CS_RIG_ECRIRE=<fichier> : la forme entiere (aides comprises, decimetres)
			// et les articulations, pour le prototype du regresseur et des poids (rig_proto.py) ; rien d'autre ne change
			if (const char *ecrire = env::GetEnvVar("NK_CS_RIG_ECRIRE")) {
				if (ecrire[0]) {
					NkString t;
					char l[160];
					for (uint32 i = 0; i < nv; ++i) {
						NkSnprintf(l, sizeof(l), "v %.6f %.6f %.6f\n", (float64)G[i].x, (float64)G[i].y, (float64)G[i].z);
						t.Append(l);
					}
					for (usize k = 0; k < J.Size(); ++k) {
						NkSnprintf(l, sizeof(l), "j %.6f %.6f %.6f\n", (float64)J[k].x, (float64)J[k].y, (float64)J[k].z);
						t.Append(l);
					}
					NkFile fs(ecrire, NkFileMode::NK_WRITE_BINARY);
					if (fs.IsOpen()) {
						fs.Write(t.Data(), t.Length());
						fs.Close();
					}
				}
			}
			const uint32 nos = (uint32)S.os.Size();
			// (06/12, nkcharacter-modele-4) les poids LISSES sur la surface de CETTE forme (NkCsRig.h, criteres_rig.json) ;
			// NK_CS_RIG_ANCIEN=1 : la mutation de retour (les poids MakeHuman bruts d'avant), elle doit faire rougir RG1
			const char *ancienEnv = env::GetEnvVar("NK_CS_RIG_ANCIEN");
			const bool ancien = ancienEnv && ancienEnv[0] == '1';
			static avatar::NkMhPoids Pl;
			// NK_CS_RIG_TOURS=<n> : le nombre de tours essaye (mise au point sur les formes d'entrainement seulement)
			uint32 tours = kNkCsRigTours;
			if (const char *te = env::GetEnvVar("NK_CS_RIG_TOURS")) {
				if (te[0] >= '0' && te[0] <= '9') {
					tours = 0u;
					for (const char *c = te; *c >= '0' && *c <= '9'; ++c)
						tours = tours * 10u + (uint32)(*c - '0');
				}
			}
			// NK_CS_RIG_PENTE=<par metre, entier> : la pente essayee (mise au point, formes d'entrainement seulement)
			float64 pente = kNkCsRigPente;
			if (const char *pe = env::GetEnvVar("NK_CS_RIG_PENTE")) {
				if (pe[0] >= '0' && pe[0] <= '9') {
					pente = 0.0;
					for (const char *c = pe; *c >= '0' && *c <= '9'; ++c)
						pente = pente * 10.0 + (float64)(*c - '0');
				}
			}
			// G est en decimetres : une pente par metre vaut pente / 10 par decimetre
			if (!ancien)
				NkCsLisserPoids(P, G, repos.t, tours, kNkCsRigPas, 0.1 * pente, Pl);
			// (06/12, nkcharacter-modele-9) LE TRAPEZE SUIT LA CLAVICULE (verdict de Rodolf, ses photos : l'epaule monte vers
			// l'oreille ; C1 rouge partout). Les 40 sommets du dessus de l'epaule portaient ~31 % de ceinture (clavicle.L
			// 18 %, shoulder01.L 13 %) contre ~48 % de cou et de dos (neck01 25 %, spine01 17 %, neck02 6 %) : la ceinture
			// montait sans eux. Pour un sommet deja pondere par une clavicule, trapeze x r du poids du cou et du dos passe
			// a cette clavicule (la plus lourde des deux), r = min(1, part de la clavicule / 0,25) lue AVANT tout
			// transfert : rien ne change loin d'elle. Au repos tout os est a l'identite : le repos ne change pas. Poids
			// lisses seulement (NK_CS_RIG_ANCIEN=1 garde les poids bruts). NK_CS_RIG_TRAPEZE=<k> (0 : la mutation de
			// retour, aucun poids touche) remplace kNkCsRigTrapeze.
			float64 trapeze = kNkCsRigTrapeze;
			if (const char *tz = env::GetEnvVar("NK_CS_RIG_TRAPEZE"))
				trapeze = NkCsLireReel(tz);
			if (!ancien && trapeze > 0.0) {
				const int32 iClavC[2] = {TrouverOs(S, "clavicle.L"), TrouverOs(S, "clavicle.R")};
				const int32 iDonneurs[3] = {TrouverOs(S, "neck01"), TrouverOs(S, "neck02"), TrouverOs(S, "spine01")};
				static NkVector<int32> kClav[2];
				static NkVector<float64> wTot, rTrap;
				wTot.Resize(nv);
				rTrap.Resize(nv);
				for (int32 c = 0; c < 2; ++c) {
					kClav[c].Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						kClav[c][i] = -1;
				}
				for (uint32 i = 0; i < nv; ++i)
					wTot[i] = 0.0;
				for (uint32 b = 0; b < nos; ++b)
					for (uint32 k = Pl.debut[b]; k < Pl.debut[b + 1u]; ++k) {
						wTot[Pl.sommets[k]] += (float64)Pl.poids[k];
						for (int32 c = 0; c < 2; ++c)
							if ((int32)b == iClavC[c])
								kClav[c][Pl.sommets[k]] = (int32)k;
					}
				for (uint32 i = 0; i < nv; ++i) {
					const int32 kL = kClav[0][i], kR = kClav[1][i];
					rTrap[i] = 0.0;
					if ((kL < 0 && kR < 0) || wTot[i] <= 0.0)
						continue;
					const int32 kc = (kR < 0 || (kL >= 0 && Pl.poids[(uint32)kL] >= Pl.poids[(uint32)kR])) ? kL : kR;
					const float64 part = (float64)Pl.poids[(uint32)kc] / wTot[i];
					rTrap[i] = part >= 0.25 ? 1.0 : part / 0.25;
					kClav[0][i] = kc; // la clavicule qui recoit
				}
				uint32 nTrap = 0u;
				float64 transfere = 0.0;
				for (int32 d = 0; d < 3; ++d) {
					if (iDonneurs[d] < 0)
						continue;
					const uint32 b = (uint32)iDonneurs[d];
					for (uint32 k = Pl.debut[b]; k < Pl.debut[b + 1u]; ++k) {
						const uint32 v = Pl.sommets[k];
						if (rTrap[v] <= 0.0)
							continue;
						const uint32 kc = (uint32)kClav[0][v];
						const float64 dw = trapeze * rTrap[v] * (float64)Pl.poids[k];
						Pl.poids[k] = (float32)((float64)Pl.poids[k] - dw);
						Pl.poids[kc] = (float32)((float64)Pl.poids[kc] + dw);
						transfere += dw;
						++nTrap;
					}
				}
				NkPrintfSortie("RIGTRAPEZE trapeze=%.4f entrees=%u poids_transfere=%.6f\n", trapeze, nTrap, transfere);
			}
			// (06/12, nkcharacter-modele-10) les poids de l'epaule par diffusion de chaleur (NkCsRig.h, kNkCsRigChaleur) ;
			// NK_CS_RIG_CHALEUR=<c> (0 : la mutation de retour, aucun poids touche)
			float64 chaleur = kNkCsRigChaleur;
			if (const char *cz = env::GetEnvVar("NK_CS_RIG_CHALEUR"))
				chaleur = NkCsLireReel(cz);
			if (!ancien && chaleur > 0.0)
				PoidsChaleurEpaule(S, J, repos, chaleur, Pl);
			const avatar::NkMhPoids &W = ancien ? P : Pl;
			// (06/12, nkcharacter-modele-10) NK_CS_RIG_POIDS=1 (avec NK_CS_RIG_POSES=<prefixe>) : les poids retenus dans
			// <prefixe>.poids.txt (« o <os> <nom> » puis « w <os> <sommet> <poids> »), pour la carte des poids
			if (const char *pp = env::GetEnvVar("NK_CS_RIG_POIDS")) {
				const char *prefixe = env::GetEnvVar("NK_CS_RIG_POSES");
				if (pp[0] == '1' && prefixe && prefixe[0]) {
					char chemin[700];
					NkSnprintf(chemin, sizeof(chemin), "%s.poids.txt", prefixe);
					NkString t;
					char l[200];
					for (uint32 b = 0; b < nos; ++b) {
						NkSnprintf(l, sizeof(l), "o %u %s\n", b, S.os[b].nom.Data());
						t.Append(l);
						for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k) {
							NkSnprintf(l, sizeof(l), "w %u %u %.7f\n", b, W.sommets[k], (float64)W.poids[k]);
							t.Append(l);
						}
					}
					NkFile fs(chemin, NkFileMode::NK_WRITE_BINARY);
					if (fs.IsOpen()) {
						fs.Write(t.Data(), t.Length());
						fs.Close();
					}
				}
			}
			// les sommets du corps sans poids resteraient au repos : comptes
			NkVector<float64> wsum;
			wsum.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				wsum[i] = 0.0;
			for (uint32 b = 0; b < nos; ++b)
				for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k)
					wsum[W.sommets[k]] += (float64)W.poids[k];
			NkVector<uint8> dansCorps;
			dansCorps.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				dansCorps[i] = 0u;
			for (usize k = 0; k < repos.t.Size(); ++k)
				dansCorps[repos.t[k]] = 1u;
			uint32 sansPoids = 0u;
			for (uint32 i = 0; i < nv; ++i)
				if (dansCorps[i] && wsum[i] <= 0.0)
					++sansPoids;
			static Grille g0;
			Construire(g0, repos);
			const Region aucune = Region();
			uint32 r0 = 0u, nEx = 0u;
			V3 ex[1];
			const uint32 ai0 = AutoIntersections(repos, g0, aucune, r0, ex, 0u, nEx);
			const float64 vol0 = Volume(repos);
			NkPrintfSortie("RIG repos os=%u sommets_corps_sans_poids=%u triangles=%u auto_intersections=%u volume_l=%.3f%s "
						   "poids=%s\n",
						   nos, sansPoids, repos.NbTri(), ai0, 1000.0 * vol0, echanger ? " ABIME=poids" : "",
						   ancien ? "bruts(NK_CS_RIG_ANCIEN)" : "lisses");
			// (06/12, nkcharacter-modele-5) NK_CS_RIG_MODE = lineaire | dqs | mixte (criteres_rig.json, trois voies mesurees)
			int32 modeSkin = kNkCsRigMode;
			if (const char *me = env::GetEnvVar("NK_CS_RIG_MODE")) {
				if (me[0] == 'l')
					modeSkin = 0;
				else if (me[0] == 'd')
					modeSkin = 1;
				else if (me[0] == 'm')
					modeSkin = 2;
			}
			NkVector<float64> partOs;
			partOs.Resize(nos);
			for (uint32 b = 0; b < nos; ++b)
				partOs[b] = PartDqsMixte(S.os[b].nom);
			// (06/12, nkcharacter-modele-6) NK_CS_RIG_COS0=1 : l'ancien compte des retournees (cosinus < 0, non
			// deterministe a 90 deg exacts), pour la contre-epreuve seulement
			bool ancienCompte = false;
			if (const char *c0 = env::GetEnvVar("NK_CS_RIG_COS0"))
				ancienCompte = c0[0] == '1';
			NkPrintfSortie("RIGMODE skinning=%s retournees=%s\n",
						   modeSkin == 1 ? "dqs" : (modeSkin == 2 ? "mixte" : "lineaire"),
						   ancienCompte ? "cos<0(NK_CS_RIG_COS0)" : "cos<-0.01");
			const int32 ia = TrouverOs(S, "lowerarm01.L");
			const int32 ib = TrouverOs(S, "upperarm01.L");
			float64 pireEtirement = 0.0;
			uint32 pireRetournees = 0u;
			static Maillage pose;
			static Grille gp;
			NkVector<Rigide> M;
			M.Resize(nos);
			NkVector<uint8> fait;
			fait.Resize(nos);
			// (06/12, nkcharacter-modele-6) NK_CS_RIG_JEU=bras : le jeu du bras leve (kPosesBras) au lieu des six poses ;
			// NK_CS_RIG_DELTA_DEG=<d> : ajoute d degres a chaque pose (banc du compte deterministe : un d de 1e-6 ne doit
			// changer aucun compte) ; NK_CS_RIG_RYTHME=<k> : le rythme scapulo-humeral (kNkCsRigRythme) ;
			// NK_CS_RIG_DQS_SANS_T=1 : la mutation du banc de justesse du DQS (la translation duale oubliee).
			bool jeuBras = false;
			if (const char *je = env::GetEnvVar("NK_CS_RIG_JEU"))
				jeuBras = je[0] == 'b';
			float64 deltaDeg = 0.0;
			if (const char *dd = env::GetEnvVar("NK_CS_RIG_DELTA_DEG"))
				deltaDeg = NkCsLireReel(dd);
			float64 rythme = kNkCsRigRythme;
			if (const char *ry = env::GetEnvVar("NK_CS_RIG_RYTHME"))
				rythme = NkCsLireReel(ry);
			bool dqsSansT = false;
			if (const char *st = env::GetEnvVar("NK_CS_RIG_DQS_SANS_T"))
				dqsSansT = st[0] == '1';
			const int32 iClav = TrouverOs(S, "clavicle.L");
			const int32 iEpa = TrouverOs(S, "shoulder01.L");
			// (06/12, nkcharacter-modele-8) le chemin du bras leve (kNkCsRigChemin, NK_CS_RIG_CHEMIN=0 : rotation minimale)
			// et l'articulation de torsion du bras (kNkCsRigTorsionHaut, NK_CS_RIG_TORSION_HAUT=1 : sans elle)
			float64 cheminRig = kNkCsRigChemin;
			if (const char *ch = env::GetEnvVar("NK_CS_RIG_CHEMIN"))
				cheminRig = NkCsLireReel(ch);
			float64 torsionHaut = kNkCsRigTorsionHaut;
			if (const char *tr = env::GetEnvVar("NK_CS_RIG_TORSION_HAUT"))
				torsionHaut = NkCsLireReel(tr);
			const int32 iHum2 = TrouverOs(S, "upperarm02.L");
			// (06/12, nkcharacter-modele-10) le coude tendu dans le jeu du bras (kNkCsRigCoude ; NK_CS_RIG_COUDE=0 : le coude
			// du repos, la mutation de retour)
			int32 coudeRig = kNkCsRigCoude;
			if (const char *cd = env::GetEnvVar("NK_CS_RIG_COUDE"))
				coudeRig = cd[0] == '1' ? 1 : 0;
			const int32 iPoignet = TrouverOs(S, "wrist.L");
			// (06/12, nkcharacter-modele-7) L'ARTICULATION D'AIDE DE L'EPAULE (planche du bras leve : le dessus de l'epaule
			// s'ecrase, epaisseur 0,79 a 160 deg). Dans la zone de transition, un sommet melange la ceinture (parent) et
			// l'humerus : sous une rotation gleno-humerale de 80 deg, la moyenne lineaire de deux poses tire le point vers
			// la corde (rayon x cos 40 deg = 0,77). L'aide, enfant du parent de upperarm01, tourne de la MOITIE de la
			// rotation locale de l'humerus autour de la tete humerale ; elle recoit h = aide x 2 min(A, 1 - A) du poids
			// (A : la part du sous-arbre du bras), pris pour moitie au bras et pour moitie au reste. A A = 0,5 : tout le
			// poids sur l'aide, le point tourne rigidement de la moitie, rayon garde. NK_CS_RIG_AIDE=<k> (0 : sans aide,
			// la mutation de retour) remplace kNkCsRigAide.
			float64 aide = kNkCsRigAide;
			if (const char *ai = env::GetEnvVar("NK_CS_RIG_AIDE"))
				aide = NkCsLireReel(ai);
			const int32 iBrasC[2] = {TrouverOs(S, "upperarm01.L"), TrouverOs(S, "upperarm01.R")};
			NkVector<uint8> brasDe; // 0 : hors des bras ; 1 : sous-arbre gauche ; 2 : droit
			brasDe.Resize(nos);
			for (uint32 b = 0; b < nos; ++b) {
				brasDe[b] = 0u;
				for (int32 a = (int32)b; a >= 0; a = S.os[(uint32)a].parentIndex) {
					if (a == iBrasC[0])
						brasDe[b] = 1u;
					else if (a == iBrasC[1])
						brasDe[b] = 2u;
					if (brasDe[b])
						break;
				}
			}
			NkVector<float64> partBras, hAide;
			NkVector<uint8> coteAide;
			partBras.Resize(nv);
			hAide.Resize(nv);
			coteAide.Resize(nv);
			for (uint32 i = 0; i < nv; ++i) {
				partBras[i] = 0.0;
				hAide[i] = 0.0;
				coteAide[i] = 0u;
			}
			for (uint32 b = 0; b < nos; ++b)
				if (brasDe[b])
					for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k) {
						const uint32 v = W.sommets[k];
						partBras[v] += (float64)W.poids[k];
						coteAide[v] = brasDe[b];
					}
			uint32 nAide = 0u;
			for (uint32 i = 0; i < nv; ++i) {
				if (wsum[i] <= 0.0 || coteAide[i] == 0u) {
					coteAide[i] = 0u;
					continue;
				}
				const float64 A = partBras[i] / wsum[i];
				partBras[i] = A;
				const float64 m = A < 1.0 - A ? A : 1.0 - A;
				hAide[i] = aide * 2.0 * (m > 0.0 ? m : 0.0);
				if (hAide[i] > 1e-9)
					++nAide;
				else
					coteAide[i] = 0u;
			}
			// le facteur du poids de l'os b au sommet v (1 hors de la zone de l'aide)
			auto facteurAide = [&](uint32 b, uint32 v) -> float64 {
				if (coteAide[v] == 0u)
					return 1.0;
				const float64 A = partBras[v];
				const float64 h = hAide[v];
				if (brasDe[b] == coteAide[v])
					return A > 1e-12 ? (A - 0.5 * h) / A : 1.0;
				return 1.0 - A > 1e-12 ? (1.0 - A - 0.5 * h) / (1.0 - A) : 1.0;
			};
			Rigide Haide[2];
			NkPrintfSortie("RIGAIDE aide=%.4f sommets=%u\n", aide, nAide);
			// (07/12, nkcharacter-modele-12) les formes correctrices de l'epaule et de l'aisselle (NkCsRig.h) ;
			// NK_CS_RIG_CORR_TORSE, NK_CS_RIG_CORR_BRAS, NK_CS_RIG_CORR_ANGLE les remplacent (0 et 0 : la mutation de retour)
			float64 corrTorse = kNkCsRigCorrTorse;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_TORSE"))
				corrTorse = NkCsLireReel(e);
			float64 corrBras = kNkCsRigCorrBras;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_BRAS"))
				corrBras = NkCsLireReel(e);
			float64 corrAngle = kNkCsRigCorrAngle;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_ANGLE"))
				corrAngle = NkCsLireReel(e);
			static CorrEpaule corrEp[2];
			for (int32 c = 0; c < 2; ++c) {
				corrEp[c].sommets.Resize(0u);
				if (corrTorse > 0.0 || corrBras > 0.0)
					PreparerCorrEpaule(S, J, repos, W, c, corrEp[c]);
			}
			NkPrintfSortie("RIGCORR torse=%.4f bras=%.4f angle_deg=%.2f sommets_g=%u sommets_d=%u\n", corrTorse, corrBras,
						   corrAngle, (uint32)corrEp[0].sommets.Size(), (uint32)corrEp[1].sommets.Size());
			const Pose *jeu = jeuBras ? kPosesBras : kPoses;
			const uint32 nJeu = jeuBras ? (uint32)(sizeof(kPosesBras) / sizeof(kPosesBras[0]))
										: (uint32)(sizeof(kPoses) / sizeof(kPoses[0]));
			NkPrintfSortie("RIGJEU %s delta_deg=%.9f rythme=%.4f dqs_sans_t=%d\n", jeuBras ? "bras" : "six_poses", deltaDeg,
						   rythme, dqsSansT ? 1 : 0);
			for (uint32 ip = 0; ip < nJeu; ++ip) {
				const Pose &ps = jeu[ip];
				const int32 cible = TrouverOs(S, ps.os);
				if (cible < 0 || S.os[(uint32)cible].teteIndex < 0 || S.os[(uint32)cible].queueIndex < 0) {
					NkPrintfSortie("[valider-rig] ECHEC : os %s absent\n", ps.os);
					return 2;
				}
				const math::NkVec3f &th = J[(uint32)S.os[(uint32)cible].teteIndex];
				const math::NkVec3f &tq = J[(uint32)S.os[(uint32)cible].queueIndex];
				const V3 tete = Fv(0.1 * th.x, 0.1 * th.y, 0.1 * th.z);
				const V3 queue = Fv(0.1 * tq.x, 0.1 * tq.y, 0.1 * tq.z);
				V3 axe = ps.axe == 1 ? Fv(0.0, 1.0, 0.0) : Fv(0.0, 0.0, 1.0);
				if (ps.axe == 0) {
					axe = Cross(Sub(queue, tete), Fv(0.0, 0.0, 1.0));
					const float64 l = math::NkSqrt(Len2(axe));
					axe = l > 1e-12 ? Mul(axe, 1.0 / l) : Fv(1.0, 0.0, 0.0);
				}
				const float64 kRad = 3.14159265358979323846 / 180.0;
				Rigide local = Rotation(axe, (ps.deg + deltaDeg) * kRad, tete);
				// (06/12, nkcharacter-modele-6) le bras leve : la direction visee depuis le bras pendant ; au-dela de
				// max(30 deg, angle du repos), la CEINTURE (clavicle.L autour de la sterno-claviculaire, shoulder01.L
				// autour de l'acromion, moitie chacune) prend rythme x (angle - seuil), autour du meme axe que le bras ;
				// l'humerus prend le reste, si bien que le bras finit exactement dans la direction visee.
				Rigide localClav, localEpa;
				bool ceinture = false;
				// (06/12, nkcharacter-modele-8) la part de la torsion portee par upperarm02 (l'articulation de torsion)
				Rigide localHum2;
				bool torsion2 = false;
				float64 torsionDeg = 0.0;
				// (06/12, nkcharacter-modele-10) le coude tendu : l'avant-bras (lowerarm01.L) tourne autour du coude, de la
				// direction coude -> poignet du repos vers la direction tete humerale -> coude (rotation minimale)
				Rigide localCoude;
				bool coudeTendu = false;
				if (ps.bras != 0 && coudeRig == 1 && ia >= 0 && iPoignet >= 0 && S.os[(uint32)ia].teteIndex >= 0 &&
					S.os[(uint32)iPoignet].teteIndex >= 0) {
					const math::NkVec3f &ce = J[(uint32)S.os[(uint32)ia].teteIndex];
					const math::NkVec3f &cp = J[(uint32)S.os[(uint32)iPoignet].teteIndex];
					const V3 coude = Fv(0.1 * ce.x, 0.1 * ce.y, 0.1 * ce.z);
					const V3 dh = Sub(coude, tete);
					const V3 da = Sub(Fv(0.1 * cp.x, 0.1 * cp.y, 0.1 * cp.z), coude);
					if (Len2(dh) > 1e-12 && Len2(da) > 1e-12) {
						localCoude = RotationMinimale(Mul(da, 1.0 / math::NkSqrt(Len2(da))),
													  Mul(dh, 1.0 / math::NkSqrt(Len2(dh))), coude);
						coudeTendu = true;
					}
				}
				if (ps.bras != 0) {
					V3 d0 = Sub(queue, tete);
					d0 = Mul(d0, 1.0 / math::NkSqrt(Len2(d0)));
					const float64 th = (ps.deg + deltaDeg) * kRad;
					const float64 sx = d0.x >= 0.0 ? 1.0 : -1.0;
					const V3 dt = ps.bras == 1 ? Fv(sx * math::NkSin(th), -math::NkCos(th), 0.0)
											   : Fv(0.0, -math::NkCos(th), math::NkSin(th));
					const float64 th0 = math::NkAtan2(math::NkSqrt(d0.x * d0.x + d0.z * d0.z), -d0.y);
					const float64 seuil = th0 > 30.0 * kRad ? th0 : 30.0 * kRad;
					const float64 st = th > seuil ? rythme * (th - seuil) : 0.0;
					V3 dtl = dt;
					V3 a = Cross(d0, dt);
					const float64 la = math::NkSqrt(Len2(a));
					// (06/12, nkcharacter-modele-8) le chemin anatomique : l'axe L qui leve le bras pendant vers dt (lateral
					// devant, antero-posterieur sur le cote) ; la ceinture tourne alors autour de L, comme l'humerus.
					const V3 bas = Fv(0.0, -1.0, 0.0);
					V3 axeL = Cross(bas, dt);
					const float64 lL = math::NkSqrt(Len2(axeL));
					const bool anatomique = cheminRig > 0.5 && lL > 1e-12;
					if (anatomique)
						axeL = Mul(axeL, 1.0 / lL);
					if (st > 0.0 && la > 1e-12 && iClav >= 0 && iEpa >= 0 && S.os[(uint32)iClav].teteIndex >= 0 &&
						S.os[(uint32)iEpa].teteIndex >= 0) {
						a = Mul(a, 1.0 / la);
						const V3 axeC = anatomique ? axeL : a;
						const math::NkVec3f &hc = J[(uint32)S.os[(uint32)iClav].teteIndex];
						const math::NkVec3f &he = J[(uint32)S.os[(uint32)iEpa].teteIndex];
						localClav = Rotation(axeC, 0.5 * st, Fv(0.1 * hc.x, 0.1 * hc.y, 0.1 * hc.z));
						localEpa = Rotation(axeC, 0.5 * st, Fv(0.1 * he.x, 0.1 * he.y, 0.1 * he.z));
						dtl = Appliquer(Rotation(axeC, -st, Fv(0.0, 0.0, 0.0)), dt);
						ceinture = true;
					}
					local = RotationMinimale(d0, dtl, tete);
					if (anatomique) {
						// pendre, puis lever autour de L du reste de l'angle (la ceinture a pris st) : la direction finale est
						// dtl, comme la rotation minimale S ; les deux different d'une torsion tau autour de d0 :
						// anatomique = S o Torsion(d0, tau). tau se lit sur un vecteur p perpendiculaire a d0.
						const Rigide anat = Composer(Rotation(axeL, th - (ceinture ? st : 0.0), tete),
													 RotationMinimale(d0, bas, tete));
						V3 pT = Cross(d0, Fv(0.0, 0.0, 1.0));
						if (Len2(pT) < 1e-12)
							pT = Cross(d0, Fv(1.0, 0.0, 0.0));
						pT = Mul(pT, 1.0 / math::NkSqrt(Len2(pT)));
						const V3 origine = Fv(0.0, 0.0, 0.0);
						const V3 pA = Sub(Appliquer(anat, pT), Appliquer(anat, origine));
						const V3 pS = Sub(Appliquer(local, pT), Appliquer(local, origine));
						const float64 tau = math::NkAtan2(Dot(Cross(pS, pA), dtl), Dot(pS, pA));
						torsionDeg = tau / kRad;
						// l'articulation de torsion : upperarm01 garde torsionHaut x tau, upperarm02 le reste, autour du
						// meme axe (d0 par la tete humerale) : le coude et la main finissent comme `anat`.
						if (iHum2 >= 0 && iHum2 != cible && S.os[(uint32)iHum2].parentIndex == cible) {
							local = Composer(local, Rotation(d0, torsionHaut * tau, tete));
							localHum2 = Rotation(d0, (1.0 - torsionHaut) * tau, tete);
							torsion2 = true;
						} else
							local = anat;
					}
					NkPrintfSortie("RIGBRAS %s angle_repos_deg=%.2f vise_deg=%.2f ceinture_deg=%.3f\n", ps.nom, th0 / kRad,
								   th / kRad, ceinture ? st / kRad : 0.0);
					if (anatomique)
						NkPrintfSortie("RIGTORSION %s torsion_deg=%.3f part_haut=%.4f articulation=%d\n", ps.nom, torsionDeg,
									   torsionHaut, torsion2 ? 1 : 0);
				}
				// du parent vers l'enfant (passes jusqu'a ce que tout soit fait)
				for (uint32 b = 0; b < nos; ++b)
					fait[b] = 0u;
				for (uint32 passe = 0; passe < nos; ++passe) {
					bool reste = false;
					for (uint32 b = 0; b < nos; ++b) {
						if (fait[b])
							continue;
						const int32 par = S.os[b].parentIndex;
						if (par >= 0 && !fait[(uint32)par]) {
							reste = true;
							continue;
						}
						const Rigide base = par >= 0 ? M[(uint32)par] : Rigide();
						if ((int32)b == cible)
							M[b] = Composer(base, local);
						else if (ceinture && (int32)b == iClav)
							M[b] = Composer(base, localClav);
						else if (ceinture && (int32)b == iEpa)
							M[b] = Composer(base, localEpa);
						else if (torsion2 && (int32)b == iHum2)
							M[b] = Composer(base, localHum2);
						else if (coudeTendu && (int32)b == ia)
							M[b] = Composer(base, localCoude);
						else
							M[b] = base;
						fait[b] = 1u;
					}
					if (!reste)
						break;
				}
				// (06/12, nkcharacter-modele-7) l'aide de chaque epaule : le parent de upperarm01, puis la moitie de la
				// rotation locale de l'humerus (identite si l'humerus n'est pas l'os pose)
				for (int32 c = 0; c < 2; ++c) {
					Haide[c] = Rigide();
					if (iBrasC[c] < 0)
						continue;
					const int32 par = S.os[(uint32)iBrasC[c]].parentIndex;
					const Rigide base = par >= 0 ? M[(uint32)par] : Rigide();
					const int32 ti = S.os[(uint32)iBrasC[c]].teteIndex;
					if (iBrasC[c] == cible && ti >= 0) {
						const math::NkVec3f &tb = J[(uint32)ti];
						Haide[c] = Composer(base, DemiRotation(local, Fv(0.1 * tb.x, 0.1 * tb.y, 0.1 * tb.z)));
					} else
						Haide[c] = base;
				}
				// le skinning lineaire
				pose.p.Resize(nv);
				pose.faceDebut = repos.faceDebut;
				pose.faceSommets = repos.faceSommets;
				pose.t = repos.t;
				for (uint32 i = 0; i < nv; ++i)
					pose.p[i] = Fv(0.0, 0.0, 0.0);
				for (uint32 b = 0; b < nos; ++b) {
					uint32 bt = b;
					if (echanger && (int32)b == ia)
						bt = (uint32)ib;
					else if (echanger && (int32)b == ib)
						bt = (uint32)ia;
					for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k) {
						const uint32 v = W.sommets[k];
						pose.p[v] = Add(pose.p[v],
										Mul(Appliquer(M[bt], repos.p[v]), (float64)W.poids[k] * facteurAide(b, v)));
					}
				}
				// (06/12, nkcharacter-modele-7) la part de l'aide (en unites de wsum, divisee ensuite comme les autres)
				for (uint32 i = 0; i < nv; ++i)
					if (coteAide[i])
						pose.p[i] = Add(pose.p[i], Mul(Appliquer(Haide[coteAide[i] - 1u], repos.p[i]), hAide[i] * wsum[i]));
				for (uint32 i = 0; i < nv; ++i)
					pose.p[i] = wsum[i] > 0.0 ? Mul(pose.p[i], 1.0 / wsum[i]) : repos.p[i];
				// (06/12, nkcharacter-modele-5) DQS ou mixte : p = (1 - a) lineaire + a DQS, a = la part du DQS du sommet
				// (1 partout en dqs ; la moyenne ponderee de PartDqsMixte de ses os en mixte). Signes alignes sur l'os de
				// plus grand poids du sommet.
				if (modeSkin != 0) {
					static NkVector<QuatDual> Q, acc;
					static NkVector<uint32> refOs;
					static NkVector<float64> refPoids, partSommet;
					Q.Resize(nos);
					acc.Resize(nv);
					refOs.Resize(nv);
					refPoids.Resize(nv);
					partSommet.Resize(nv);
					for (uint32 b = 0; b < nos; ++b) {
						uint32 bt = b;
						if (echanger && (int32)b == ia)
							bt = (uint32)ib;
						else if (echanger && (int32)b == ib)
							bt = (uint32)ia;
						Q[b] = VersQuatDual(M[bt]);
						if (dqsSansT)
							for (int32 c = 0; c < 4; ++c)
								Q[b].d[c] = 0.0;
					}
					for (uint32 i = 0; i < nv; ++i) {
						for (int32 c = 0; c < 4; ++c) {
							acc[i].r[c] = 0.0;
							acc[i].d[c] = 0.0;
						}
						refOs[i] = 0u;
						refPoids[i] = -1.0;
						partSommet[i] = 0.0;
					}
					for (uint32 b = 0; b < nos; ++b)
						for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k) {
							const uint32 v = W.sommets[k];
							const float64 w = (float64)W.poids[k];
							if (w > refPoids[v]) {
								refPoids[v] = w;
								refOs[v] = b;
							}
							partSommet[v] += w * (modeSkin == 1 ? 1.0 : partOs[b]);
						}
					for (uint32 b = 0; b < nos; ++b)
						for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k) {
							const uint32 v = W.sommets[k];
							const QuatDual &q = Q[b];
							const QuatDual &qr = Q[refOs[v]];
							const float64 pr = q.r[0] * qr.r[0] + q.r[1] * qr.r[1] + q.r[2] * qr.r[2] + q.r[3] * qr.r[3];
							const float64 wf = (float64)W.poids[k] * facteurAide(b, v);
							const float64 w = pr < 0.0 ? -wf : wf;
							for (int32 c = 0; c < 4; ++c) {
								acc[v].r[c] += w * q.r[c];
								acc[v].d[c] += w * q.d[c];
							}
						}
					// (06/12, nkcharacter-modele-7) l'aide de l'epaule, signe aligne comme les os
					QuatDual qAide[2] = {VersQuatDual(Haide[0]), VersQuatDual(Haide[1])};
					if (dqsSansT)
						for (int32 c = 0; c < 4; ++c) {
							qAide[0].d[c] = 0.0;
							qAide[1].d[c] = 0.0;
						}
					for (uint32 i = 0; i < nv; ++i) {
						if (!coteAide[i])
							continue;
						const QuatDual &q = qAide[coteAide[i] - 1u];
						const QuatDual &qr = Q[refOs[i]];
						const float64 pr = q.r[0] * qr.r[0] + q.r[1] * qr.r[1] + q.r[2] * qr.r[2] + q.r[3] * qr.r[3];
						const float64 w = (pr < 0.0 ? -1.0 : 1.0) * hAide[i] * wsum[i];
						for (int32 c = 0; c < 4; ++c) {
							acc[i].r[c] += w * q.r[c];
							acc[i].d[c] += w * q.d[c];
						}
					}
					for (uint32 i = 0; i < nv; ++i) {
						if (wsum[i] <= 0.0)
							continue;
						const float64 a = partSommet[i] / wsum[i];
						if (a <= 0.0)
							continue;
						const V3 pd = AppliquerQuatDual(acc[i], repos.p[i]);
						pose.p[i] = Add(Mul(pose.p[i], 1.0 - a), Mul(pd, a));
					}
				}
				// (07/12, nkcharacter-modele-12) les formes correctrices de l'epaule et de l'aisselle, apres le skinning
				for (int32 c = 0; c < 2; ++c) {
					const float64 g = AppliquerCorrEpaule(corrEp[c], M, repos, corrTorse, corrBras, corrAngle, pose);
					if (g > 0.0)
						NkPrintfSortie("RIGCORRPOSE %s cote=%d g=%.4f\n", ps.nom, c, g);
				}
				// (06/12, nkcharacter-modele-5) NK_CS_RIG_POSES=<prefixe> : la forme posee (metres, triangles du corps) dans
				// <prefixe>_<pose>.obj, pour la planche avant/apres (rien d'autre ne change ; le repos est la pose a 0 degre)
				if (const char *prefixe = env::GetEnvVar("NK_CS_RIG_POSES")) {
					if (prefixe[0])
						EcrireObjPose(prefixe, ps.nom, pose);
					// (06/12, nkcharacter-modele-10) avec NK_CS_RIG_POIDS=1 : les os poses dans <prefixe>_<pose>.os.txt
					// (« o <nom> r0..r8 t0..t2 », metres), pour porter la tete humerale et le coude sans supposer l'avant-bras
					// rigide avec l'humerus (le coude tendu)
					const char *pp = env::GetEnvVar("NK_CS_RIG_POIDS");
					if (prefixe[0] && pp && pp[0] == '1') {
						char chemin[700];
						NkSnprintf(chemin, sizeof(chemin), "%s_%s.os.txt", prefixe, ps.nom);
						NkString t;
						char l[400];
						for (uint32 b = 0; b < nos; ++b) {
							const Rigide &m = M[b];
							NkSnprintf(l, sizeof(l), "o %s %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f\n",
									   S.os[b].nom.Data(), m.r[0], m.r[1], m.r[2], m.r[3], m.r[4], m.r[5], m.r[6], m.r[7],
									   m.r[8], m.t[0], m.t[1], m.t[2]);
							t.Append(l);
						}
						NkFile fs(chemin, NkFileMode::NK_WRITE_BINARY);
						if (fs.IsOpen()) {
							fs.Write(t.Data(), t.Length());
							fs.Close();
						}
					}
				}
				// (06/12, nkcharacter-modele-6) la rotation LOCALE de chaque sommet : le melange lineaire des rotations de
				// ses os (meme ponderation que le skinning). Une face est « retournee localement » si sa normale posee
				// s'oppose (cosinus < -0,01) a sa normale de repos tournee par la moyenne des rotations de ses 3 sommets :
				// le bras tourne rigidement de 160 deg n'est pas un retournement, l'aisselle qui se replie l'est.
				static NkVector<float64> rotV;
				rotV.Resize(9u * nv);
				for (uint32 i = 0; i < 9u * nv; ++i)
					rotV[i] = 0.0;
				for (uint32 b = 0; b < nos; ++b) {
					uint32 bt = b;
					if (echanger && (int32)b == ia)
						bt = (uint32)ib;
					else if (echanger && (int32)b == ib)
						bt = (uint32)ia;
					for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k) {
						const uint32 v = W.sommets[k];
						const float64 w = wsum[v] > 0.0 ? (float64)W.poids[k] * facteurAide(b, v) / wsum[v] : 0.0;
						for (uint32 c = 0; c < 9u; ++c)
							rotV[9u * v + c] += w * M[bt].r[c];
					}
				}
				// (06/12, nkcharacter-modele-7) la rotation de l'aide, meme ponderation que le skinning
				for (uint32 i = 0; i < nv; ++i)
					if (coteAide[i])
						for (uint32 c = 0; c < 9u; ++c)
							rotV[9u * i + c] += hAide[i] * Haide[coteAide[i] - 1u].r[c];
				for (uint32 i = 0; i < nv; ++i)
					if (wsum[i] <= 0.0)
						for (uint32 c = 0; c < 9u; ++c)
							rotV[9u * i + c] = (c % 4u) == 0u ? 1.0 : 0.0;
				static NkVector<uint32> rougesLoc;
				rougesLoc.Clear();
				// les mesures
				uint32 retournees = 0u;
				float64 etirement = 0.0;
				V3 ouPire; // (06/12, apres la 1re mesure) le milieu de l'arete la plus etiree, pour la localiser
				for (uint32 i = 0; i < repos.NbTri(); ++i) {
					const V3 n0 = Normale(repos, i);
					if (Len2(n0) <= 1e-24)
						continue;
					// (06/12, nkcharacter-modele-6) compte DETERMINISTE. L'ancien test `Dot(n0, n1) < 0.0` comptait une
					// face tournee RIGIDEMENT de 90 deg (genou, coude : cosinus -0,000) selon le dernier chiffre de
					// l'arrondi. Le seuil fixe est celui de la planche (planche_rig.py, cos_max) : cosinus < -0,01, soit
					// plus de 90,57 deg (affiche 90,6). Une normale posee nulle (face ecrasee) donne 0 < 0 : non comptee,
					// comme avant. NK_CS_RIG_COS0=1 rend l'ancien test (la mutation de la contre-epreuve).
					const V3 n1 = Normale(pose, i);
					const float64 kCosRetournee = ancienCompte ? 0.0 : -0.01;
					if (Dot(n0, n1) < kCosRetournee * math::NkSqrt(Len2(n0) * Len2(n1)))
						++retournees;
					{
						float64 r[9] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
						for (uint32 k = 0; k < 3u; ++k) {
							const uint32 v = repos.t[3u * i + k];
							for (uint32 c = 0; c < 9u; ++c)
								r[c] += rotV[9u * v + c];
						}
						const V3 ne = Fv(r[0] * n0.x + r[1] * n0.y + r[2] * n0.z, r[3] * n0.x + r[4] * n0.y + r[5] * n0.z,
										 r[6] * n0.x + r[7] * n0.y + r[8] * n0.z);
						if (Dot(ne, n1) < -0.01 * math::NkSqrt(Len2(ne) * Len2(n1)))
							rougesLoc.PushBack(i);
					}
					for (uint32 k = 0; k < 3u; ++k) {
						const uint32 u = repos.t[3u * i + k];
						const uint32 v = repos.t[3u * i + (k + 1u) % 3u];
						const float64 l0 = Len2(Sub(repos.p[v], repos.p[u]));
						if (l0 <= 1e-18)
							continue;
						const float64 e = math::NkSqrt(Len2(Sub(pose.p[v], pose.p[u])) / l0);
						if (e > etirement) {
							etirement = e;
							ouPire = Mul(Add(repos.p[u], repos.p[v]), 0.5);
						}
					}
				}
				Construire(gp, pose);
				uint32 rp = 0u;
				const uint32 ai = AutoIntersections(pose, gp, aucune, rp, ex, 0u, nEx);
				const V3 qp = Appliquer(M[(uint32)cible], queue);
				NkPrintfSortie("RIG %s retournees=%u part_retournees=%.5f etirement_max=%.4f volume_rel=%.5f "
							   "auto_intersections=%u nouvelles=%d queue_m=%.3f,%.3f,%.3f->%.3f,%.3f,%.3f\n",
							   ps.nom, retournees, repos.NbTri() ? (float64)retournees / (float64)repos.NbTri() : 0.0,
							   etirement, vol0 != 0.0 ? Volume(pose) / vol0 - 1.0 : 0.0, ai, (int)ai - (int)ai0, queue.x,
							   queue.y, queue.z, qp.x, qp.y, qp.z);
				// (06/12, nkcharacter-modele-6) les retournees LOCALES (ligne a part : les lecteurs de la ligne RIG ne
				// changent pas) et, avec NK_CS_RIG_POSES, leurs indices dans <prefixe>_<pose>.rouges pour la planche
				NkPrintfSortie("RIGLOC %s retournees_locales=%u\n", ps.nom, (uint32)rougesLoc.Size());
				if (const char *prefixe = env::GetEnvVar("NK_CS_RIG_POSES")) {
					if (prefixe[0]) {
						char chemin[700];
						NkSnprintf(chemin, sizeof(chemin), "%s_%s.rouges", prefixe, ps.nom);
						NkString t;
						char l[24];
						for (usize k = 0; k < rougesLoc.Size(); ++k) {
							NkSnprintf(l, sizeof(l), "%u\n", rougesLoc[k]);
							t.Append(l);
						}
						NkFile fs(chemin, NkFileMode::NK_WRITE_BINARY);
						if (fs.IsOpen()) {
							fs.Write(t.Data(), t.Length());
							fs.Close();
						}
					}
				}
				// (06/12, apres la 1re mesure : V6c mal pose) l'angle reellement tourne par l'os (repos -> pose), et ou
				// l'arete la plus etiree se trouve (au repos, metres, repere de hm08)
				const V3 d0 = Sub(queue, tete);
				const V3 d1 = Sub(qp, Appliquer(M[(uint32)cible], tete));
				const float64 n01 = math::NkSqrt(Len2(d0) * Len2(d1));
				float64 cosA = n01 > 0.0 ? Dot(d0, d1) / n01 : 1.0;
				cosA = cosA > 1.0 ? 1.0 : (cosA < -1.0 ? -1.0 : cosA);
				// acos par Newton sur cos (sans la bibliotheque standard) : x <- x + (cos x - c) / sin x
				float64 ang = 1.5707963267948966 - cosA;
				for (int32 it = 0; it < 40; ++it) {
					const float64 s = math::NkSin(ang);
					if (math::NkFabs(s) < 1e-12)
						break;
					ang += (math::NkCos(ang) - cosA) / s;
				}
				// (06/12, nkcharacter-modele-4) RG3 de criteres_rig.json : a plus de 12 cm de la tete de l'os tourne, le plus
				// grand ecart de la part du sous-arbre entre les poids lisses et les poids bruts (0 sous NK_CS_RIG_ANCIEN)
				float64 rigidite = 0.0;
				if (!ancien) {
					static NkVector<float64> p0, p1, w0;
					p0.Resize(nv);
					p1.Resize(nv);
					w0.Resize(nv);
					for (uint32 i = 0; i < nv; ++i) {
						p0[i] = 0.0;
						p1[i] = 0.0;
						w0[i] = 0.0;
					}
					for (uint32 b = 0; b < nos; ++b) {
						int32 x = (int32)b;
						bool dedans = false;
						while (x >= 0 && !dedans) {
							dedans = x == cible;
							x = S.os[(uint32)x].parentIndex;
						}
						for (uint32 k = P.debut[b]; k < P.debut[b + 1u]; ++k) {
							w0[P.sommets[k]] += (float64)P.poids[k];
							if (dedans)
								p0[P.sommets[k]] += (float64)P.poids[k];
						}
						if (dedans)
							for (uint32 k = W.debut[b]; k < W.debut[b + 1u]; ++k)
								p1[W.sommets[k]] += (float64)W.poids[k];
					}
					for (uint32 i = 0; i < nv; ++i) {
						if (!dansCorps[i] || w0[i] <= 0.0 || wsum[i] <= 0.0 || Len2(Sub(repos.p[i], tete)) <= 0.12 * 0.12)
							continue;
						const float64 e = math::NkFabs(p1[i] / wsum[i] - p0[i] / w0[i]);
						if (e > rigidite)
							rigidite = e;
					}
				}
				NkPrintfSortie("RIG %s_detail angle_deg=%.4f tete_m=%.3f,%.3f,%.3f pire_m=%.3f,%.3f,%.3f rigidite_12cm=%.4f\n",
							   ps.nom, ang * 180.0 / 3.14159265358979323846, tete.x, tete.y, tete.z, ouPire.x, ouPire.y,
							   ouPire.z, rigidite);
				pireEtirement = Max2(pireEtirement, etirement);
				if (retournees > pireRetournees)
					pireRetournees = retournees;
			}
			NkPrintfSortie("RIG pire etirement_max=%.4f retournees_max=%u\n", pireEtirement, pireRetournees);
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
