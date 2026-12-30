// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsValidateur.cpp
 * @brief Le validateur (06/12/2026) : voir NkCsValidateur.h. Sans la bibliotheque standard (regle de Rodolf).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/NkCsValidateur.h"
#include "NKCharacterStudio/NkCsRig.h"
#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"

#include "NKAnima/Rig/NkAutoRig.h" // (24/12, lot -17) l'IK a deux os de NKAnima (NkSolveTwoBoneIK)
#include "NKAvatar/NkMakeHuman.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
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

			/// Copie un maillage lu (toutes les faces, ou celles du groupe `groupe`), positions multipliees par
			/// `echelle`.
			void Depuis(const avatar::NkMhMesh &src, float64 echelle, const char *groupe, Maillage &m) {
				m.p.Resize(src.vertices.Size());
				for (usize i = 0; i < src.vertices.Size(); ++i)
					m.p[i] = Fv((float64)src.vertices[i].x * echelle, (float64)src.vertices[i].y * echelle,
								(float64)src.vertices[i].z * echelle);
				m.faceDebut.Clear();
				m.faceSommets.Clear();
				m.faceDebut.PushBack(0u);
				for (uint32 f = 0; f < src.NbFaces(); ++f) {
					if (groupe && !(src.groups[src.faceGroup[f]] == NkString(groupe)))
						continue;
					for (uint32 c = src.faceStart[f]; c < src.faceStart[f + 1u]; ++c)
						m.faceSommets.PushBack(src.faceVertices[c]);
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

			/// Les paires de triangles sans sommet commun qui se traversent. Chaque paire n'est testee que dans la
			/// cellule du coin bas de l'intersection de leurs boites.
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
						NkPrintfOutput("VALIDER abime_traverser sommets=%u deplacement_mm=%.1f\n", (unsigned)nb,
									   1000.0 * math::NkSqrt(Len2(dep)));
					}
				}
			}

			bool LireObj(const char *chemin, Maillage &m) {
				static avatar::NkMhMesh src;
				char pq[512] = {0};
				if (!avatar::NkMhReadMesh(chemin, src, pq, sizeof(pq))) {
					NkPrintfOutput("[valider] ECHEC : %s\n", pq);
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
				NkPrintfOutput("VALIDER %ssommets=%u faces=%u triangles=%u part_quads=%.4f pire_rapport_aretes=%.4f\n",
							   prefixe, (unsigned)m.p.Size(), m.NbFaces(), m.NbTri(),
							   m.NbFaces() ? (float64)quads / (float64)m.NbFaces() : 0.0, pireRapport);
				NkPrintfOutput("VALIDER %saretes_incoherentes=%u aretes_non_manifold=%u aretes_de_bord=%u\n", prefixe,
							   inco, nonm, bord);
				NkPrintfOutput("VALIDER %ssymetrie_moy_mm=%.4f symetrie_max_mm=%.4f\n", prefixe, 1000.0 * symMoy,
							   1000.0 * symMax);
				NkPrintfOutput("VALIDER %sauto_intersections=%u%s", prefixe, ai, reg.active ? "" : "\n");
				if (reg.active)
					NkPrintfOutput(" dans_region=%u\n", dansRegion);
				for (uint32 k = 0; k < nEx; ++k)
					NkPrintfOutput("VALIDER %sexemple_intersection_m=%.4f,%.4f,%.4f\n", prefixe, ex[k].x, ex[k].y,
								   ex[k].z);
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
						c.r[3 * i + j] =
							b.r[3 * i] * a.r[j] + b.r[3 * i + 1] * a.r[3 + j] + b.r[3 * i + 2] * a.r[6 + j];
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
			// (06/12) Le skinning a quaternions duaux (DQS, Kavan et al. 2007), mesure contre le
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

			/// (23/12) La part du DQS par os dans la voie « torsion » (NK_CS_RIG_MODE=torsion, un
			/// essai, pas le defaut) : DQS entier sur les os de torsion (humerus bas, avant-bras bas, poignet),
			/// lineaire ailleurs. Le lineaire pince en torsion (rayon x cos(angle/2) au sommet 50/50 : St 0,766 a 80
			/// deg, jeu zones2). `ensemble` (NK_CS_RIG_TORSION_OS) : 0 les trois os ; 1 lowerarm02 et wrist ; 2
			/// lowerarm02 seul.
			float64 PartDqsTorsion(const NkString &nom, int32 ensemble) {
				const char *const kTorsion[] = {"lowerarm02.", "wrist.", "upperarm02."};
				const uint32 n = ensemble == 2 ? 1u : (ensemble == 1 ? 2u : 3u);
				for (uint32 i = 0; i < n; ++i) {
					const char *pre = kTorsion[i];
					const char *a = nom.Data();
					const char *b = pre;
					while (*b && *a == *b) {
						++a;
						++b;
					}
					if (!*b)
						return 1.0;
				}
				return 0.0;
			}

			/// (23/12, lot -16e) La part du DQS par os dans la voie « epaule » (NK_CS_RIG_MODE=epaule, un essai, pas le
			/// defaut ; criteres_dqs_epaule.json) : `part` sur la ceinture et l'humerus des deux cotes (clavicle,
			/// shoulder01, upperarm01, upperarm02), lineaire ailleurs : le melange DQ / LBS contre l'effondrement du
			/// LBS a l'epaule (Kavan et al. 2008).
			float64 PartDqsEpaule(const NkString &nom, float64 part) {
				const char *const kEpaule[] = {"clavicle.", "shoulder01.", "upperarm01.", "upperarm02."};
				for (const char *pre : kEpaule) {
					const char *a = nom.Data();
					const char *b = pre;
					while (*b && *a == *b) {
						++a;
						++b;
					}
					if (!*b)
						return part;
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
					/// (06/12) 0 : la pose ci-dessus ; 1 : bras leve SUR LE COTE, 2 : DEVANT, `deg`
					/// etant alors l'angle du bras depuis le bras PENDANT (pas depuis le repos en A) : la rotation
					/// minimale qui porte la direction de l'os au repos sur la direction visee.
					int32 bras = 0;
			};

			/// (06/12) NK_CS_RIG_JEU=bras : le bras gauche leve (verdict de Rodolf sur la planche :
			/// « meme pour soulever les mains il y a trop de problemes »).
			const Pose kPosesBras[] = {
				{"bras_cote_60", "upperarm01.L", 0, 60.0, 1},	 {"bras_cote_90", "upperarm01.L", 0, 90.0, 1},
				{"bras_cote_120", "upperarm01.L", 0, 120.0, 1},	 {"bras_cote_160", "upperarm01.L", 0, 160.0, 1},
				{"bras_avant_60", "upperarm01.L", 0, 60.0, 2},	 {"bras_avant_90", "upperarm01.L", 0, 90.0, 2},
				{"bras_avant_120", "upperarm01.L", 0, 120.0, 2}, {"bras_avant_160", "upperarm01.L", 0, 160.0, 2},
			};

			/// (06/12) Un reel ecrit en decimal (signe, chiffres, point, exposant e[+-]n), pour les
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

			/// (24/12/2026, decision du coordinateur sur carte blanche de Rodolf) LE REGLAGE m4 DEVIENT LE
			/// DEFAUT. Raison : la planche m4 contre d31 du 24/12 (hors du depot,
			/// planche_m4_contre_d31.png) : les plis du bras leve passent de 6 a 0 (homme_africain, cote 160) et de 19
			/// a 0 (femme_asiatique, devant 160), les silhouettes ne changent pas, le repos est identique au bit. m4 =
			/// RYTHME_COTE 0,5, MASSE_CIBLE 1, MASSE_PORTE 0,06, PLI_RELACHE 8, PLI_RELACHE_COU 1. L'ancien defaut
			/// reste disponible sous son nom : NK_CS_RIG_REGLAGE=d31 (aucun de ces leviers sans sa variable, le calcul
			/// d'avant). Une variable posee garde la main (vide : levier eteint). Rend la valeur du levier, ou nul.
			const char *NkCsValeurRig(const char *nom) {
				if (const char *v = env::GetEnvVar(nom))
					return v;
				if (const char *r = env::GetEnvVar("NK_CS_RIG_REGLAGE"))
					if (r[0] == 'd' && r[1] == '3' && r[2] == '1' && r[3] == '\0')
						return nullptr;

				struct Defaut {
						const char *nom;
						const char *valeur;
				};

				static const Defaut kM4[] = {
					{"NK_CS_RIG_RYTHME_COTE", "0.5"},
					{"NK_CS_RIG_MASSE_CIBLE", "1"},
					{"NK_CS_RIG_MASSE_PORTE", "0.06"},
					{"NK_CS_RIG_PLI_RELACHE", "8"},
					{"NK_CS_RIG_PLI_RELACHE_COU", "1"},
					// (24/12, lot T2 du cou) la forme corrective du cou pilotee par l'angle de la tete : rien ne change
					// tete droite
					{"NK_CS_RIG_COU_CORRECTIVE", "1"},
				};
				for (const Defaut &d : kM4) {
					const char *a = d.nom;
					const char *b = nom;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					if (*a == '\0' && *b == '\0')
						return d.valeur;
				}
				return nullptr;
			}

			/// (06/12) La rotation minimale (sans torsion) qui porte la direction unitaire `de` sur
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

			/// (06/12) La moitie d'une rotation rigide autour de `pivot` (qui doit etre un point fixe de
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
				{"coude_90", "lowerarm01.L", 0, 90.0},	{"genou_90", "lowerleg01.L", 0, -90.0},
				{"hanche_60", "upperleg01.L", 0, 60.0}, {"epaule_60", "upperarm01.L", 2, 60.0},
				{"cou_45", "neck01", 1, 45.0},			{"poignet_45", "wrist.L", 0, 45.0},
			};

			/// (23/12, lot -16) NK_CS_RIG_JEU=aisselle : le bras gauche sur le cote a 0, 90 et 150 deg
			/// (depuis le bras pendant), les captures du creux de l'aisselle (de face, de profil, de dessous).
			const Pose kPosesAisselle[] = {
				{"bras_cote_0", "upperarm01.L", 0, 0.0, 1},
				{"bras_cote_90", "upperarm01.L", 0, 90.0, 1},
				{"bras_cote_150", "upperarm01.L", 0, 150.0, 1},
			};

			/// (23/12) NK_CS_RIG_JEU=zones2 : les zones jamais mesurees (criteres_zones_nouvelles.json,
			/// ecrits AVANT) : la colonne, les chevilles, les doigts et les torsions. Axe 3 : le
			/// long de l'os (tete -> queue), la torsion. « zero_0 » : la pose a 0 degre du controle (tout doit etre
			/// vert).
			const Pose kPosesZones2[] = {
				{"colonne_flexion_30", "spine03", 0, 30.0},
				{"colonne_laterale_30", "spine03", 2, 30.0},
				{"colonne_torsion_30", "spine03", 1, 30.0},
				{"cheville_flexion_25", "foot.L", 0, 25.0},
				{"cheville_extension_40", "foot.L", 0, -40.0},
				{"doigt_60", "finger2-1.L", 0, 60.0},
				{"pouce_40", "finger1-2.L", 0, 40.0},
				{"torsion_avantbras_80", "wrist.L", 3, 80.0},
				{"torsion_humerus_45", "upperarm02.L", 3, 45.0},
				{"zero_0", "wrist.L", 3, 0.0},
				// (24/12, criteres_humerus_m16.json « cote_droit ») le miroir de torsion_humerus_45 : la
				// symetrie x -> -x renverse le sens de rotation autour de l'axe miroir, d'ou -45. A la fin : les autres
				// inchangees.
				{"torsion_humerus_45_d", "upperarm02.R", 3, -45.0},
			};

			/// (24/12, lot -17) NK_CS_RIG_JEU=torsion (criteres_torsion17.json, ecrits AVANT) : le pied
			/// tourne autour de l'axe de la jambe (axe 4 : l'axe de l'os PARENT, lowerleg02.L, par la tete du pied) et
			/// la tete tournee autour de son axe ; « zero_0 » : la pose a 0 degre (rien ne bouge).
			const Pose kPosesTorsion17[] = {
				{"torsion_jambe_90", "foot.L", 4, 90.0},
				{"torsion_cou_80", "head", 3, 80.0},
				{"zero_0", "foot.L", 4, 0.0},
				// (24/12, criteres_torsion_bras_m16.json) la main tourne autour de l'axe de l'AVANT-BRAS
				// (axe 4 : lowerarm02 par la tete de wrist) : une pronation. L'axe propre de la main (axe 3 de zones2)
				// fait 12 a 14 deg avec l'avant-bras. Ajoutee APRES les trois poses du lot -17 : leurs sorties ne
				// bougent pas.
				{"torsion_avantbras_80", "wrist.L", 4, 80.0},
				// (24/12, criteres_colonne_m16.json) le torse tourne autour de l'axe de spine03 (axe 3) :
				// 30 deg (jugee, comme colonne_torsion_30 de zones2) et 45 deg (rapportee). A la fin : les autres
				// inchangees.
				{"torsion_colonne_30", "spine03", 3, 30.0},
				{"torsion_colonne_45", "spine03", 3, 45.0},
			};

			/// (24/12, lot -17) LES LIENS DE TORSION du studio (la semantique de twistSource de NkArmature) : l'os de
			/// torsion `os` recoit la part CUMULEE `fraction` x `facteur` de la torsion de `source` (facteur : la
			/// fraction lue par NK_CS_RIG_TORSION_JAMBE_F ou _COU_F ; 0 jambe, 1 cou). (24/12) groupe 2, l'avant-bras :
			/// lowerarm02 (la moitie basse de l'avant-bras) recoit la fraction NK_CS_RIG_TORSION_AVANTBRAS_F (0,5 par
			/// defaut) de la torsion de la main ; lowerarm01 (le coude) n'en recoit rien. Raison : torsion_avantbras_80
			/// de zones2, St 0,766 = cos 40 deg sur 7 corps sur 7 (papillote).
			struct LienTorsion {
					const char *os;
					const char *source;
					float64 part; ///< la part de la fraction du groupe (1 : toute la fraction)
					int32 groupe; ///< 0 : la jambe (fraction 0,5 par defaut), 1 : le cou (0,5), 2 : l'avant-bras (0,5),
								  ///< 3 : la colonne (0,5)
					int32 coude;  ///< 1 : lien du coude (lowerarm01), coupe par NK_CS_RIG_TORSION_AVANTBRAS_COUDE=0
			};

			// (24/12, addendum_avb1 de criteres_torsion_bras_m16.json) lowerarm01 recoit aussi la torsion de la main,
			// part 1/2 (la regle du cou : parts cumulees lineaires le long de la chaine). Raison mesuree : pres du
			// poignet, les sommets pesent encore 30 % sur lowerarm01 ; avec lowerarm02 seul lie, ils melangent 0, 40 et
			// 80 deg (St 0,847).
			const LienTorsion kLiensTorsion[] = {
				{"lowerleg02.L", "foot.L", 1.0, 0, 0},
				{"lowerleg02.R", "foot.R", 1.0, 0, 0},
				{"neck01", "head", 1.0 / 3.0, 1, 0},
				{"neck02", "head", 2.0 / 3.0, 1, 0},
				{"neck03", "head", 1.0, 1, 0},
				{"lowerarm02.L", "wrist.L", 1.0, 2, 0},
				{"lowerarm02.R", "wrist.R", 1.0, 2, 0},
				{"lowerarm01.L", "wrist.L", 0.5, 2, 1},
				{"lowerarm01.R", "wrist.R", 0.5, 2, 1},
				// (24/12, criteres_colonne_m16.json) groupe 3, la colonne : la torsion de spine03 se partage
				// avec les lombaires, spine04 part 1, spine05 part 1/2 (les parts de l'avant-bras ; fraction 0,5 :
				// spine05 0,25, spine04 0,25, spine03 garde 0,5). Raison : colonne_torsion_30 de zones2, toute la
				// torsion pliee a la seule jointure spine04-spine03 (etirement 1,50-1,52 au ventre ; emulateur
				// m16/emul_colonne.py : 1,24-1,35 avec le lien).
				{"spine04", "spine03", 1.0, 3, 0},
				{"spine05", "spine03", 0.5, 3, 0},
			};

			/// (24/12, lot -17 (2)) NK_CS_RIG_JEU=ik (avec NK_CS_RIG_IK=1, criteres_ik17.json, ecrits
			/// AVANT) : chaque pose est d'abord posee en FK (la reference ci-dessous), puis decrite par une CIBLE (la
			/// tete du membre + portee x (bout - tete)) et un POLE (la tete + 0,3 m x direction ; x multiplie par le
			/// cote), et resolue par le solveur a deux os de NKAnima.
			const Pose kPosesIK[] = {
				{"ik_cote_160", "upperarm01.L", 0, 160.0, 1},
				{"ik_avant_160", "upperarm01.L", 0, 160.0, 2},
				{"ik_cote_90_plie", "upperarm01.L", 0, 90.0, 1},
				{"ik_jambe_plie", "upperleg01.L", 0, 60.0, 0},
			};

			struct ParamIK {
					float64 portee;
					float64 pole[3];
					int32 membre; ///< 0 : le bras (upperarm01, lowerarm01, wrist), 1 : la jambe (upperleg01,
								  ///< lowerleg01, foot)
					/// (24/12 a 01 h 45, addendum_i2) 1 : le pole vient du coude FK (la meme main ET le meme bras : le
					/// bras FK a 160 n'est pas tendu, son coude est a ~10 cm de la droite tete-cible) ;
					/// NK_CS_RIG_IK_POLE_DECLARE=1 rend le pole declare
					int32 poleFk;
			};

			// ancien, garde (raison : NK_CS_RIG_IK_POLE_DECLARE=1 rend ce calcul ; le champ poleFk est neuf) :
			// {1.0, {0.0, 0.0, -1.0}, 0}, {1.0, {1.0, 0.0, 0.0}, 0}, {0.75, {0.0, -0.5, -1.0}, 0}, {0.75, {0.0,
			// 0.0, 1.0}, 1},
			const ParamIK kParamsIK[] = {
				{1.0, {0.0, 0.0, -1.0}, 0, 1},
				{1.0, {1.0, 0.0, 0.0}, 0, 1},
				{0.75, {0.0, -0.5, -1.0}, 0, 0},
				{0.75, {0.0, 0.0, 1.0}, 1, 0},
			};

			int32 TrouverOs(const avatar::NkMhSkeleton &S, const char *nom) {
				const NkString n(nom);
				for (usize k = 0; k < S.bones.Size(); ++k)
					if (S.bones[k].name == n)
						return (int32)k;
				return -1;
			}

			/// (23/12) Une articulation en float64 : la moyenne des sommets qui la definissent (comme
			/// NkMhPositionsArticulations, sans l'arrondi final en float32).
			void ArticulationExacte(const avatar::NkMhSkeleton &S, const NkVector<math::NkVec3f> &G, uint32 k,
									float64 out[3]) {
				float64 x = 0.0, y = 0.0, z = 0.0;
				uint32 m = 0u;
				for (uint32 s = S.jointStart[k]; s < S.jointStart[k + 1u]; ++s) {
					const uint32 v = S.jointVertices[s];
					if (v >= G.Size())
						continue;
					x += (float64)G[v].x;
					y += (float64)G[v].y;
					z += (float64)G[v].z;
					++m;
				}
				out[0] = m ? x / m : 0.0;
				out[1] = m ? y / m : 0.0;
				out[2] = m ? z / m : 0.0;
			}

			/// (23/12) LE POIGNET, notre regle w1 (NkCsRig.h, kNkCsRigPoignet), portee de
			/// nkcharacter_visage/poignet_poids.py (07/12) sur les poids BRUTS P (os par os, paires
			/// creuses, chaque os trie par sommet), les deux cotes. G : la forme au repos, J : ses articulations (memes
			/// unites : seul le rapport s compte). Un sommet ne change que s'il ne porte QUE l'avant-bras
			/// (lowerarm01/02) et le sous-arbre de wrist d'un meme cote, a s dans [0,6 ; 1,4] ; sa part du sous-arbre
			/// devient smoothstep(s ; a ; b), les proportions restent a l'interieur de chaque groupe, un groupe vide
			/// recoit lowerarm02 ou wrist, un poids <= 1e-6 tombe. Chaque os reste trie par sommet (comme le fichier
			/// que poignet_poids.py ecrivait). Rend le nombre de sommets changes (« sommets_changes » de
			/// poignet_poids.py).
			uint32 PoidsPoignet(const avatar::NkMhSkeleton &S, const NkVector<math::NkVec3f> &G,
								const NkVector<math::NkVec3f> &J, float64 a, float64 b, avatar::NkMhWeight &P) {
				const uint32 nos = (uint32)S.bones.Size();
				const uint32 nv = (uint32)G.Size();
				const uint32 total = P.start[nos];
				// 1. la famille de chaque os : 0 autre, 1 avant-bras gauche, 2 sous-arbre du poignet gauche, 3 et 4 a
				// droite
				static NkVector<uint8> famille;
				famille.Resize(nos);
				for (uint32 o = 0; o < nos; ++o)
					famille[o] = 0u;
				const char *const kAvb[2][2] = {{"lowerarm01.L", "lowerarm02.L"}, {"lowerarm01.R", "lowerarm02.R"}};
				const char *const kPoignet[2] = {"wrist.L", "wrist.R"};
				int32 iAvb2[2] = {-1, -1}, iPoignet[2] = {-1, -1};
				// (23/12, 13 h 35) le coude et le poignet en float64, moyenne des sommets d'articulation de G (comme
				// poignet_poids.py) : avec J (float32, NkMhPositionsArticulations arrondit la moyenne), ~5e-7 dm
				// d'ecart sur une articulation deplacait s de ~2e-7 et les poids jusqu'a 3e-6 (fenetre etroite ; banc
				// Q5). Ancien : math::NkVec3f cd[2], pg[2]; puis cd[c] = J[headIndex de lowerarm01], pg[c] =
				// J[headIndex de wrist].
				(void)J;
				float64 cd[2][3] = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}}, pg[2][3] = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}};
				bool cote[2] = {false, false};
				for (uint32 c = 0; c < 2u; ++c) {
					const int32 i1 = TrouverOs(S, kAvb[c][0]);
					iAvb2[c] = TrouverOs(S, kAvb[c][1]);
					iPoignet[c] = TrouverOs(S, kPoignet[c]);
					if (i1 < 0 || iAvb2[c] < 0 || iPoignet[c] < 0 || S.bones[(uint32)i1].headIndex < 0 ||
						S.bones[(uint32)iPoignet[c]].headIndex < 0)
						continue;
					cote[c] = true;
					ArticulationExacte(S, G, (uint32)S.bones[(uint32)i1].headIndex, cd[c]);
					ArticulationExacte(S, G, (uint32)S.bones[(uint32)iPoignet[c]].headIndex, pg[c]);
					famille[(uint32)i1] = (uint8)(1u + 2u * c);
					famille[(uint32)iAvb2[c]] = (uint8)(1u + 2u * c);
					for (uint32 o = 0; o < nos; ++o)
						for (int32 x = (int32)o; x >= 0; x = S.bones[(uint32)x].parentIndex)
							if (x == iPoignet[c]) {
								famille[o] = (uint8)(2u + 2u * c);
								break;
							}
				}
				// 2. les paires de chaque sommet (os croissants), et les familles qu'il porte (bit f : famille f)
				static NkVector<uint32> vDebut, vOs;
				static NkVector<float32> vPoids;
				static NkVector<uint8> masque;
				vDebut.Resize(nv + 1u);
				masque.Resize(nv);
				for (uint32 i = 0; i <= nv; ++i)
					vDebut[i] = 0u;
				for (uint32 i = 0; i < nv; ++i)
					masque[i] = 0u;
				for (uint32 o = 0; o < nos; ++o)
					for (uint32 k = P.start[o]; k < P.start[o + 1u]; ++k) {
						++vDebut[P.vertices[k] + 1u];
						masque[P.vertices[k]] = (uint8)(masque[P.vertices[k]] | (1u << famille[o]));
					}
				for (uint32 i = 0; i < nv; ++i)
					vDebut[i + 1u] += vDebut[i];
				vOs.Resize(total);
				vPoids.Resize(total);
				{
					static NkVector<uint32> rempli;
					rempli.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						rempli[i] = 0u;
					for (uint32 o = 0; o < nos; ++o)
						for (uint32 k = P.start[o]; k < P.start[o + 1u]; ++k) {
							const uint32 v = P.vertices[k];
							const uint32 at = vDebut[v] + rempli[v]++;
							vOs[at] = o;
							vPoids[at] = P.weight[k];
						}
				}
				// 3. les triplets neufs (os, sommet, poids), sommet par sommet croissant
				static NkVector<uint32> tOs, tSommet;
				static NkVector<float32> tPoids;
				tOs.Clear();
				tSommet.Clear();
				tPoids.Clear();
				uint32 changes = 0u;
				for (uint32 v = 0; v < nv; ++v) {
					int32 c = -1;
					if (masque[v] != 0u) {
						for (uint32 k = 0; k < 2u; ++k)
							if (cote[k] && (masque[v] & ~((1u << (1u + 2u * k)) | (1u << (2u + 2u * k)))) == 0u)
								c = (int32)k;
					}
					float64 s = 0.0;
					if (c >= 0) {
						const float64 *o0 = cd[(uint32)c];
						const float64 *o1 = pg[(uint32)c];
						const float64 ax[3] = {o1[0] - o0[0], o1[1] - o0[1], o1[2] - o0[2]};
						const float64 l2 = ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2];
						s = l2 > 0.0 ? (((float64)G[v].x - o0[0]) * ax[0] + ((float64)G[v].y - o0[1]) * ax[1] +
										((float64)G[v].z - o0[2]) * ax[2]) /
										   l2
									 : -1.0;
						if (s < 0.6 || s > 1.4)
							c = -1;
					}
					if (c < 0) {
						for (uint32 k = vDebut[v]; k < vDebut[v + 1u]; ++k) {
							tOs.PushBack(vOs[k]);
							tSommet.PushBack(v);
							tPoids.PushBack(vPoids[k]);
						}
						continue;
					}
					const uint8 fAvb = (uint8)(1u + 2u * (uint32)c);
					// (23/12, 13 h 39) Sg est la somme DIRECTE du sous-arbre. Ancien (comme poignet_poids.py) :
					// const float64 Sg = tot - F; les deux donnent les MEMES poids au bit (banc Q7, 7 corps : une somme
					// de quelques float32 est exacte en float64). L'hypothese d'une soustraction qui amplifiait
					// l'arrondi est REFUTEE (l'ecart venait de la forme relue en float64 par le banc, Q8) ; la somme
					// directe reste, plus lisible.
					float64 tot = 0.0, F = 0.0, Sg = 0.0;
					for (uint32 k = vDebut[v]; k < vDebut[v + 1u]; ++k) {
						tot += (float64)vPoids[k];
						if (famille[vOs[k]] == fAvb)
							F += (float64)vPoids[k];
						else
							Sg += (float64)vPoids[k];
					}
					float64 t = (s - a) / (b - a);
					t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
					const float64 T = t * t * (3.0 - 2.0 * t);
					// les poids neufs, os croissants (un os ajoute prend sa place dans l'ordre)
					float64 ajoutAvb = 0.0, ajoutPoignet = 0.0;
					if (F <= 0.0 && T < 1.0)
						ajoutAvb = (1.0 - T) * tot;
					if (Sg <= 0.0 && T > 0.0)
						ajoutPoignet = T * tot;
					bool posAvb = ajoutAvb <= 1e-6, posPoignet = ajoutPoignet <= 1e-6;
					for (uint32 k = vDebut[v]; k <= vDebut[v + 1u]; ++k) {
						const uint32 o = k < vDebut[v + 1u] ? vOs[k] : nos;
						if (!posAvb && o > (uint32)iAvb2[(uint32)c]) {
							tOs.PushBack((uint32)iAvb2[(uint32)c]);
							tSommet.PushBack(v);
							tPoids.PushBack((float32)ajoutAvb);
							posAvb = true;
						}
						if (!posPoignet && o > (uint32)iPoignet[(uint32)c]) {
							tOs.PushBack((uint32)iPoignet[(uint32)c]);
							tSommet.PushBack(v);
							tPoids.PushBack((float32)ajoutPoignet);
							posPoignet = true;
						}
						if (o == nos)
							break;
						float64 w = 0.0;
						if (famille[o] == fAvb)
							w = F > 0.0 ? (float64)vPoids[k] * (1.0 - T) * tot / F : 0.0;
						else
							w = Sg > 0.0 ? (float64)vPoids[k] * T * tot / Sg : 0.0;
						if (w > 1e-6) {
							tOs.PushBack(o);
							tSommet.PushBack(v);
							tPoids.PushBack((float32)w);
						}
					}
					++changes;
				}
				// 4. retour os par os (tri stable par os : chaque os reste trie par sommet)
				const uint32 n = (uint32)tOs.Size();
				P.start.Resize(nos + 1u);
				for (uint32 o = 0; o <= nos; ++o)
					P.start[o] = 0u;
				for (uint32 k = 0; k < n; ++k)
					++P.start[tOs[k] + 1u];
				for (uint32 o = 0; o < nos; ++o)
					P.start[o + 1u] += P.start[o];
				P.vertices.Resize(n);
				P.weight.Resize(n);
				static NkVector<uint32> ecrit;
				ecrit.Resize(nos);
				for (uint32 o = 0; o < nos; ++o)
					ecrit[o] = 0u;
				for (uint32 k = 0; k < n; ++k) {
					const uint32 at = P.start[tOs[k]] + ecrit[tOs[k]]++;
					P.vertices[at] = tSommet[k];
					P.weight[at] = tPoids[k];
				}
				return changes;
			}

			float64 Volume(const Maillage &m) {
				float64 v = 0.0;
				for (uint32 i = 0; i < m.NbTri(); ++i)
					v += Dot(m.p[m.t[3u * i]], Cross(m.p[m.t[3u * i + 1u]], m.p[m.t[3u * i + 2u]]));
				return v / 6.0;
			}

			/// (25/12/2026, criteres_tissu.json) L'angle de la rotation de m autour de l'axe unitaire a (radians, signe
			/// de Rodrigues) : cos = (trace - 1) / 2, sin = la partie antisymetrique projetee sur a. 0 pour l'identite.
			float64 AngleAutour(const Rigide &m, const V3 &a) {
				const float64 c = 0.5 * (m.r[0] + m.r[4] + m.r[8] - 1.0);
				const float64 s = 0.5 * ((m.r[7] - m.r[5]) * a.x + (m.r[2] - m.r[6]) * a.y + (m.r[3] - m.r[1]) * a.z);
				return math::NkAtan2(s, c);
			}

			/// (25/12/2026, criteres_tissu.json) Le tas binaire de Dijkstra : (distance, sommet), le plus proche en
			/// tete.
			struct TasTissu {
					NkVector<float64> d;
					NkVector<uint32> s;

					void Vider() {
						d.Clear();
						s.Clear();
					}

					bool Vide() const {
						return d.Size() == 0u;
					}

					void Pousser(float64 dist, uint32 som) {
						d.PushBack(dist);
						s.PushBack(som);
						usize i = d.Size() - 1u;
						while (i > 0u) {
							const usize p = (i - 1u) / 2u;
							if (d[p] <= d[i])
								break;
							const float64 td = d[p];
							d[p] = d[i];
							d[i] = td;
							const uint32 ts = s[p];
							s[p] = s[i];
							s[i] = ts;
							i = p;
						}
					}

					void Tirer(float64 &dist, uint32 &som) {
						dist = d[0];
						som = s[0];
						const usize n = d.Size() - 1u;
						d[0] = d[n];
						s[0] = s[n];
						d.PopBack();
						s.PopBack();
						usize i = 0u;
						for (;;) {
							const usize g = 2u * i + 1u, r = g + 1u;
							usize m = i;
							if (g < n && d[g] < d[m])
								m = g;
							if (r < n && d[r] < d[m])
								m = r;
							if (m == i)
								break;
							const float64 td = d[m];
							d[m] = d[i];
							d[i] = td;
							const uint32 ts = s[m];
							s[m] = s[i];
							s[i] = ts;
							i = m;
						}
					}
			};

			/// (25/12/2026, criteres_tissu.json ; emulateur emul_tissu.py) LE TISSU INCOMPRESSIBLE. alpha[v] : l'angle
			/// dont la pose fait tourner le sommet v autour de `axe` (ses poids fois l'angle de chaque os). Autour de
			/// l'axe, l'angle s'etire de lambda = 1 + d(alpha)/d(phi) ; le secteur garde son aire si le rayon devient r
			/// / racine(lambda). alpha est lisse : regression lineaire locale, poids gaussiens de la distance
			/// geodesique (le long des aretes des triangles, pour ne pas meler un bras colle au torse), rayon rho,
			/// voisinage 2 rho ; lambda vient du gradient. La regle vaut pour tout sommet dont le voisinage voit varier
			/// alpha (ailleurs lambda = 1 : rien ne bouge, pas de saut au bord du melange). Le rayon corrige part de la
			/// pose (une partie rigide ne bouge pas). lambda borne a [0,25 ; 4] ; un sommet a moins de 1 cm de l'axe
			/// garde sa pose. Rend le nombre de sommets deplaces ; lamMin, lamMax : les bornes vues.
			uint32 AppliquerTissu(const Maillage &repos, const NkVector<float64> &alpha, const V3 &axe, const V3 &pivot,
								  float64 rho, Maillage &pose, float64 &lamMin, float64 &lamMax) {
				lamMin = 1.0;
				lamMax = 1.0;
				const uint32 nv = (uint32)repos.p.Size();
				if (nv == 0u || alpha.Size() != nv || pose.p.Size() != nv || rho <= 0.0)
					return 0u;
				// les voisins (aretes des triangles, chaque arete dans les deux sens ; un doublon ne change pas
				// Dijkstra)
				NkVector<uint32> deb, vois;
				NkVector<float64> lon;
				deb.Resize(nv + 1u);
				for (uint32 i = 0; i <= nv; ++i)
					deb[i] = 0u;
				const uint32 nt = repos.NbTri();
				for (uint32 f = 0; f < nt; ++f)
					for (uint32 j = 0; j < 3u; ++j) {
						++deb[repos.t[3u * f + j] + 1u];
						++deb[repos.t[3u * f + (j + 1u) % 3u] + 1u];
					}
				for (uint32 i = 0; i < nv; ++i)
					deb[i + 1u] += deb[i];
				vois.Resize(deb[nv]);
				lon.Resize(deb[nv]);
				NkVector<uint32> rem;
				rem.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					rem[i] = deb[i];
				for (uint32 f = 0; f < nt; ++f)
					for (uint32 j = 0; j < 3u; ++j) {
						const uint32 a = repos.t[3u * f + j], b = repos.t[3u * f + (j + 1u) % 3u];
						const float64 l = math::NkSqrt(Len2(Sub(repos.p[a], repos.p[b])));
						vois[rem[a]] = b;
						lon[rem[a]++] = l;
						vois[rem[b]] = a;
						lon[rem[b]++] = l;
					}
				const float64 rmax = 2.0 * rho;
				const float64 kInf = 1e30;
				NkVector<float64> dist;
				dist.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					dist[i] = kInf;
				TasTissu tas;
				// 1. les sommets a moins de 2 rho d'une arete dont alpha varie (seuls ceux-la peuvent voir alpha
				// varier)
				for (uint32 i = 0; i < nv; ++i)
					for (uint32 k = deb[i]; k < deb[i + 1u]; ++k)
						if (math::NkFabs(alpha[i] - alpha[vois[k]]) > 1e-12 && dist[i] > 0.0) {
							dist[i] = 0.0;
							tas.Pousser(0.0, i);
						}
				while (!tas.Vide()) {
					float64 du;
					uint32 u;
					tas.Tirer(du, u);
					if (du > dist[u])
						continue;
					for (uint32 k = deb[u]; k < deb[u + 1u]; ++k) {
						const float64 nd = du + lon[k];
						if (nd <= rmax && nd < dist[vois[k]]) {
							dist[vois[k]] = nd;
							tas.Pousser(nd, vois[k]);
						}
					}
				}
				NkVector<uint32> candidats;
				for (uint32 i = 0; i < nv; ++i)
					if (dist[i] < kInf)
						candidats.PushBack(i);
				// 2. pour chaque candidat : Dijkstra local, regression, lambda (calcules sur le repos, la pose n'y
				// entre pas)
				for (uint32 i = 0; i < nv; ++i)
					dist[i] = kInf;
				NkVector<uint32> touches;
				NkVector<float64> lam;
				lam.Resize(candidats.Size());
				uint32 nMod = 0u;
				for (usize c = 0; c < candidats.Size(); ++c) {
					lam[c] = 0.0; // 0 : le sommet garde sa pose
					const uint32 v = candidats[c];
					touches.Clear();
					tas.Vider();
					dist[v] = 0.0;
					touches.PushBack(v);
					tas.Pousser(0.0, v);
					while (!tas.Vide()) {
						float64 du;
						uint32 u;
						tas.Tirer(du, u);
						if (du > dist[u])
							continue;
						for (uint32 k = deb[u]; k < deb[u + 1u]; ++k) {
							const float64 nd = du + lon[k];
							const uint32 w = vois[k];
							if (nd <= rmax && nd < dist[w]) {
								if (dist[w] >= kInf)
									touches.PushBack(w);
								dist[w] = nd;
								tas.Pousser(nd, w);
							}
						}
					}
					float64 aMin = alpha[v], aMax = alpha[v];
					float64 A[4][5];
					for (int32 r = 0; r < 4; ++r)
						for (int32 s = 0; s < 5; ++s)
							A[r][s] = 0.0;
					for (usize t = 0; t < touches.Size(); ++t) {
						const uint32 u = touches[t];
						aMin = Min2(aMin, alpha[u]);
						aMax = Max2(aMax, alpha[u]);
						const float64 q = dist[u] / rho;
						const float64 wt = math::NkExp(-0.5 * q * q);
						const float64 x[4] = {1.0, repos.p[u].x - repos.p[v].x, repos.p[u].y - repos.p[v].y,
											  repos.p[u].z - repos.p[v].z};
						for (int32 r = 0; r < 4; ++r) {
							A[r][4] += wt * x[r] * alpha[u];
							for (int32 s = 0; s < 4; ++s)
								A[r][s] += wt * x[r] * x[s];
						}
					}
					for (usize t = 0; t < touches.Size(); ++t)
						dist[touches[t]] = kInf;
					if (aMax - aMin < 1e-9)
						continue; // alpha constant autour : lambda = 1
					// la direction normale a la surface n'est pas vue : une arete de Tikhonov sur le gradient
					for (int32 r = 1; r < 4; ++r)
						A[r][r] += 1e-6 * A[0][0] * rho * rho;
					bool ok = true;
					for (int32 col = 0; col < 4 && ok; ++col) {
						int32 piv = col;
						for (int32 r = col + 1; r < 4; ++r)
							if (math::NkFabs(A[r][col]) > math::NkFabs(A[piv][col]))
								piv = r;
						if (math::NkFabs(A[piv][col]) < 1e-14) {
							ok = false;
							break;
						}
						if (piv != col)
							for (int32 s = 0; s < 5; ++s) {
								const float64 tmp = A[col][s];
								A[col][s] = A[piv][s];
								A[piv][s] = tmp;
							}
						for (int32 r = 0; r < 4; ++r)
							if (r != col) {
								const float64 f = A[r][col] / A[col][col];
								for (int32 s = 0; s < 5; ++s)
									A[r][s] -= f * A[col][s];
							}
					}
					if (!ok)
						continue;
					const V3 G = Fv(A[1][4] / A[1][1], A[2][4] / A[2][2], A[3][4] / A[3][3]);
					const V3 d0 = Sub(repos.p[v], pivot);
					const V3 rad0 = Sub(d0, Mul(axe, Dot(d0, axe)));
					if (Len2(rad0) < 1e-4)
						continue; // a moins de 1 cm de l'axe
					float64 l = 1.0 + Dot(G, Cross(axe, rad0));
					l = Min2(Max2(l, 0.25), 4.0);
					lam[c] = l;
				}
				// 3. le rayon de la pose divise par racine(lambda) (l'angle et la hauteur le long de l'axe restent ceux
				// de la pose)
				for (usize c = 0; c < candidats.Size(); ++c) {
					if (lam[c] <= 0.0)
						continue;
					const uint32 v = candidats[c];
					const V3 d = Sub(pose.p[v], pivot);
					const float64 a = Dot(d, axe);
					const V3 rad = Sub(d, Mul(axe, a));
					pose.p[v] = Add(Add(pivot, Mul(axe, a)), Mul(rad, 1.0 / math::NkSqrt(lam[c])));
					lamMin = Min2(lamMin, lam[c]);
					lamMax = Max2(lamMax, lam[c]);
					++nMod;
				}
				return nMod;
			}

			V3 Normale(const Maillage &m, uint32 i) {
				const V3 &a = m.p[m.t[3u * i]];
				return Cross(Sub(m.p[m.t[3u * i + 1u]], a), Sub(m.p[m.t[3u * i + 2u]], a));
			}

			/// (06/12) Ecrit <prefixe>_<nom>.obj : tous les sommets (metres) et les triangles de m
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
					NkSnprintf(l, sizeof(l), "f %u %u %u\n", m.t[3u * i] + 1u, m.t[3u * i + 1u] + 1u,
							   m.t[3u * i + 2u] + 1u);
					t.Append(l);
				}
				NkFile fs(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (fs.IsOpen()) {
					fs.Write(t.Data(), t.Length());
					fs.Close();
				}
			}

			/// (06/12) Le segment [p0, p1] coupe-t-il un triangle de `m` qui ne contient pas le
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

			/// (06/12) La distance au carre de p au segment [a, b] ; q : le point le plus proche.
			float64 DistSeg2(const V3 &p, const V3 &a, const V3 &b, V3 &q) {
				const V3 ab = Sub(b, a);
				const float64 l2 = Len2(ab);
				float64 t = l2 > 1e-30 ? Dot(Sub(p, a), ab) / l2 : 0.0;
				t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
				q = Add(a, Mul(ab, t));
				return Len2(Sub(p, q));
			}

			/// (06/12) LES POIDS DE L'EPAULE PAR DIFFUSION DE CHALEUR (NkCsRig.h, kNkCsRigChaleur ;
			/// Baran et Popovic 2007). La zone : les sommets du corps dont la part des os de l'epaule (clavicle,
			/// shoulder01, upperarm01, des deux cotes) depasse 1e-4 ; la couronne : leurs voisins hors zone (bord fixe)
			/// ; les candidats : les os qui pesent dans la zone ou sur la couronne. Chaque sommet de la zone est
			/// attache a l'os candidat le plus proche QU'IL VOIT (le segment du sommet a l'os ne coupe aucun triangle),
			/// H = c / d^2 (aucun os vu : H = 0) ; puis pour chaque candidat, Gauss-Seidel sur-relaxe (1,8) de (L + H)
			/// w = H p, L le laplacien 1/l^2 des aretes, la couronne tenue a ses poids lisses. Les poids de la zone
			/// sont remplaces, meme somme par sommet.
			void PoidsChaleurEpaule(const avatar::NkMhSkeleton &S, const NkVector<math::NkVec3f> &J,
									const Maillage &repos, float64 c, avatar::NkMhWeight &Pl) {
				const uint32 nv = (uint32)repos.p.Size();
				const uint32 nos = (uint32)S.bones.Size();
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
					for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k) {
						wsum[Pl.vertices[k]] += (float64)Pl.weight[k];
						if (estEpaule[b])
							wEp[Pl.vertices[k]] += (float64)Pl.weight[k];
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
					for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k)
						if (zone[Pl.vertices[k]] != 0u) {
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
						const int32 ti = S.bones[lc[j]].headIndex, qi = S.bones[lc[j]].queueIndex;
						pris[j] = 0u;
						dc[j] = 1e300;
						if (ti < 0 || qi < 0)
							continue;
						const math::NkVec3f &a = J[(uint32)ti];
						const math::NkVec3f &b = J[(uint32)qi];
						dc[j] = DistSeg2(p, Fv(0.1 * a.x, 0.1 * a.y, 0.1 * a.z), Fv(0.1 * b.x, 0.1 * b.y, 0.1 * b.z),
										 qc[j]);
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
					for (uint32 k = Pl.start[lc[j]]; k < Pl.start[lc[j] + 1u]; ++k) {
						const uint32 v = Pl.vertices[k];
						if (wsum[v] > 0.0)
							w[(usize)j * nv + v] = (float64)Pl.weight[k] / wsum[v];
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
				static avatar::NkMhWeight N;
				N.start.Resize(nos + 1u);
				N.vertices.Clear();
				N.weight.Clear();
				N.start[0] = 0u;
				for (uint32 b = 0; b < nos; ++b) {
					for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k)
						if (zone[Pl.vertices[k]] != 1u) {
							N.vertices.PushBack(Pl.vertices[k]);
							N.weight.PushBack(Pl.weight[k]);
						}
					if (jDe[b] >= 0)
						for (usize z = 0; z < zl.Size(); ++z) {
							const uint32 i = zl[z];
							const float64 x = somme[i] > 0.0 ? w[(usize)jDe[b] * nv + i] / somme[i] : 0.0;
							if (x > 1e-5) {
								N.vertices.PushBack(i);
								N.weight.PushBack((float32)(x * wsum[i]));
							}
						}
					N.start[b + 1u] = (uint32)N.vertices.Size();
				}
				Pl.start.Resize(N.start.Size());
				for (usize k = 0; k < N.start.Size(); ++k)
					Pl.start[k] = N.start[k];
				Pl.vertices.Resize(N.vertices.Size());
				Pl.weight.Resize(N.weight.Size());
				for (usize k = 0; k < N.vertices.Size(); ++k) {
					Pl.vertices[k] = N.vertices[k];
					Pl.weight[k] = N.weight[k];
				}
				NkPrintfOutput("RIGCHALEUR c=%.4f zone=%u couronne=%u candidats=%u sans_os_vu=%u iterations_max=%u\n",
							   c, (uint32)zl.Size(), nCour, nc, sansVu, itMax);
			}

			/// (07/12/2026) LES FORMES CORRECTRICES DE L'EPAULE ET DE L'AISSELLE (decision du
			/// coordinateur : garder les poids d0, la chaleur coupee). Mesure temoin (mesure_reference.py) : quatre
			/// rigs de reference tiennent le torse et le fut du bras (S1a <= 1,40, S1b <= 1,95 cm, S3 >= 0,845) quand
			/// nos poids les entrainent (2,48 ; 3,73 cm ; 0,725). La forme correctrice d'un sommet de la zone, pour un
			/// cote :
			///   delta = g(theta) * (mT * (Torse(r) - p) + mA * (Humerus(r) - p))
			/// p : le skinning, r : le repos, Torse : l'os parent de la clavicule, Humerus : upperarm02 ; g :
			/// l'elevation de l'humerus dans le repere du torse, 0 au repos, 1 a kNkCsRigCorrAngle. mT et mA sont des
			/// formes calculees pour CETTE identite (aucun modelage a la main) : harmoniques (laplacien 1/l^2) entre
			/// des ancres anatomiques :
			///  - torse (mT = 1) : plus de 7 cm sous la tete humerale, mediale, a plus de 1,8 rayon du fut de l'humerus
			///  ;
			///  - fut (mA = 1) : de 30 a 85 % de l'humerus, a moins de 1,5 rayon (v1 : 35 a 80 %, 1,25 rayon) ;
			///  - zero (mT = mA = 0) : le dessus de l'epaule, le cou et le haut du dos (au-dessus de la tete humerale),
			///  le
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

			/// (23/12, lot -16) rrTorse, yTorse : le seuil des ancres du torse (1,8 rayon du fut et
			/// 7 cm sous la tete humerale : l'ancien calcul, kNkCsRigCorrRayonTorse et kNkCsRigCorrSousTorse) ; sFut :
			/// le debut des ancres du fut le long de l'humerus (0,30 : l'ancien calcul, kNkCsRigCorrFutDebut).
			void PreparerCorrEpaule(const avatar::NkMhSkeleton &S, const NkVector<math::NkVec3f> &J,
									const Maillage &repos, const avatar::NkMhWeight &W, int32 cote, float64 rrTorse,
									float64 yTorse, float64 sFut, int32 lisseM, CorrEpaule &c) {
				c.sommets.Resize(0u);
				c.mT.Resize(0u);
				c.mA.Resize(0u);
				const char *const kNoms[2][4] = {{"clavicle.L", "upperarm01.L", "upperarm02.L", "lowerarm01.L"},
												 {"clavicle.R", "upperarm01.R", "upperarm02.R", "lowerarm01.R"}};
				const int32 iClav = TrouverOs(S, kNoms[cote][0]);
				c.iHum1 = TrouverOs(S, kNoms[cote][1]);
				c.iHum2 = TrouverOs(S, kNoms[cote][2]);
				const int32 iAvb = TrouverOs(S, kNoms[cote][3]);
				if (iClav < 0 || c.iHum1 < 0 || c.iHum2 < 0 || iAvb < 0 || S.bones[(uint32)iClav].parentIndex < 0 ||
					S.bones[(uint32)c.iHum1].headIndex < 0 || S.bones[(uint32)iAvb].headIndex < 0)
					return;
				c.iTorse = S.bones[(uint32)iClav].parentIndex;
				const math::NkVec3f &jg = J[(uint32)S.bones[(uint32)c.iHum1].headIndex];
				const math::NkVec3f &jc = J[(uint32)S.bones[(uint32)iAvb].headIndex];
				c.gh = Fv(0.1 * jg.x, 0.1 * jg.y, 0.1 * jg.z);
				c.cd = Fv(0.1 * jc.x, 0.1 * jc.y, 0.1 * jc.z);
				const V3 ab = Sub(c.cd, c.gh);
				const float64 Lh2 = Len2(ab);
				if (Lh2 < 1e-10)
					return;
				c.th0 = ElevationDeg(ab);
				const float64 sx = c.gh.x >= 0.0 ? 1.0 : -1.0;
				const uint32 nv = (uint32)repos.p.Size();
				const uint32 nos = (uint32)S.bones.Size();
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
					for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k)
						if ((float64)W.weight[k] > domW[W.vertices[k]]) {
							domW[W.vertices[k]] = (float64)W.weight[k];
							dom[W.vertices[k]] = (int32)b;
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
					// v1 (gardee, raison : cTA rendait S3 rouge 5/28, le bord du fut, entre 1,25 et 1,5 rayon et de 30
					// a 35 %, recevait la forme du torse et s'etranglait) : s >= 0.35 && s <= 0.8 && rr <= 1.25 ancien
					// (lot -16, devenu reglable ; 0,30 le redonne au bit) : else if (s >= 0.30 && s <= 0.85 && rr
					// <= 1.5)
					else if (s >= sFut && s <= 0.85 && rr <= 1.5)
						a = 1.0;
					else if (s > 0.9)
						t = 0.0;
					// ancien (lot -16, devenu reglable ; 1,8 et 0,07 le redonnent au bit) :
					// else if (y < -0.07 && rr >= 1.8 && (r.x - c.gh.x) * sx < -0.01)
					else if (y < -yTorse && rr >= rrTorse && (r.x - c.gh.x) * sx < -0.01)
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
				// (23/12, lot -16, voie 8) lisseM passes de Jacobi (poids 1/l^2) sur mT et mA de toute la zone, ancres
				// comprises : la pente du champ ne casse plus au bord des ancres. 0 : l'ancien calcul au bit.
				if (lisseM > 0) {
					static NkVector<float64> mm;
					mm.Resize(nv);
					for (int32 q = 0; q < 2; ++q)
						for (int32 passe = 0; passe < lisseM; ++passe) {
							for (uint32 i = 0; i < nv; ++i) {
								mm[i] = m[q][i];
								if (vDebut[i + 1u] == vDebut[i] || Len2(Sub(repos.p[i], c.gh)) >= 0.30 * 0.30)
									continue;
								float64 sw = 0.0, sm = 0.0;
								for (uint32 k = vDebut[i]; k < vDebut[i + 1u]; ++k) {
									sw += vPoids[k];
									sm += vPoids[k] * m[q][vListe[k]];
								}
								mm[i] = sm / sw;
							}
							for (uint32 i = 0; i < nv; ++i)
								m[q][i] = mm[i];
						}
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
				NkPrintfOutput(
					"RIGCORRPREP cote=%d sommets=%u libres=%u iterations=%u rayon_fut_cm=%.3f theta0_deg=%.3f\n", cote,
					(uint32)c.sommets.Size(), nLibre, it, 100.0 * rb, c.th0);
			}

			/// La forme correctrice d'un cote ajoutee a la pose (voir CorrEpaule) ; rend g.
			/// (23/12, lot -16) angleTDeg : l'angle ou la forme du TORSE vaut pleinement (gT) ; egal a angleDeg,
			/// l'ancien calcul au bit (meme formule).
			float64 AppliquerCorrEpaule(const CorrEpaule &c, const NkVector<Rigide> &M, const Maillage &repos,
										float64 gainT, float64 gainA, float64 angleDeg, float64 angleTDeg, bool rot,
										Maillage &pose) {
				if (c.sommets.Size() == 0u || c.iTorse < 0 || (gainT <= 0.0 && gainA <= 0.0))
					return 0.0;
				const Rigide &Mt = M[(uint32)c.iTorse];
				const Rigide &Ma = M[(uint32)c.iHum2];
				const V3 d = Sub(Appliquer(Ma, c.cd), Appliquer(M[(uint32)c.iHum1], c.gh));
				// la direction de l'humerus dans le repere du torse (transposee de la rotation du torse)
				const V3 dl =
					Fv(Mt.r[0] * d.x + Mt.r[3] * d.y + Mt.r[6] * d.z, Mt.r[1] * d.x + Mt.r[4] * d.y + Mt.r[7] * d.z,
					   Mt.r[2] * d.x + Mt.r[5] * d.y + Mt.r[8] * d.z);
				const float64 den = angleDeg - c.th0;
				if (den <= 1e-6)
					return 0.0;
				const float64 elev = ElevationDeg(dl);
				float64 g = (elev - c.th0) / den;
				g = g < 0.0 ? 0.0 : (g > 1.0 ? 1.0 : g);
				if (g <= 0.0)
					return 0.0;
				// (23/12, lot -16) la forme du torse a sa propre rampe quand angleTDeg differe
				const bool rampeT = angleTDeg != angleDeg && angleTDeg - c.th0 > 1e-6;
				float64 gT = g;
				if (rampeT) {
					gT = (elev - c.th0) / (angleTDeg - c.th0);
					gT = gT < 0.0 ? 0.0 : (gT > 1.0 ? 1.0 : gT);
				}
				if (rot) {
					// (23/12, lot -16, voie 5) LE MELANGE PAR ROTATION : D = T^-1 A (le bras vu du torse) ; un sommet
					// libre tourne autour de la tete humerale d'une fraction f de la rotation de D (Rodrigues), sa tete
					// glissant de f * (D(gh) - gh), puis suit le torse. f = 0 : T(r) ; f = 1 : A(r). Le rayon autour de
					// la tete est garde : le fut libre ne s'ecrase plus vers la corde.
					float64 Rd[9];
					for (int32 i = 0; i < 3; ++i)
						for (int32 j = 0; j < 3; ++j)
							Rd[i * 3 + j] = Mt.r[i] * Ma.r[j] + Mt.r[3 + i] * Ma.r[3 + j] + Mt.r[6 + i] * Ma.r[6 + j];
					float64 td[3];
					for (int32 i = 0; i < 3; ++i)
						td[i] = Mt.r[i] * (Ma.t[0] - Mt.t[0]) + Mt.r[3 + i] * (Ma.t[1] - Mt.t[1]) +
								Mt.r[6 + i] * (Ma.t[2] - Mt.t[2]);
					const V3 dgh = Fv(Rd[0] * c.gh.x + Rd[1] * c.gh.y + Rd[2] * c.gh.z + td[0] - c.gh.x,
									  Rd[3] * c.gh.x + Rd[4] * c.gh.y + Rd[5] * c.gh.z + td[1] - c.gh.y,
									  Rd[6] * c.gh.x + Rd[7] * c.gh.y + Rd[8] * c.gh.z + td[2] - c.gh.z);
					const V3 ax0 = Fv(Rd[7] - Rd[5], Rd[2] - Rd[6], Rd[3] - Rd[1]);
					const float64 nax = math::NkSqrt(Len2(ax0));
					const float64 theta = math::NkAtan2(0.5 * nax, 0.5 * (Rd[0] + Rd[4] + Rd[8] - 1.0));
					const V3 axe = nax > 1e-12 ? Mul(ax0, 1.0 / nax) : Fv(1.0, 0.0, 0.0);
					for (usize k = 0; k < c.sommets.Size(); ++k) {
						const uint32 v = c.sommets[k];
						const float64 wT = gainT * c.mT[k];
						const float64 wA = gainA * c.mA[k];
						const float64 w = wT + wA;
						if (w <= 0.0)
							continue;
						const float64 f = wA / w;
						const V3 q = Sub(repos.p[v], c.gh);
						const float64 phi = f * theta;
						const float64 cp = math::NkCos(phi);
						const float64 sp = math::NkSin(phi);
						const V3 qr = Add(Add(Mul(q, cp), Mul(Cross(axe, q), sp)), Mul(axe, Dot(axe, q) * (1.0 - cp)));
						const V3 cible = Appliquer(Mt, Add(Add(c.gh, Mul(dgh, f)), qr));
						const float64 gg = rampeT ? (wT * gT + wA * g) / w : g;
						const V3 &p = pose.p[v];
						pose.p[v] = Add(p, Mul(Sub(cible, p), gg * w));
					}
					return g;
				}
				for (usize k = 0; k < c.sommets.Size(); ++k) {
					const uint32 v = c.sommets[k];
					const V3 &p = pose.p[v];
					const V3 vt = Mul(Sub(Appliquer(Mt, repos.p[v]), p), gainT * c.mT[k]);
					const V3 va = Mul(Sub(Appliquer(Ma, repos.p[v]), p), gainA * c.mA[k]);
					if (rampeT)
						pose.p[v] = Add(p, Add(Mul(vt, gT), Mul(va, g)));
					else
						pose.p[v] = Add(p, Mul(Add(vt, va), g));
				}
				return g;
			}

			/// (23/12/2026, lot -16) LA FORME CORRECTRICE DU CREUX DE L'AISSELLE (NkCsRig.h,
			/// kNkCsRigAisselle ; criteres_aisselle_correctrice.json). Les sommets mobiles : ceux de CorrEpaule a moins
			/// de R de la tete humerale, hors du fut ancre au bras (mA < 0,99). Les aretes : celles du repos qui
			/// touchent un sommet mobile, avec leur longueur au repos. Les autres sommets tiennent le bord.
			struct CorrAisselle {
					NkVector<uint8> mobile;
					NkVector<uint32> mobiles;
					NkVector<uint32> ea;
					NkVector<uint32> eb;
					NkVector<float64> l0;
					// (15 h 42, voie 7) les voisins de chaque sommet (CSR), pour le lissage de Taubin
					NkVector<uint32> nDebut;
					NkVector<uint32> nListe;
			};

			/// libresSeuls (voie 7) : seuls les sommets LIBRES de CorrEpaule (mT et mA < 0,99) sont mobiles.
			void PreparerCorrAisselle(const CorrEpaule &c, const Maillage &repos, float64 rayon, int32 cote,
									  bool libresSeuls, CorrAisselle &a) {
				a.mobiles.Resize(0u);
				a.ea.Resize(0u);
				a.eb.Resize(0u);
				a.l0.Resize(0u);
				const uint32 nv = (uint32)repos.p.Size();
				a.mobile.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					a.mobile[i] = 0u;
				if (c.sommets.Size() == 0u || c.iTorse < 0)
					return;
				for (usize k = 0; k < c.sommets.Size(); ++k) {
					const uint32 v = c.sommets[k];
					if (c.mA[k] < 0.99 && (!libresSeuls || c.mT[k] < 0.99) &&
						Len2(Sub(repos.p[v], c.gh)) < rayon * rayon) {
						a.mobile[v] = 1u;
						a.mobiles.PushBack(v);
					}
				}
				// chaque arete interieure apparait deux fois (une par triangle, sens opposes) : on la garde dans le
				// sens croissant, donc une fois
				const uint32 nt = repos.NbTri();
				for (uint32 i = 0; i < nt; ++i)
					for (uint32 e = 0; e < 3u; ++e) {
						const uint32 x = repos.t[3u * i + e];
						const uint32 y = repos.t[3u * i + (e + 1u) % 3u];
						if (x >= y || (!a.mobile[x] && !a.mobile[y]))
							continue;
						a.ea.PushBack(x);
						a.eb.PushBack(y);
						a.l0.PushBack(math::NkSqrt(Len2(Sub(repos.p[x], repos.p[y]))));
					}
				// les voisins (CSR) des extremites des aretes gardees
				a.nDebut.Resize(nv + 1u);
				for (uint32 i = 0; i <= nv; ++i)
					a.nDebut[i] = 0u;
				for (usize e = 0; e < a.ea.Size(); ++e) {
					++a.nDebut[a.ea[e] + 1u];
					++a.nDebut[a.eb[e] + 1u];
				}
				for (uint32 i = 0; i < nv; ++i)
					a.nDebut[i + 1u] += a.nDebut[i];
				a.nListe.Resize(a.nDebut[nv]);
				static NkVector<uint32> rempli;
				rempli.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					rempli[i] = a.nDebut[i];
				for (usize e = 0; e < a.ea.Size(); ++e) {
					a.nListe[rempli[a.ea[e]]++] = a.eb[e];
					a.nListe[rempli[a.eb[e]]++] = a.ea[e];
				}
				NkPrintfOutput("RIGAISSELLEPREP cote=%d mobiles=%u aretes=%u rayon_m=%.3f libres_seuls=%d\n", cote,
							   (uint32)a.mobiles.Size(), (uint32)a.ea.Size(), rayon, libresSeuls ? 1 : 0);
			}

			/// La forme du creux d'un cote ajoutee a la pose : nIt passes de Gauss-Seidel vers les longueurs du repos
			/// sur une copie, puis pose += gain * g * (copie - pose) sur les sommets mobiles ; rend le deplacement max
			/// (m). mode 1 (voie 7) : nIt passes de Taubin (lambda 0,5 puis mu -0,53, Jacobi) au lieu des longueurs.
			float64 AppliquerCorrAisselle(const CorrAisselle &a, float64 gain, float64 g, int32 nIt, int32 mode,
										  Maillage &pose) {
				if (a.mobiles.Size() == 0u || g <= 0.0 || gain == 0.0)
					return 0.0;
				static NkVector<V3> q;
				static NkVector<V3> q2;
				const uint32 nv = (uint32)pose.p.Size();
				q.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					q[i] = pose.p[i];
				if (mode == 1) {
					q2.Resize(nv);
					for (int32 it = 0; it < 2 * nIt; ++it) {
						const float64 pas = (it % 2 == 0) ? 0.5 : -0.53;
						for (usize k = 0; k < a.mobiles.Size(); ++k) {
							const uint32 v = a.mobiles[k];
							const uint32 n0 = a.nDebut[v];
							const uint32 n1 = a.nDebut[v + 1u];
							if (n1 == n0) {
								q2[v] = q[v];
								continue;
							}
							V3 m = Fv(0.0, 0.0, 0.0);
							for (uint32 j = n0; j < n1; ++j)
								m = Add(m, q[a.nListe[j]]);
							m = Mul(m, 1.0 / (float64)(n1 - n0));
							q2[v] = Add(q[v], Mul(Sub(m, q[v]), pas));
						}
						for (usize k = 0; k < a.mobiles.Size(); ++k)
							q[a.mobiles[k]] = q2[a.mobiles[k]];
					}
					nIt = 0;
				}
				for (int32 it = 0; it < nIt; ++it)
					for (usize e = 0; e < a.ea.Size(); ++e) {
						const uint32 x = a.ea[e];
						const uint32 y = a.eb[e];
						const V3 d = Sub(q[y], q[x]);
						const float64 L = math::NkSqrt(Len2(d));
						if (L < 1e-12)
							continue;
						const float64 wx = a.mobile[x] ? 1.0 : 0.0;
						const float64 wy = a.mobile[y] ? 1.0 : 0.0;
						const float64 f = (L - a.l0[e]) / (L * (wx + wy));
						q[x] = Add(q[x], Mul(d, f * wx));
						q[y] = Sub(q[y], Mul(d, f * wy));
					}
				float64 dmax = 0.0;
				for (usize k = 0; k < a.mobiles.Size(); ++k) {
					const uint32 v = a.mobiles[k];
					const V3 dv = Mul(Sub(q[v], pose.p[v]), gain * g);
					const float64 l2 = Len2(dv);
					if (l2 > dmax)
						dmax = l2;
					pose.p[v] = Add(pose.p[v], dv);
				}
				return math::NkSqrt(dmax);
			}

			/// (23/12/2026, lot -16b) LA FORME SCULPTEE DU CREUX DE L'AISSELLE (NkCsRig.h,
			/// kNkCsRigCreux ; criteres_aisselle_sculptee.json). Une forme correctrice dans l'espace de la pose,
			/// calculee sur CHAQUE corps par une regle geometrique : h(v) = (moyenne des voisins - v) . n(v), la
			/// courbure moyenne approchee ; h0 au repos. A la pose, des passes de Jacobi poussent chaque sommet du
			/// creux le long de sa normale posee de lambda (h - h0) : ou la pose a creuse (pli, pincement), la peau
			/// ressort ; ou elle a bombe, elle rentre. Ajoutee avec le poids w(theta), smoothstep de l'elevation de
			/// l'humerus entre A et B.
			struct CorrCreux {
					NkVector<uint32> mobiles;
					NkVector<uint32> nDebut;
					NkVector<uint32> nListe;
					NkVector<float64> h0; ///< par sommet mobile (meme ordre que mobiles)
					// (16 h 00, c2) l'amortissement par sommet mobile (1 sans filtre) et le drapeau du filtre
					NkVector<float64> phi;
					bool filtre = false;
			};

			/// Les normales des sommets (somme des produits vectoriels des triangles, normalisee).
			void NormalesSommets(const Maillage &m, NkVector<V3> &n) {
				const uint32 nv = (uint32)m.p.Size();
				n.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					n[i] = Fv(0.0, 0.0, 0.0);
				const uint32 nt = m.NbTri();
				for (uint32 i = 0; i < nt; ++i) {
					const uint32 a = m.t[3u * i], b = m.t[3u * i + 1u], c = m.t[3u * i + 2u];
					const V3 f = Cross(Sub(m.p[b], m.p[a]), Sub(m.p[c], m.p[a]));
					n[a] = Add(n[a], f);
					n[b] = Add(n[b], f);
					n[c] = Add(n[c], f);
				}
				for (uint32 i = 0; i < nv; ++i) {
					const float64 l = math::NkSqrt(Len2(n[i]));
					if (l > 1e-20)
						n[i] = Mul(n[i], 1.0 / l);
				}
			}

			/// filtre (c2, 16 h 00) : le domaine monte a tete + 4 cm et chaque sommet recoit l'amortissement phi
			/// (smoothstep radial, 1 jusqu'a R/2, 0 a R, fois smoothstep vertical, 1 sous tete - 2 cm, 0 a tete + 4 cm)
			/// ; sans filtre : c1.
			void PreparerCorrCreux(const CorrEpaule &c, const Maillage &repos, float64 rayon, int32 cote, bool filtre,
								   CorrCreux &k) {
				k.mobiles.Resize(0u);
				k.h0.Resize(0u);
				k.phi.Resize(0u);
				k.filtre = filtre;
				if (c.sommets.Size() == 0u || c.iTorse < 0)
					return;
				const uint32 nv = (uint32)repos.p.Size();
				const float64 sx = c.gh.x >= 0.0 ? 1.0 : -1.0;
				const float64 yHaut = filtre ? 0.04 : 0.02;
				for (uint32 i = 0; i < nv; ++i) {
					const V3 &r = repos.p[i];
					const float64 d2 = Len2(Sub(r, c.gh));
					if (!(d2 < rayon * rayon && r.y < c.gh.y + yHaut && r.x * sx > 0.0))
						continue;
					float64 ph = 1.0;
					if (filtre) {
						float64 u = (rayon - math::NkSqrt(d2)) / (0.5 * rayon);
						u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
						float64 t = (c.gh.y + 0.04 - r.y) / 0.06;
						t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
						ph = u * u * (3.0 - 2.0 * u) * t * t * (3.0 - 2.0 * t);
					}
					k.mobiles.PushBack(i);
					k.phi.PushBack(ph);
				}
				// les voisins (CSR) de tous les sommets, par les triangles (deux par triangle, doublons sans effet sur
				// la moyenne d'un maillage ferme : chaque voisin y apparait deux fois)
				const uint32 nt = repos.NbTri();
				k.nDebut.Resize(nv + 1u);
				for (uint32 i = 0; i <= nv; ++i)
					k.nDebut[i] = 0u;
				for (uint32 i = 0; i < 3u * nt; ++i)
					k.nDebut[repos.t[i] + 1u] += 2u;
				for (uint32 i = 0; i < nv; ++i)
					k.nDebut[i + 1u] += k.nDebut[i];
				k.nListe.Resize(k.nDebut[nv]);
				static NkVector<uint32> rempli;
				rempli.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					rempli[i] = k.nDebut[i];
				for (uint32 i = 0; i < nt; ++i)
					for (uint32 e = 0; e < 3u; ++e) {
						const uint32 a = repos.t[3u * i + e];
						k.nListe[rempli[a]++] = repos.t[3u * i + (e + 1u) % 3u];
						k.nListe[rempli[a]++] = repos.t[3u * i + (e + 2u) % 3u];
					}
				static NkVector<V3> n;
				NormalesSommets(repos, n);
				for (usize q = 0; q < k.mobiles.Size(); ++q) {
					const uint32 v = k.mobiles[q];
					const uint32 n0 = k.nDebut[v], n1 = k.nDebut[v + 1u];
					V3 m = Fv(0.0, 0.0, 0.0);
					for (uint32 j = n0; j < n1; ++j)
						m = Add(m, repos.p[k.nListe[j]]);
					const float64 h = n1 > n0 ? Dot(Sub(Mul(m, 1.0 / (float64)(n1 - n0)), repos.p[v]), n[v]) : 0.0;
					k.h0.PushBack(h);
				}
				NkPrintfOutput("RIGCREUXPREP cote=%d sommets=%u rayon_m=%.3f\n", cote, (uint32)k.mobiles.Size(), rayon);
			}

			/// La forme sculptee d'un cote ajoutee a la pose ; w est deja le poids de l'angle ; rend le deplacement max
			/// (m). glisse (lot -16c) : au lieu de la poussee le long de la normale, la peau du creux GLISSE dans le
			/// plan tangent : chaque sommet recoit la moitie de la moyenne de (L - L0) / L (q_j - q_i) sur ses aretes
			/// (L0 du repos), projetee dans le plan tangent, fois phi : la peau va de la zone comprimee vers la zone
			/// tiree. glisse 2 (16 h 32) : la glisse SUR la surface posee ; chaque sommet garde un sommet d'accueil du
			/// maillage pose (marche vers le voisin pose le plus proche), le pas est projete sur le plan tangent de
			/// l'accueil et le sommet est ramene sur ce plan a chaque passe (glisse 1 : le plan tangent fige du depart,
			/// le sommet quitte la surface).
			float64 AppliquerCorrCreux(const CorrCreux &k, float64 gain, float64 w, int32 nIt, int32 glisse,
									   const Maillage &repos, Maillage &pose) {
				if (k.mobiles.Size() == 0u || w <= 0.0 || gain == 0.0)
					return 0.0;
				static NkVector<V3> n;
				NormalesSommets(pose, n);
				static NkVector<V3> q;
				static NkVector<V3> q2;
				const uint32 nv = (uint32)pose.p.Size();
				q.Resize(nv);
				q2.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					q[i] = pose.p[i];
				static NkVector<uint32> accueil;
				accueil.Resize(k.mobiles.Size());
				for (usize s = 0; s < k.mobiles.Size(); ++s)
					accueil[s] = k.mobiles[s];
				if (glisse != 0) {
					for (int32 it = 0; it < nIt; ++it) {
						for (usize s = 0; s < k.mobiles.Size(); ++s) {
							const uint32 v = k.mobiles[s];
							const uint32 n0 = k.nDebut[v], n1 = k.nDebut[v + 1u];
							if (n1 == n0) {
								q2[v] = q[v];
								continue;
							}
							V3 acc = Fv(0.0, 0.0, 0.0);
							for (uint32 j = n0; j < n1; ++j) {
								const uint32 u = k.nListe[j];
								const V3 d = Sub(q[u], q[v]);
								const float64 L = math::NkSqrt(Len2(d));
								if (L < 1e-12)
									continue;
								const float64 L0 = math::NkSqrt(Len2(Sub(repos.p[u], repos.p[v])));
								acc = Add(acc, Mul(d, (L - L0) / L));
							}
							V3 dv = Mul(acc, 0.5 / (float64)(n1 - n0));
							const uint32 ha = glisse == 2 ? accueil[s] : v;
							dv = Sub(dv, Mul(n[ha], Dot(n[ha], dv)));
							q2[v] = Add(q[v], Mul(dv, k.phi[s]));
						}
						for (usize s = 0; s < k.mobiles.Size(); ++s)
							q[k.mobiles[s]] = q2[k.mobiles[s]];
						if (glisse == 2) {
							// le sommet d'accueil suit le sommet (au plus 8 pas vers le voisin pose plus proche), puis
							// le sommet revient sur le plan tangent pose de son accueil
							for (usize s = 0; s < k.mobiles.Size(); ++s) {
								const uint32 v = k.mobiles[s];
								uint32 h = accueil[s];
								float64 dh2m = Len2(Sub(q[v], pose.p[h]));
								for (int32 pas = 0; pas < 8; ++pas) {
									uint32 mieux = h;
									for (uint32 j = k.nDebut[h]; j < k.nDebut[h + 1u]; ++j) {
										const uint32 u = k.nListe[j];
										const float64 d2u = Len2(Sub(q[v], pose.p[u]));
										if (d2u < dh2m) {
											dh2m = d2u;
											mieux = u;
										}
									}
									if (mieux == h)
										break;
									h = mieux;
								}
								accueil[s] = h;
								q[v] = Sub(q[v], Mul(n[h], Dot(n[h], Sub(q[v], pose.p[h]))));
							}
						}
					}
					nIt = 0;
				}
				static NkVector<float64> dh;
				static NkVector<float64> dh2;
				if (k.filtre) {
					dh.Resize(nv);
					dh2.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						dh[i] = 0.0;
				}
				for (int32 it = 0; it < nIt; ++it) {
					if (k.filtre) {
						// c2 : l'ecart de courbure de chaque sommet, lisse sur le domaine (0 hors domaine), puis la
						// poussee amortie par phi
						for (usize s = 0; s < k.mobiles.Size(); ++s) {
							const uint32 v = k.mobiles[s];
							const uint32 n0 = k.nDebut[v], n1 = k.nDebut[v + 1u];
							float64 h = k.h0[s];
							if (n1 > n0) {
								V3 m = Fv(0.0, 0.0, 0.0);
								for (uint32 j = n0; j < n1; ++j)
									m = Add(m, q[k.nListe[j]]);
								h = Dot(Sub(Mul(m, 1.0 / (float64)(n1 - n0)), q[v]), n[v]);
							}
							dh[v] = h - k.h0[s];
						}
						for (int32 passe = 0; passe < 3; ++passe) {
							for (usize s = 0; s < k.mobiles.Size(); ++s) {
								const uint32 v = k.mobiles[s];
								const uint32 n0 = k.nDebut[v], n1 = k.nDebut[v + 1u];
								float64 sm = 0.0;
								for (uint32 j = n0; j < n1; ++j)
									sm += dh[k.nListe[j]];
								dh2[v] = n1 > n0 ? 0.5 * dh[v] + 0.5 * sm / (float64)(n1 - n0) : dh[v];
							}
							for (usize s = 0; s < k.mobiles.Size(); ++s)
								dh[k.mobiles[s]] = dh2[k.mobiles[s]];
						}
						for (usize s = 0; s < k.mobiles.Size(); ++s) {
							const uint32 v = k.mobiles[s];
							q[v] = Add(q[v], Mul(n[v], 0.5 * dh[v] * k.phi[s]));
						}
						continue;
					}
					for (usize s = 0; s < k.mobiles.Size(); ++s) {
						const uint32 v = k.mobiles[s];
						const uint32 n0 = k.nDebut[v], n1 = k.nDebut[v + 1u];
						if (n1 == n0) {
							q2[v] = q[v];
							continue;
						}
						V3 m = Fv(0.0, 0.0, 0.0);
						for (uint32 j = n0; j < n1; ++j)
							m = Add(m, q[k.nListe[j]]);
						const float64 h = Dot(Sub(Mul(m, 1.0 / (float64)(n1 - n0)), q[v]), n[v]);
						q2[v] = Add(q[v], Mul(n[v], 0.5 * (h - k.h0[s])));
					}
					for (usize s = 0; s < k.mobiles.Size(); ++s)
						q[k.mobiles[s]] = q2[k.mobiles[s]];
				}
				float64 dmax = 0.0;
				for (usize s = 0; s < k.mobiles.Size(); ++s) {
					const uint32 v = k.mobiles[s];
					const V3 dv = Mul(Sub(q[v], pose.p[v]), gain * w);
					if (Len2(dv) > dmax)
						dmax = Len2(dv);
					pose.p[v] = Add(pose.p[v], dv);
				}
				return math::NkSqrt(dmax);
			}

			/// (23/12, lot -16c suite) Le maillage plus fin dans le creux (kNkCsRigRaffine, criteres_aisselle_fin.json)
			/// : les sommets neufs (milieux d'aretes, centres de faces) et leurs parents (sommets d'origine), le repos
			/// fin (sommets d'origine puis neufs, triangles fins) et, pour chaque triangle d'origine, son contour dans
			/// le maillage fin (coins, milieux, centre), pour mesurer les plis a l'echelle d'origine.
			struct Raffinement {
					uint32 nv0 = 0u;
					NkVector<uint32> parDebut; ///< nombre de sommets neufs + 1 bornes
					NkVector<uint32> parListe; ///< les parents de chaque sommet neuf
					NkVector<uint8> parent;	   ///< 1 si le sommet d'origine est parent d'un sommet neuf
					Maillage repos;			   ///< le repos fin
					NkVector<uint32> conDebut; ///< nombre de triangles d'origine + 1 bornes
					NkVector<uint32> conListe; ///< le contour de chaque triangle d'origine dans le maillage fin
			};

			/// Chaque face qui touche le creux (un sommet a moins de `rayon` d'une tete humerale, sous tete + 4 cm, de
			/// son cote) recoit le milieu de ses aretes ; toute face qui a une arete coupee recoit son centre et
			/// devient un eventail de triangles autour de lui ; les autres faces gardent leurs triangles (eventail du
			/// premier sommet).
			void PreparerRaffinement(const Maillage &repos, const V3 *gh, int32 nGh, float64 rayon, Raffinement &r) {
				const uint32 nv = (uint32)repos.p.Size();
				const uint32 nf = repos.NbFaces();
				r.nv0 = nv;
				r.repos.p = repos.p;
				r.repos.faceDebut.Resize(0u);
				r.repos.faceSommets.Resize(0u);
				r.repos.t.Resize(0u);
				r.parDebut.Resize(1u);
				r.parDebut[0] = 0u;
				r.parListe.Resize(0u);
				r.conDebut.Resize(1u);
				r.conDebut[0] = 0u;
				r.conListe.Resize(0u);
				r.parent.Resize(nv);
				static NkVector<uint8> dans;
				dans.Resize(nv);
				for (uint32 i = 0; i < nv; ++i) {
					r.parent[i] = 0u;
					dans[i] = 0u;
					const V3 &p = repos.p[i];
					for (int32 c = 0; c < nGh; ++c) {
						const float64 sx = gh[c].x >= 0.0 ? 1.0 : -1.0;
						if (Len2(Sub(p, gh[c])) < rayon * rayon && p.y < gh[c].y + 0.04 && p.x * sx > 0.0)
							dans[i] = 1u;
					}
				}
				// les aretes coupees : listes chainees par le plus petit sommet
				static NkVector<int32> tete;
				static NkVector<uint32> aAutre;
				static NkVector<uint32> aNeuf;
				static NkVector<int32> aSuivant;
				tete.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					tete[i] = -1;
				aAutre.Resize(0u);
				aNeuf.Resize(0u);
				aSuivant.Resize(0u);
				auto trouver = [&](uint32 a, uint32 b) -> int32 {
					const uint32 x = a < b ? a : b;
					const uint32 y = a < b ? b : a;
					for (int32 e = tete[x]; e >= 0; e = aSuivant[(uint32)e])
						if (aAutre[(uint32)e] == y)
							return (int32)aNeuf[(uint32)e];
					return -1;
				};
				auto milieu = [&](uint32 a, uint32 b) {
					if (trouver(a, b) >= 0)
						return;
					const uint32 x = a < b ? a : b;
					const uint32 y = a < b ? b : a;
					const uint32 id = (uint32)r.repos.p.Size();
					r.repos.p.PushBack(Mul(Add(repos.p[a], repos.p[b]), 0.5));
					r.parListe.PushBack(a);
					r.parListe.PushBack(b);
					r.parDebut.PushBack((uint32)r.parListe.Size());
					r.parent[a] = 1u;
					r.parent[b] = 1u;
					aAutre.PushBack(y);
					aNeuf.PushBack(id);
					aSuivant.PushBack(tete[x]);
					tete[x] = (int32)aAutre.Size() - 1;
				};
				for (uint32 f = 0; f < nf; ++f) {
					const uint32 a = repos.faceDebut[f], b = repos.faceDebut[f + 1u];
					bool touche = false;
					for (uint32 k = a; k < b; ++k)
						if (dans[repos.faceSommets[k]])
							touche = true;
					if (!touche)
						continue;
					for (uint32 k = a; k < b; ++k)
						milieu(repos.faceSommets[k], repos.faceSommets[k + 1u < b ? k + 1u : a]);
				}
				static NkVector<uint32> bord;
				for (uint32 f = 0; f < nf; ++f) {
					const uint32 a = repos.faceDebut[f], b = repos.faceDebut[f + 1u];
					const uint32 nk = b - a;
					bool coupee = false;
					for (uint32 k = a; k < b; ++k)
						if (trouver(repos.faceSommets[k], repos.faceSommets[k + 1u < b ? k + 1u : a]) >= 0)
							coupee = true;
					if (!coupee) {
						for (uint32 k = a + 1u; k + 1u < b; ++k) {
							r.repos.t.PushBack(repos.faceSommets[a]);
							r.repos.t.PushBack(repos.faceSommets[k]);
							r.repos.t.PushBack(repos.faceSommets[k + 1u]);
							r.conListe.PushBack(repos.faceSommets[a]);
							r.conListe.PushBack(repos.faceSommets[k]);
							r.conListe.PushBack(repos.faceSommets[k + 1u]);
							r.conDebut.PushBack((uint32)r.conListe.Size());
						}
						continue;
					}
					// le centre, enfant de tous les coins
					const uint32 ctr = (uint32)r.repos.p.Size();
					V3 cm = Fv(0.0, 0.0, 0.0);
					for (uint32 k = a; k < b; ++k) {
						cm = Add(cm, repos.p[repos.faceSommets[k]]);
						r.parListe.PushBack(repos.faceSommets[k]);
						r.parent[repos.faceSommets[k]] = 1u;
					}
					r.repos.p.PushBack(Mul(cm, 1.0 / (float64)nk));
					r.parDebut.PushBack((uint32)r.parListe.Size());
					// le contour de la face (coins et milieux), puis l'eventail autour du centre
					bord.Resize(0u);
					for (uint32 k = a; k < b; ++k) {
						const uint32 s0 = repos.faceSommets[k], s1 = repos.faceSommets[k + 1u < b ? k + 1u : a];
						bord.PushBack(s0);
						const int32 m = trouver(s0, s1);
						if (m >= 0)
							bord.PushBack((uint32)m);
					}
					for (usize i = 0; i < bord.Size(); ++i) {
						r.repos.t.PushBack(ctr);
						r.repos.t.PushBack(bord[i]);
						r.repos.t.PushBack(bord[i + 1u < bord.Size() ? i + 1u : 0u]);
					}
					// le contour de chaque triangle d'origine (eventail du premier coin) : une arete de la face y
					// apporte son milieu, une diagonale passe par le centre
					for (uint32 k = a + 1u; k + 1u < b; ++k) {
						const uint32 s0 = repos.faceSommets[a], s1 = repos.faceSommets[k],
									 s2 = repos.faceSommets[k + 1u];
						r.conListe.PushBack(s0);
						if (k == a + 1u) {
							const int32 m = trouver(s0, s1);
							if (m >= 0)
								r.conListe.PushBack((uint32)m);
						} else
							r.conListe.PushBack(ctr);
						r.conListe.PushBack(s1);
						const int32 m12 = trouver(s1, s2);
						if (m12 >= 0)
							r.conListe.PushBack((uint32)m12);
						r.conListe.PushBack(s2);
						if (k + 2u == b) {
							const int32 m = trouver(s2, s0);
							if (m >= 0)
								r.conListe.PushBack((uint32)m);
						} else
							r.conListe.PushBack(ctr);
						r.conDebut.PushBack((uint32)r.conListe.Size());
					}
				}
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
				NkPrintfOutput("VALIDER abime=%s\n", abime);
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
			NkPrintfOutput("VALIDER chamfer_mm=%.4f hausdorff_mm=%.4f vers_brut_moy_mm=%.4f depuis_brut_moy_mm=%.4f\n",
						   500.0 * (ab + ba), 1000.0 * Max2(abMax, baMax), 1000.0 * ab, 1000.0 * ba);
			return 0;
		}

		int32 NkCsValiderRig(const char *donnees, const char *reglages) {
			const char *abime = env::GetEnvVar("NK_CS_ABIMER");
			const bool echanger = abime && Egal(abime, "poids");
			char pq[512] = {0};
			static avatar::NkAvMhDonnees d;
			if (!avatar::NkAvMhCharger(donnees, d, pq, sizeof(pq))) {
				NkPrintfOutput("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			static avatar::NkAvMhPersonnage per;
			if (reglages && !Egal(reglages, "-") && !avatar::NkAvMhLireReglages(reglages, per, pq, sizeof(pq))) {
				NkPrintfOutput("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			static NkVector<math::NkVec3f> G;
			avatar::NkAvMhBilan bilan;
			if (!avatar::NkAvMhConstruire(d, per.global, G, bilan, pq, sizeof(pq))) {
				NkPrintfOutput("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			const uint32 nv = (uint32)G.Size();
			static avatar::NkMhSkeleton S;
			static avatar::NkMhWeight P;
			char chemin[600];
			NkSnprintf(chemin, sizeof(chemin), "%s/rigs/default.mhskel", donnees);
			if (!avatar::NkMhReadSkeleton(chemin, nv, S, pq, sizeof(pq))) {
				NkPrintfOutput("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			NkSnprintf(chemin, sizeof(chemin), "%s/rigs/default_weights.mhw", donnees);
			// (07/12) NK_CS_RIG_MHW=<fichier .mhw> : des poids de depart transferes d'un rig de
			// reference (essai de banc ; seul UBC, CC0, peut etre livre) a la place des poids MakeHuman ; la suite
			// (lissage, trapeze, aide, formes correctrices) est la meme. Absent ou vide : rien ne change. GARDE EN
			// COMMENTAIRE (raison : jamais construit, memoire libre < 8 Go pendant toute la session ; le banc des poids
			// transferes passe sans lui, par un dossier de donnees a jonctions, NK_CS_DONNEES_BANC de planche_bras.py).
			// A reactiver avec la construction qui le prouve (contre-epreuve : absent = d0 au bit). if (const char *mhw
			// = env::GetEnvVar("NK_CS_RIG_MHW")) { 	if (mhw[0]) { 		NkSnprintf(chemin, sizeof(chemin), "%s",
			// mhw); 		NkPrintfOutput("RIGMHW %s\n", chemin);
			// 	}
			// }
			if (!avatar::NkMhReadWeights(chemin, S, nv, P, pq, sizeof(pq))) {
				NkPrintfOutput("[valider-rig] ECHEC : %s\n", pq);
				return 2;
			}
			// le repos : la forme (decimetres -> metres), les faces du corps, les articulations regressees
			static Maillage repos;
			{
				static avatar::NkMhMesh src;
				src.vertices = G;
				src.faceStart = d.base.faceStart;
				src.faceVertices = d.base.faceVertices;
				src.faceGroup = d.base.faceGroup;
				src.groups = d.base.groups;
				Depuis(src, 0.1, "body", repos);
			}
			NkVector<math::NkVec3f> J;
			avatar::NkMhPositionsArticulations(S, G, J);
			// (23/12, lot -16c suite) NK_CS_RIG_RAFFINE=1 : le maillage plus fin dans le creux (kNkCsRigRaffine) ; les
			// sommets neufs s'ajoutent a la forme ecrite (apres ceux d'origine) et aux poses ecrites
			int32 raffine = kNkCsRigRaffine;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_RAFFINE"))
				raffine = e[0] == '1' ? 1 : 0;
			float64 raffineR = kNkCsRigRaffineR;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_RAFFINE_R"))
				if (e[0])
					raffineR = NkCsLireReel(e);
			// NK_CS_RIG_RAFFINE_MUTER=1 : la contre-epreuve de l'instrument (chaque sommet neuf monte de 2 cm)
			const char *raffineMuterEnv = env::GetEnvVar("NK_CS_RIG_RAFFINE_MUTER");
			const bool raffineMuter = raffineMuterEnv && raffineMuterEnv[0] == '1';
			static Raffinement raf;
			raf.nv0 = 0u;
			if (raffine) {
				V3 ghs[2];
				int32 nGh = 0;
				const char *const kHum[2] = {"upperarm01.L", "upperarm01.R"};
				for (int32 c = 0; c < 2; ++c) {
					const int32 ih = TrouverOs(S, kHum[c]);
					if (ih >= 0 && S.bones[(uint32)ih].headIndex >= 0) {
						const math::NkVec3f &jg = J[(uint32)S.bones[(uint32)ih].headIndex];
						ghs[nGh++] = Fv(0.1 * jg.x, 0.1 * jg.y, 0.1 * jg.z);
					}
				}
				PreparerRaffinement(repos, ghs, nGh, raffineR, raf);
				NkPrintfOutput("RIGRAFFINE rayon_m=%.3f neufs=%u triangles_fins=%u triangles=%u%s\n", raffineR,
							   (uint32)raf.repos.p.Size() - raf.nv0, raf.repos.NbTri(), repos.NbTri(),
							   raffineMuter ? " MUTE" : "");
			}
			// (06/12) NK_CS_RIG_ECRIRE=<fichier> : la forme entiere (aides comprises, decimetres)
			// et les articulations, pour le prototype du regresseur et des poids (rig_proto.py) ; rien d'autre ne
			// change
			if (const char *ecrire = env::GetEnvVar("NK_CS_RIG_ECRIRE")) {
				if (ecrire[0]) {
					NkString t;
					char l[160];
					// (23/12) NK_CS_RIG_ECRIRE_PRECIS=1 : %.9g, la forme float32 exacte (banc du
					// poignet : la regle en Python sur la MEME forme que le C++) ; sans : %.6f comme avant
					const char *precisEnv = env::GetEnvVar("NK_CS_RIG_ECRIRE_PRECIS");
					const bool precis = precisEnv && precisEnv[0] == '1';
					for (uint32 i = 0; i < nv; ++i) {
						if (precis)
							NkSnprintf(l, sizeof(l), "v %.9g %.9g %.9g\n", (float64)G[i].x, (float64)G[i].y,
									   (float64)G[i].z);
						else
							NkSnprintf(l, sizeof(l), "v %.6f %.6f %.6f\n", (float64)G[i].x, (float64)G[i].y,
									   (float64)G[i].z);
						t.Append(l);
					}
					for (usize k = 0; k < J.Size(); ++k) {
						if (precis)
							NkSnprintf(l, sizeof(l), "j %.9g %.9g %.9g\n", (float64)J[k].x, (float64)J[k].y,
									   (float64)J[k].z);
						else
							NkSnprintf(l, sizeof(l), "j %.6f %.6f %.6f\n", (float64)J[k].x, (float64)J[k].y,
									   (float64)J[k].z);
						t.Append(l);
					}
					// (lot -16c suite) les sommets neufs du maillage fin, apres ceux d'origine (decimetres)
					for (usize i = raf.nv0; raf.nv0 > 0u && i < raf.repos.p.Size(); ++i) {
						const V3 &p = raf.repos.p[i];
						NkSnprintf(l, sizeof(l), "v %.6f %.6f %.6f\n", 10.0 * p.x, 10.0 * p.y, 10.0 * p.z);
						t.Append(l);
					}
					NkFile fs(ecrire, NkFileMode::NK_FileMode_Write_Binary);
					if (fs.IsOpen()) {
						fs.Write(t.Data(), t.Length());
						fs.Close();
					}
				}
			}
			const uint32 nos = (uint32)S.bones.Size();
			// (06/12) les poids LISSES sur la surface de CETTE forme (NkCsRig.h, criteres_rig.json) ;
			// NK_CS_RIG_ANCIEN=1 : la mutation de retour (les poids MakeHuman bruts d'avant), elle doit faire rougir
			// RG1
			const char *ancienEnv = env::GetEnvVar("NK_CS_RIG_ANCIEN");
			const bool ancien = ancienEnv && ancienEnv[0] == '1';
			static avatar::NkMhWeight Pl;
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
			// (23/12) LE POIGNET, notre regle w1 (NkCsRig.h, kNkCsRigPoignet ; PoidsPoignet) sur les
			// poids BRUTS, avant le lissage, comme le fichier .mhw que poignet_poids.py remplacait dans le banc de -14.
			// NK_CS_RIG_POIGNET=0 : sans (la mutation de retour, doit redonner zd0 au bit) ; NK_CS_RIG_POIGNET_A et _B
			// : la fenetre essayee. NK_CS_RIG_ANCIEN=1 garde les poids MakeHuman bruts, sans la regle.
			int32 poignet = kNkCsRigPoignet;
			if (const char *pg = env::GetEnvVar("NK_CS_RIG_POIGNET"))
				if (pg[0])
					poignet = pg[0] == '0' ? 0 : 1;
			if (!ancien && poignet != 0) {
				float64 pa = kNkCsRigPoignetA, pb = kNkCsRigPoignetB;
				if (const char *e = env::GetEnvVar("NK_CS_RIG_POIGNET_A"))
					if (e[0])
						pa = NkCsLireReel(e);
				if (const char *e = env::GetEnvVar("NK_CS_RIG_POIGNET_B"))
					if (e[0])
						pb = NkCsLireReel(e);
				const uint32 nc = pb > pa ? PoidsPoignet(S, G, J, pa, pb, P) : 0u;
				NkPrintfOutput("RIGPOIGNET fenetre=%.3f %.3f sommets_changes=%u\n", pa, pb, nc);
				// NK_CS_RIG_POIGNET_ECRIRE=<fichier> : les poids BRUTS apres la regle (« o <os> <nom> » puis
				// « w <os> <sommet> <poids> », %.9g : le float32 exact), pour les comparer a poignet_poids.py (banc)
				if (const char *pe = env::GetEnvVar("NK_CS_RIG_POIGNET_ECRIRE")) {
					if (pe[0]) {
						NkString t;
						char l[200];
						for (uint32 b = 0; b < nos; ++b) {
							NkSnprintf(l, sizeof(l), "o %u %s\n", b, S.bones[b].name.Data());
							t.Append(l);
							for (uint32 k = P.start[b]; k < P.start[b + 1u]; ++k) {
								NkSnprintf(l, sizeof(l), "w %u %u %.9g\n", b, P.vertices[k], (float64)P.weight[k]);
								t.Append(l);
							}
						}
						NkFile fs(pe, NkFileMode::NK_FileMode_Write_Binary);
						if (fs.IsOpen()) {
							fs.Write(t.Data(), t.Length());
							fs.Close();
						}
					}
				}
			}
			// G est en decimetres : une pente par metre vaut pente / 10 par decimetre
			if (!ancien)
				NkCsLisserPoids(P, G, repos.t, tours, kNkCsRigPas, 0.1 * pente, Pl);
			// (06/12) LE TRAPEZE SUIT LA CLAVICULE (verdict de Rodolf, ses photos : l'epaule monte vers
			// l'oreille ; C1 rouge partout). Les 40 sommets du dessus de l'epaule portaient ~31 % de ceinture
			// (clavicle.L 18 %, shoulder01.L 13 %) contre ~48 % de cou et de dos (neck01 25 %, spine01 17 %, neck02 6
			// %) : la ceinture montait sans eux. Pour un sommet deja pondere par une clavicule, trapeze x r du poids du
			// cou et du dos passe a cette clavicule (la plus lourde des deux), r = min(1, part de la clavicule / 0,25)
			// lue AVANT tout transfert : rien ne change loin d'elle. Au repos tout os est a l'identite : le repos ne
			// change pas. Poids lisses seulement (NK_CS_RIG_ANCIEN=1 garde les poids bruts). NK_CS_RIG_TRAPEZE=<k> (0 :
			// la mutation de retour, aucun poids touche) remplace kNkCsRigTrapeze.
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
					for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k) {
						wTot[Pl.vertices[k]] += (float64)Pl.weight[k];
						for (int32 c = 0; c < 2; ++c)
							if ((int32)b == iClavC[c])
								kClav[c][Pl.vertices[k]] = (int32)k;
					}
				for (uint32 i = 0; i < nv; ++i) {
					const int32 kL = kClav[0][i], kR = kClav[1][i];
					rTrap[i] = 0.0;
					if ((kL < 0 && kR < 0) || wTot[i] <= 0.0)
						continue;
					const int32 kc = (kR < 0 || (kL >= 0 && Pl.weight[(uint32)kL] >= Pl.weight[(uint32)kR])) ? kL : kR;
					const float64 part = (float64)Pl.weight[(uint32)kc] / wTot[i];
					rTrap[i] = part >= 0.25 ? 1.0 : part / 0.25;
					kClav[0][i] = kc; // la clavicule qui recoit
				}
				uint32 nTrap = 0u;
				float64 transfere = 0.0;
				for (int32 d = 0; d < 3; ++d) {
					if (iDonneurs[d] < 0)
						continue;
					const uint32 b = (uint32)iDonneurs[d];
					for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k) {
						const uint32 v = Pl.vertices[k];
						if (rTrap[v] <= 0.0)
							continue;
						const uint32 kc = (uint32)kClav[0][v];
						const float64 dw = trapeze * rTrap[v] * (float64)Pl.weight[k];
						Pl.weight[k] = (float32)((float64)Pl.weight[k] - dw);
						Pl.weight[kc] = (float32)((float64)Pl.weight[kc] + dw);
						transfere += dw;
						++nTrap;
					}
				}
				NkPrintfOutput("RIGTRAPEZE trapeze=%.4f entrees=%u poids_transfere=%.6f\n", trapeze, nTrap, transfere);
			}
			// (06/12) les poids de l'epaule par diffusion de chaleur (NkCsRig.h, kNkCsRigChaleur) ;
			// NK_CS_RIG_CHALEUR=<c> (0 : la mutation de retour, aucun poids touche)
			float64 chaleur = kNkCsRigChaleur;
			if (const char *cz = env::GetEnvVar("NK_CS_RIG_CHALEUR"))
				chaleur = NkCsLireReel(cz);
			if (!ancien && chaleur > 0.0)
				PoidsChaleurEpaule(S, J, repos, chaleur, Pl);
			// (23/12, lot -16g, R5) NK_CS_RIG_POIDS_LISSE=<iterations> : la part du bras gauche A (sous-arbre de
			// upperarm01.L) est lissee (Jacobi, moyenne des voisins) sur les sommets MIXTES (0 < A < 1) a moins de
			// NK_CS_RIG_POIDS_LISSE_R (0,15 m) de la tete humerale au repos, les autres tenus fixes ; les poids du bras
			// sont multiplies par A'/A, les autres par (1 - A')/(1 - A) (la somme gardee). -1 : la contre-epreuve (une
			// passe a rebours, A' = 2 A - moyenne, la transition plus raide). Absent : aucun poids touche.
			if (const char *pl = env::GetEnvVar("NK_CS_RIG_POIDS_LISSE")) {
				const int32 nIt = pl[0] ? (int32)NkCsLireReel(pl) : 0;
				float64 rLisse = 0.15;
				if (const char *e = env::GetEnvVar("NK_CS_RIG_POIDS_LISSE_R"))
					if (e[0])
						rLisse = NkCsLireReel(e);
				const int32 iU = TrouverOs(S, "upperarm01.L");
				if (!ancien && nIt != 0 && iU >= 0 && S.bones[(uint32)iU].headIndex >= 0) {
					const math::NkVec3f &tu = J[(uint32)S.bones[(uint32)iU].headIndex];
					const V3 gh = Fv(0.1 * tu.x, 0.1 * tu.y, 0.1 * tu.z);
					NkVector<uint8> brasG;
					brasG.Resize(nos);
					for (uint32 b = 0; b < nos; ++b) {
						brasG[b] = 0u;
						for (int32 a = (int32)b; a >= 0; a = S.bones[(uint32)a].parentIndex)
							if (a == iU) {
								brasG[b] = 1u;
								break;
							}
					}
					NkVector<float64> partA, totA, lisse, somme, nombre;
					NkVector<uint8> zone;
					partA.Resize(nv);
					totA.Resize(nv);
					lisse.Resize(nv);
					somme.Resize(nv);
					nombre.Resize(nv);
					zone.Resize(nv);
					for (uint32 i = 0; i < nv; ++i) {
						partA[i] = 0.0;
						totA[i] = 0.0;
					}
					for (uint32 b = 0; b < nos; ++b)
						for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k) {
							totA[Pl.vertices[k]] += (float64)Pl.weight[k];
							if (brasG[b])
								partA[Pl.vertices[k]] += (float64)Pl.weight[k];
						}
					uint32 nZone = 0u;
					for (uint32 i = 0; i < nv; ++i) {
						partA[i] = totA[i] > 0.0 ? partA[i] / totA[i] : 0.0;
						lisse[i] = partA[i];
						zone[i] = (totA[i] > 0.0 && partA[i] > 1e-6 && partA[i] < 1.0 - 1e-6 &&
								   Len2(Sub(repos.p[i], gh)) < rLisse * rLisse)
									  ? 1u
									  : 0u;
						nZone += zone[i];
					}
					const int32 nPasses = nIt > 0 ? nIt : 1;
					for (int32 it = 0; it < nPasses; ++it) {
						for (uint32 i = 0; i < nv; ++i) {
							somme[i] = 0.0;
							nombre[i] = 0.0;
						}
						for (uint32 t = 0; t < repos.NbTri(); ++t)
							for (uint32 k = 0; k < 3u; ++k) {
								const uint32 u = repos.t[3u * t + k];
								const uint32 w = repos.t[3u * t + (k + 1u) % 3u];
								somme[u] += lisse[w];
								nombre[u] += 1.0;
								somme[w] += lisse[u];
								nombre[w] += 1.0;
							}
						for (uint32 i = 0; i < nv; ++i)
							if (zone[i] && nombre[i] > 0.0) {
								const float64 moy = somme[i] / nombre[i];
								float64 a = nIt > 0 ? moy : 2.0 * lisse[i] - moy;
								a = a < 1e-6 ? 1e-6 : (a > 1.0 - 1e-6 ? 1.0 - 1e-6 : a);
								somme[i] = a;
							} else
								somme[i] = lisse[i];
						for (uint32 i = 0; i < nv; ++i)
							lisse[i] = somme[i];
					}
					float64 ecartMax = 0.0;
					for (uint32 b = 0; b < nos; ++b)
						for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k) {
							const uint32 v = Pl.vertices[k];
							if (!zone[v])
								continue;
							const float64 f = brasG[b] ? lisse[v] / partA[v] : (1.0 - lisse[v]) / (1.0 - partA[v]);
							Pl.weight[k] = (float32)((float64)Pl.weight[k] * f);
						}
					for (uint32 i = 0; i < nv; ++i)
						if (zone[i]) {
							const float64 d = lisse[i] - partA[i];
							ecartMax = (d > ecartMax ? d : (-d > ecartMax ? -d : ecartMax));
						}
					NkPrintfOutput("RIGPOIDSLISSE iterations=%d rayon=%.3f sommets=%u ecart_max=%.4f\n", nIt, rLisse,
								   nZone, ecartMax);
				}
			}
			// (23/12, lot -16i) NK_CS_RIG_TRAPEZE_SUIT=<k> : LE DESSUS DU TRAPEZE SUIT LA CLAVICULE
			// (criteres_cou_epaule.json ; Rodolf : « entre l'epaule et le cou ya pas encore de suivi reel » ; la ligne
			// y etait ponderee au cou et au dos, neck01 0,26-0,49, spine01 0,18-0,25, clavicle.L 0,17-0,21). La part k
			// phi(s) psi(y) des poids de neck01, neck02, spine01, spine02 passe a clavicle.L ; s : 0 a la
			// sterno-claviculaire, 1 a l'acromion (bout de la clavicule), phi lisse de 0 (s 0,35 : le cou reste) a 1 (s
			// 1) ; psi lisse de 0 (3 cm sous la ligne de la clavicule) a 1 (sur elle) ; |z - z acromion| < 8 cm, x <= x
			// acromion + 1 cm. Au repos rien ne bouge.
			if (const char *ts = env::GetEnvVar("NK_CS_RIG_TRAPEZE_SUIT")) {
				const float64 kSuit = ts[0] ? NkCsLireReel(ts) : 0.0;
				const int32 iCl = TrouverOs(S, "clavicle.L");
				if (!ancien && kSuit != 0.0 && iCl >= 0 && S.bones[(uint32)iCl].headIndex >= 0 &&
					S.bones[(uint32)iCl].queueIndex >= 0) {
					const math::NkVec3f &jsc = J[(uint32)S.bones[(uint32)iCl].headIndex];
					const math::NkVec3f &jac = J[(uint32)S.bones[(uint32)iCl].queueIndex];
					const V3 sc = Fv(0.1 * jsc.x, 0.1 * jsc.y, 0.1 * jsc.z);
					const V3 acr = Fv(0.1 * jac.x, 0.1 * jac.y, 0.1 * jac.z);
					const int32 iDon[4] = {TrouverOs(S, "neck01"), TrouverOs(S, "neck02"), TrouverOs(S, "spine01"),
										   TrouverOs(S, "spine02")};
					// (19 h 10) la ligne portait aussi upperarm01.L (0,07-0,15) et shoulder01.L (0,08-0,17) : le bras
					// qui tourne et l'omoplate qui bascule vers le haut tirent vers le BAS un point en dedans et
					// au-dessus de la tete humerale (clavicule figee : -2,5 cm). NK_CS_RIG_TRAPEZE_BRAS=<kb> : leur
					// part kb psi(y) fade(s) passe aussi a clavicle.L (fade : 1 jusqu'a s 0,9, 0 a s 1,1 : le deltoide
					// garde ses os) ; NK_CS_RIG_TRAPEZE_COU=1 : un sommet du cou (neck01 + neck02 + head > 0,5) ne
					// change pas ; NK_CS_RIG_TRAPEZE_S0=<s0> : le debut de la rampe (0,35)
					float64 kBras = 0.0, s0 = 0.35;
					if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_BRAS"))
						if (e[0])
							kBras = NkCsLireReel(e);
					if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_S0"))
						if (e[0])
							s0 = NkCsLireReel(e);
					const char *tcEnv = env::GetEnvVar("NK_CS_RIG_TRAPEZE_COU");
					const bool garderCou = tcEnv && tcEnv[0] == '1';
					const int32 iTire[3] = {TrouverOs(S, "upperarm01.L"), TrouverOs(S, "upperarm02.L"),
											TrouverOs(S, "shoulder01.L")};
					const int32 iCou[3] = {TrouverOs(S, "neck01"), TrouverOs(S, "neck02"), TrouverOs(S, "head")};
					NkVector<float64> fSuit, fBras, partCou, totCou;
					NkVector<int32> kCl;
					fSuit.Resize(nv);
					fBras.Resize(nv);
					partCou.Resize(nv);
					totCou.Resize(nv);
					kCl.Resize(nv);
					for (uint32 i = 0; i < nv; ++i) {
						kCl[i] = -1;
						fSuit[i] = 0.0;
						fBras[i] = 0.0;
						partCou[i] = 0.0;
						totCou[i] = 0.0;
					}
					for (uint32 k = Pl.start[(uint32)iCl]; k < Pl.start[(uint32)iCl + 1u]; ++k)
						kCl[Pl.vertices[k]] = (int32)k;
					for (uint32 b = 0; b < nos; ++b)
						for (uint32 k = Pl.start[b]; k < Pl.start[b + 1u]; ++k) {
							totCou[Pl.vertices[k]] += (float64)Pl.weight[k];
							if ((int32)b == iCou[0] || (int32)b == iCou[1] || (int32)b == iCou[2])
								partCou[Pl.vertices[k]] += (float64)Pl.weight[k];
						}
					const float64 dx = acr.x - sc.x;
					uint32 nSuit = 0u;
					for (uint32 i = 0; i < nv && dx > 1e-6; ++i) {
						const V3 &r = repos.p[i];
						if (r.x > acr.x + 0.01 || r.z < acr.z - 0.08 || r.z > acr.z + 0.08)
							continue;
						const float64 s = (r.x - sc.x) / dx;
						// ancien, garde (raison : NK_CS_RIG_TRAPEZE_S0, 0,35 par defaut, rend ce calcul) :
						// if (s <= 0.35) continue; ... float64 u = (s - 0.35) / 0.65;
						if (s <= s0)
							continue;
						if (garderCou && totCou[i] > 0.0 && partCou[i] > 0.5 * totCou[i])
							continue;
						const float64 yLigne = sc.y + (s < 1.0 ? s : 1.0) * (acr.y - sc.y);
						float64 u = (s - s0) / (1.0 - s0);
						u = u > 1.0 ? 1.0 : u;
						float64 w = (r.y - (yLigne - 0.03)) / 0.03;
						if (w <= 0.0)
							continue;
						w = w > 1.0 ? 1.0 : w;
						const float64 psi = w * w * (3.0 - 2.0 * w);
						fSuit[i] = kSuit * u * u * (3.0 - 2.0 * u) * psi;
						float64 fd = (1.1 - s) / 0.2;
						fd = fd > 1.0 ? 1.0 : (fd < 0.0 ? 0.0 : fd);
						fBras[i] = kBras * fd * fd * (3.0 - 2.0 * fd) * psi;
						++nSuit;
					}
					for (int32 d = 0; d < 3; ++d) {
						if (iTire[d] < 0 || kBras == 0.0)
							continue;
						for (uint32 k = Pl.start[(uint32)iTire[d]]; k < Pl.start[(uint32)iTire[d] + 1u]; ++k) {
							const uint32 v = Pl.vertices[k];
							if (fBras[v] == 0.0 || kCl[v] < 0)
								continue;
							const float64 dw = fBras[v] * (float64)Pl.weight[k];
							Pl.weight[k] = (float32)((float64)Pl.weight[k] - dw);
							Pl.weight[(uint32)kCl[v]] = (float32)((float64)Pl.weight[(uint32)kCl[v]] + dw);
						}
					}
					// un sommet sans entree clavicle.L ne peut pas en recevoir (stockage par os) : il garde ses poids
					float64 transfere = 0.0;
					for (int32 d = 0; d < 4; ++d) {
						if (iDon[d] < 0)
							continue;
						for (uint32 k = Pl.start[(uint32)iDon[d]]; k < Pl.start[(uint32)iDon[d] + 1u]; ++k) {
							const uint32 v = Pl.vertices[k];
							if (fSuit[v] == 0.0 || kCl[v] < 0)
								continue;
							const float64 dw = fSuit[v] * (float64)Pl.weight[k];
							Pl.weight[k] = (float32)((float64)Pl.weight[k] - dw);
							Pl.weight[(uint32)kCl[v]] = (float32)((float64)Pl.weight[(uint32)kCl[v]] + dw);
							transfere += dw;
						}
					}
					NkPrintfOutput("RIGTRAPEZESUIT k=%.3f sommets=%u poids_transfere=%.4f\n", kSuit, nSuit, transfere);
				}
			}
			const avatar::NkMhWeight &W = ancien ? P : Pl;
			// (06/12) NK_CS_RIG_POIDS=1 (avec NK_CS_RIG_POSES=<prefixe>) : les poids retenus dans
			// <prefixe>.poids.txt (« o <os> <nom> » puis « w <os> <sommet> <poids> »), pour la carte des poids
			if (const char *pp = env::GetEnvVar("NK_CS_RIG_POIDS")) {
				const char *prefixe = env::GetEnvVar("NK_CS_RIG_POSES");
				if (pp[0] == '1' && prefixe && prefixe[0]) {
					char chemin[700];
					NkSnprintf(chemin, sizeof(chemin), "%s.poids.txt", prefixe);
					NkString t;
					char l[200];
					for (uint32 b = 0; b < nos; ++b) {
						NkSnprintf(l, sizeof(l), "o %u %s\n", b, S.bones[b].name.Data());
						t.Append(l);
						for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
							NkSnprintf(l, sizeof(l), "w %u %u %.7f\n", b, W.vertices[k], (float64)W.weight[k]);
							t.Append(l);
						}
					}
					NkFile fs(chemin, NkFileMode::NK_FileMode_Write_Binary);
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
				for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k)
					wsum[W.vertices[k]] += (float64)W.weight[k];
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
			NkPrintfOutput(
				"RIG repos os=%u sommets_corps_sans_poids=%u triangles=%u auto_intersections=%u volume_l=%.3f%s "
				"poids=%s\n",
				nos, sansPoids, repos.NbTri(), ai0, 1000.0 * vol0, echanger ? " ABIME=poids" : "",
				ancien ? "bruts(NK_CS_RIG_ANCIEN)" : "lisses");
			// (06/12) NK_CS_RIG_MODE = lineaire | dqs | mixte (criteres_rig.json, trois voies mesurees)
			// (23/12, lot -16i) NK_CS_RIG_DEFAUT_B9=1 : l'ancien defaut (b9 : lineaire, omoplate 0, sans forme du
			// volume), pour les comparaisons ; r3d est le defaut depuis le 23/12 (adopte par Rodolf sur la planche
			// avant160). Les variables NK_CS_RIG_* lues ensuite le remplacent comme avant.
			const char *b9Env = env::GetEnvVar("NK_CS_RIG_DEFAUT_B9");
			const bool defautB9 = b9Env && b9Env[0] == '1';
			int32 modeSkin = defautB9 ? 0 : kNkCsRigMode;
			if (const char *me = env::GetEnvVar("NK_CS_RIG_MODE")) {
				if (me[0] == 'l')
					modeSkin = 0;
				else if (me[0] == 'd')
					modeSkin = 1;
				else if (me[0] == 'm')
					modeSkin = 2;
				else if (me[0] == 't') // (23/12) la voie « torsion » (PartDqsTorsion)
					modeSkin = 3;
				else if (me[0] == 'e') // (23/12, lot -16e) la voie « epaule » (PartDqsEpaule)
					modeSkin = 4;
			}
			// (lot -16e) NK_CS_RIG_EPAULE_DQS=<part> : la part du DQS sur les os de l'epaule (voie « epaule », defaut
			// 1) ancien, garde (raison : r3d adopte par Rodolf le 23/12 sur la planche avant160) : float64 partEpaule
			// = 1.0;
			float64 partEpaule = defautB9 ? 1.0 : kNkCsRigEpauleDqs;
			if (const char *pe = env::GetEnvVar("NK_CS_RIG_EPAULE_DQS"))
				if (pe[0])
					partEpaule = NkCsLireReel(pe);
			NkVector<float64> partOs;
			partOs.Resize(nos);
			int32 ensembleTorsion = 0;
			if (const char *et = env::GetEnvVar("NK_CS_RIG_TORSION_OS"))
				ensembleTorsion = et[0] == '2' ? 2 : (et[0] == '1' ? 1 : 0);
			// ancien, garde (raison : la voie « epaule », lot -16e, s'ajoute ; les autres voies restent les memes) :
			// for (uint32 b = 0; b < nos; ++b)
			// 	partOs[b] = modeSkin == 3 ? PartDqsTorsion(S.os[b].nom, ensembleTorsion) : PartDqsMixte(S.os[b].nom);
			for (uint32 b = 0; b < nos; ++b)
				partOs[b] = modeSkin == 4	? PartDqsEpaule(S.bones[b].name, partEpaule)
							: modeSkin == 3 ? PartDqsTorsion(S.bones[b].name, ensembleTorsion)
											: PartDqsMixte(S.bones[b].name);
			// (06/12) NK_CS_RIG_COS0=1 : l'ancien compte des retournees (cosinus < 0, non
			// deterministe a 90 deg exacts), pour la contre-epreuve seulement
			bool ancienCompte = false;
			if (const char *c0 = env::GetEnvVar("NK_CS_RIG_COS0"))
				ancienCompte = c0[0] == '1';
			NkPrintfOutput(
				"RIGMODE skinning=%s retournees=%s\n",
				modeSkin == 1
					? "dqs"
					: (modeSkin == 2 ? "mixte" : (modeSkin == 3 ? "torsion" : (modeSkin == 4 ? "epaule" : "lineaire"))),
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
			// (06/12) NK_CS_RIG_JEU=bras : le jeu du bras leve (kPosesBras) au lieu des six poses ;
			// NK_CS_RIG_DELTA_DEG=<d> : ajoute d degres a chaque pose (banc du compte deterministe : un d de 1e-6 ne
			// doit changer aucun compte) ; NK_CS_RIG_RYTHME=<k> : le rythme scapulo-humeral (kNkCsRigRythme) ;
			// NK_CS_RIG_DQS_SANS_T=1 : la mutation du banc de justesse du DQS (la translation duale oubliee).
			bool jeuBras = false;
			// (23/12) NK_CS_RIG_JEU=zones2 : kPosesZones2
			bool jeuZones2 = false;
			if (const char *je = env::GetEnvVar("NK_CS_RIG_JEU")) {
				jeuBras = je[0] == 'b';
				jeuZones2 = je[0] == 'z';
			}
			float64 deltaDeg = 0.0;
			if (const char *dd = env::GetEnvVar("NK_CS_RIG_DELTA_DEG"))
				deltaDeg = NkCsLireReel(dd);
			float64 rythme = kNkCsRigRythme;
			if (const char *ry = env::GetEnvVar("NK_CS_RIG_RYTHME"))
				rythme = NkCsLireReel(ry);
			// (23/12, lot -16d) NK_CS_RIG_OMOPLATE : le bras DEVANT, la ceinture tourne vers le haut (axe
			// antero-posterieur) au lieu de basculer avec le bras (kNkCsRigOmoplate, criteres_omoplate.json) ; -1 : la
			// contre-epreuve
			int32 omoplate = defautB9 ? 0 : kNkCsRigOmoplate;
			// ancien, garde (raison : le mode 2 du lot -16f s'ajoute ; 1 et -1 restent les memes) :
			// if (const char *e = env::GetEnvVar("NK_CS_RIG_OMOPLATE"))
			// 	omoplate = e[0] == '1' ? 1 : ((e[0] == '-' && e[1] == '1') ? -1 : 0);
			// (23/12, lot -16f, R2) 2 : la ceinture tourne vers le haut, le bras finit comme la base (direction et
			// torsion) ; -2 : la contre-epreuve (vers le bas)
			if (const char *e = env::GetEnvVar("NK_CS_RIG_OMOPLATE")) {
				const bool neg = e[0] == '-';
				const char ch = neg ? e[1] : e[0];
				// (17 h 40) 3 : la ceinture et l'humerus d'o1, l'avant-bras et la main de la base (R2bis)
				const int32 mo = ch == '1' ? 1 : (ch == '2' ? 2 : (ch == '3' ? 3 : 0));
				omoplate = neg ? -mo : mo;
			}
			// (lot -16f, R1) NK_CS_RIG_AISSELLE_POST=<f> : l'aide de l'aisselle posterieure (kNkCsRigAissellePost) ;
			// (lot -16f, R3) NK_CS_RIG_EPAULE_VOL=<a> : la forme correctrice du volume du dessus de l'epaule
			// (kNkCsRigEpauleVol) ; criteres_oe1_correctifs.json
			float64 aissellePost = kNkCsRigAissellePost;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_AISSELLE_POST"))
				if (e[0])
					aissellePost = NkCsLireReel(e);
			float64 epauleVol = defautB9 ? 0.0 : kNkCsRigEpauleVol;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_EPAULE_VOL"))
				if (e[0])
					epauleVol = NkCsLireReel(e);
			// (17 h 40) NK_CS_RIG_AISSELLE_POST_DEVANT=1 : l'aide du dos seulement bras devant (R1bis) ;
			// NK_CS_RIG_EPAULE_VOL_R=<m> : le rayon de la forme du volume (R3bis ; 0,12 rend R3)
			const char *apDevEnv = env::GetEnvVar("NK_CS_RIG_AISSELLE_POST_DEVANT");
			const bool aissellePostDevant = apDevEnv && apDevEnv[0] == '1';
			// ancien, garde (raison : r3d adopte par Rodolf le 23/12 sur la planche avant160) : float64 epauleVolR =
			// 0.12;
			float64 epauleVolR = defautB9 ? 0.12 : kNkCsRigEpauleVolR;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_EPAULE_VOL_R"))
				if (e[0])
					epauleVolR = NkCsLireReel(e);
			// (18 h 20, lot -16g) R4 : NK_CS_RIG_AISSELLE_AV=1 : l'aide aussi devant l'aisselle (sans la condition
			// « derriere ») ; NK_CS_RIG_AISSELLE_POST_R=<m> : son rayon (0,15 rend R1). R3ter :
			// NK_CS_RIG_EPAULE_VOL_DEVANT=1 : la forme du volume bras devant seulement
			const char *apAvEnv = env::GetEnvVar("NK_CS_RIG_AISSELLE_AV");
			const bool aisselleAv = apAvEnv && apAvEnv[0] == '1';
			float64 aissellePostR = 0.15;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_AISSELLE_POST_R"))
				if (e[0])
					aissellePostR = NkCsLireReel(e);
			const char *evDevEnv = env::GetEnvVar("NK_CS_RIG_EPAULE_VOL_DEVANT");
			// ancien, garde (raison : r3d adopte par Rodolf le 23/12) : const bool epauleVolDevant = evDevEnv &&
			// evDevEnv[0] == '1'; (23/12, lot -16i) le defaut kNkCsRigEpauleVolDevant ; NK_CS_RIG_EPAULE_VOL_DEVANT=0
			// rend toutes les poses
			const bool epauleVolDevant =
				evDevEnv && evDevEnv[0] ? evDevEnv[0] == '1' : (!defautB9 && kNkCsRigEpauleVolDevant == 1);
			// ancien, garde (raison : les leviers de 18 h 20 s'ajoutent a la ligne) :
			// NkPrintfOutput("RIGCORRECTIFS aisselle_post=%.3f devant=%d epaule_vol=%.3f rayon=%.3f\n", aissellePost,
			// 			   aissellePostDevant ? 1 : 0, epauleVol, epauleVolR);
			if (aissellePost != 0.0 || epauleVol != 0.0)
				NkPrintfOutput(
					"RIGCORRECTIFS aisselle_post=%.3f devant=%d av=%d rayon_aide=%.3f epaule_vol=%.3f rayon=%.3f "
					"vol_devant=%d\n",
					aissellePost, aissellePostDevant ? 1 : 0, aisselleAv ? 1 : 0, aissellePostR, epauleVol, epauleVolR,
					epauleVolDevant ? 1 : 0);
			// (16 h 58) NK_CS_RIG_OMOPLATE_F=<f> : la part vers le haut de l'axe (1 : tout vers le haut ; 0,5 : moitie
			// vers le haut, moitie l'ancienne bascule) ; sans effet si OMOPLATE vaut 0
			float64 omoplateF = 1.0;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_OMOPLATE_F"))
				if (e[0])
					omoplateF = NkCsLireReel(e);
			if (omoplate != 0)
				NkPrintfOutput("RIGOMOPLATE %d f=%.3f\n", (int)omoplate, omoplateF);
			// (23/12, lot -16i) NK_CS_RIG_CLAVICULE=1 : la clavicule des sources (McClure et al. 2001, JSES 10:269 ;
			// Ludewig et al. 2009, JBJS Am 91:378 ; criteres_cou_epaule.json) : elevation clavElev x (theta - seuil)
			// autour de l'axe antero-posterieur et retraction clavRetr x (theta - seuil) autour de la verticale, a la
			// sterno-claviculaire ; l'omoplate prend le reste (st - elevation) ; NK_CS_RIG_CLAVICULE_FIGEE=1 : la
			// contre-epreuve (clavicule a 0)
			const char *clEnv = env::GetEnvVar("NK_CS_RIG_CLAVICULE");
			const bool clavicule = clEnv && clEnv[0] == '1';
			const char *cfEnv = env::GetEnvVar("NK_CS_RIG_CLAVICULE_FIGEE");
			const bool clavFigee = cfEnv && cfEnv[0] == '1';
			float64 clavElev = 0.08, clavRetr = 0.15;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CLAV_ELEV"))
				if (e[0])
					clavElev = NkCsLireReel(e);
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CLAV_RETR"))
				if (e[0])
					clavRetr = NkCsLireReel(e);
			if (clavicule)
				NkPrintfOutput("RIGCLAVICULE elev=%.3f retr=%.3f figee=%d\n", clavElev, clavRetr, clavFigee ? 1 : 0);
			bool dqsSansT = false;
			if (const char *st = env::GetEnvVar("NK_CS_RIG_DQS_SANS_T"))
				dqsSansT = st[0] == '1';
			const int32 iClav = TrouverOs(S, "clavicle.L");
			const int32 iEpa = TrouverOs(S, "shoulder01.L");
			// (06/12) le chemin du bras leve (kNkCsRigChemin, NK_CS_RIG_CHEMIN=0 : rotation minimale)
			// et l'articulation de torsion du bras (kNkCsRigTorsionHaut, NK_CS_RIG_TORSION_HAUT=1 : sans elle)
			float64 cheminRig = kNkCsRigChemin;
			if (const char *ch = env::GetEnvVar("NK_CS_RIG_CHEMIN"))
				cheminRig = NkCsLireReel(ch);
			float64 torsionHaut = kNkCsRigTorsionHaut;
			if (const char *tr = env::GetEnvVar("NK_CS_RIG_TORSION_HAUT"))
				torsionHaut = NkCsLireReel(tr);
			const int32 iHum2 = TrouverOs(S, "upperarm02.L");
			// (06/12) le coude tendu dans le jeu du bras (kNkCsRigCoude ; NK_CS_RIG_COUDE=0 : le coude
			// du repos, la mutation de retour)
			int32 coudeRig = kNkCsRigCoude;
			if (const char *cd = env::GetEnvVar("NK_CS_RIG_COUDE"))
				coudeRig = cd[0] == '1' ? 1 : 0;
			const int32 iPoignet = TrouverOs(S, "wrist.L");
			// (06/12) L'ARTICULATION D'AIDE DE L'EPAULE (planche du bras leve : le dessus de l'epaule
			// s'ecrase, epaisseur 0,79 a 160 deg). Dans la zone de transition, un sommet melange la ceinture (parent)
			// et l'humerus : sous une rotation gleno-humerale de 80 deg, la moyenne lineaire de deux poses tire le
			// point vers la corde (rayon x cos 40 deg = 0,77). L'aide, enfant du parent de upperarm01, tourne de la
			// MOITIE de la rotation locale de l'humerus autour de la tete humerale ; elle recoit h = aide x 2 min(A, 1
			// - A) du poids (A : la part du sous-arbre du bras), pris pour moitie au bras et pour moitie au reste. A A
			// = 0,5 : tout le poids sur l'aide, le point tourne rigidement de la moitie, rayon garde.
			// NK_CS_RIG_AIDE=<k> (0 : sans aide, la mutation de retour) remplace kNkCsRigAide.
			float64 aide = kNkCsRigAide;
			if (const char *ai = env::GetEnvVar("NK_CS_RIG_AIDE"))
				aide = NkCsLireReel(ai);
			const int32 iBrasC[2] = {TrouverOs(S, "upperarm01.L"), TrouverOs(S, "upperarm01.R")};
			// (24/12, criteres_humerus_m16.json) l'aide suit aussi la moitie de la rotation de upperarm02
			// (la partie basse de l'humerus) quand c'est lui l'os pose. Raison mesuree : torsion_humerus_45 de zones2,
			// l'aide restait immobile et retenait la moitie de son poids dans le creux de l'aisselle (etirement
			// 1,55-1,65 ; 1,25 sans l'aide, emulateur m16/emul_humerus.py). NK_CS_RIG_AIDE_HUMERUS2=0 rend l'ancien
			// calcul (l'aide immobile). (addendum_hum1, essai suivant) la demi-rotation tirait le torse (neutre 1,50) ;
			// sans l'aide le skinning lineaire tient (1,21-1,26) : l'aide de CE cote se retire pour la pose. Modes : 1
			// (defaut) l'aide se retire ; 2 la demi-rotation (exe56, gardee pour la trace) ; 0 l'aide immobile (exe55).
			const int32 iHum2C[2] = {TrouverOs(S, "upperarm02.L"), TrouverOs(S, "upperarm02.R")};
			int32 aideHumerus2 = 1;
			if (const char *ah = env::GetEnvVar("NK_CS_RIG_AIDE_HUMERUS2"))
				aideHumerus2 = ah[0] == '0' ? 0 : (ah[0] == '2' ? 2 : 1);
			NkVector<uint8> brasDe; // 0 : hors des bras ; 1 : sous-arbre gauche ; 2 : droit
			brasDe.Resize(nos);
			for (uint32 b = 0; b < nos; ++b) {
				brasDe[b] = 0u;
				for (int32 a = (int32)b; a >= 0; a = S.bones[(uint32)a].parentIndex) {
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
			// (23/12) UN SOMMET QUI PORTE LES DEUX BRAS ne recoit pas d'aide (coteAide 3 puis 0) :
			// avant, coteAide etait le DERNIER bras vu et l'autre bras recevait le facteur « hors bras » ; au repos la
			// somme des parts valait jusqu'a 1,0857 au lieu de 1 (117 sommets chez homme_age apres lissage) : le corps
			// etait deforme a 0 degre (etirement 1,09-1,31 dans la pose zero_0 du jeu zones2 ;
			// criteres_zones2_m15.json). NK_CS_RIG_AIDE_DEUX_BRAS=1 : l'ancien calcul (la contre-epreuve).
			const char *deuxBrasEnv = env::GetEnvVar("NK_CS_RIG_AIDE_DEUX_BRAS");
			const bool aideDeuxBras = deuxBrasEnv && deuxBrasEnv[0] == '1';
			for (uint32 b = 0; b < nos; ++b)
				if (brasDe[b])
					for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
						const uint32 v = W.vertices[k];
						partBras[v] += (float64)W.weight[k];
						// ancien : coteAide[v] = brasDe[b];
						if (aideDeuxBras || coteAide[v] == 0u || coteAide[v] == brasDe[b])
							coteAide[v] = brasDe[b];
						else
							coteAide[v] = 3u;
					}
			for (uint32 i = 0; i < nv; ++i)
				if (coteAide[i] == 3u)
					coteAide[i] = 0u;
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
			// (24/12, addendum_hum1 de criteres_humerus_m16.json) l'echelle de l'aide de chaque cote POUR LA POSE en
			// cours : 1 (l'aide joue), 0 (elle se retire : upperarm02 est l'os pose de ce cote). Une echelle de 1 rend
			// les memes nombres au bit (h x 1 = h).
			float64 echelleAide[2] = {1.0, 1.0};
			auto facteurAide = [&](uint32 b, uint32 v) -> float64 {
				if (coteAide[v] == 0u)
					return 1.0;
				const float64 A = partBras[v];
				// ancien, garde (raison : l'echelle de la pose, addendum_hum1) : const float64 h = hAide[v];
				const float64 h = hAide[v] * echelleAide[coteAide[v] - 1u];
				if (brasDe[b] == coteAide[v])
					return A > 1e-12 ? (A - 0.5 * h) / A : 1.0;
				return 1.0 - A > 1e-12 ? (1.0 - A - 0.5 * h) / (1.0 - A) : 1.0;
			};
			Rigide Haide[2];
			NkPrintfOutput("RIGAIDE aide=%.4f sommets=%u\n", aide, nAide);
			NkPrintfOutput("RIGAIDEHUMERUS2 mode=%d\n", aideHumerus2);
			// (07/12) les formes correctrices de l'epaule et de l'aisselle (NkCsRig.h) ;
			// NK_CS_RIG_CORR_TORSE, NK_CS_RIG_CORR_BRAS, NK_CS_RIG_CORR_ANGLE les remplacent (0 et 0 : la mutation de
			// retour)
			float64 corrTorse = kNkCsRigCorrTorse;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_TORSE"))
				corrTorse = NkCsLireReel(e);
			float64 corrBras = kNkCsRigCorrBras;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_BRAS"))
				corrBras = NkCsLireReel(e);
			float64 corrAngle = kNkCsRigCorrAngle;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_ANGLE"))
				corrAngle = NkCsLireReel(e);
			// (23/12, lot -16) NK_CS_RIG_CORR_RR, NK_CS_RIG_CORR_Y : le seuil des ancres du torse (NkCsRig.h)
			float64 corrRr = kNkCsRigCorrRayonTorse;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_RR"))
				corrRr = NkCsLireReel(e);
			float64 corrY = kNkCsRigCorrSousTorse;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_Y"))
				corrY = NkCsLireReel(e);
			float64 corrS0 = kNkCsRigCorrFutDebut;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_S0"))
				corrS0 = NkCsLireReel(e);
			// (23/12, lot -16, voie 8) NK_CS_RIG_CORR_LISSE_M : le lissage du champ m (kNkCsRigCorrLisseM)
			int32 corrLisseM = kNkCsRigCorrLisseM;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_LISSE_M"))
				corrLisseM = (int32)NkCsLireReel(e);
			if (corrLisseM > 0)
				NkPrintfOutput("RIGCORRLISSEM passes=%d\n", corrLisseM);
			static CorrEpaule corrEp[2];
			for (int32 c = 0; c < 2; ++c) {
				corrEp[c].sommets.Resize(0u);
				if (corrTorse > 0.0 || corrBras > 0.0)
					PreparerCorrEpaule(S, J, repos, W, c, corrRr, corrY, corrS0, corrLisseM, corrEp[c]);
			}
			// (23/12, lot -16) NK_CS_RIG_CORR_ANGLE_T : l'angle ou la forme du torse vaut pleinement (defaut : celui
			// des deux)
			float64 corrAngleT = kNkCsRigCorrAngleTorse > 0.0 ? kNkCsRigCorrAngleTorse : corrAngle;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_ANGLE_T"))
				corrAngleT = NkCsLireReel(e);
			// (23/12, lot -16, voie 5) NK_CS_RIG_CORR_ROT=1 : le melange torse/bras par rotation (kNkCsRigCorrRotation)
			bool corrRot = kNkCsRigCorrRotation != 0;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CORR_ROT"))
				corrRot = e[0] == '1';
			if (corrRot)
				NkPrintfOutput("RIGCORRROT 1\n");
			if (corrRr != 1.8 || corrY != 0.07 || corrAngleT != corrAngle || corrS0 != 0.30)
				NkPrintfOutput("RIGCORRANCRES rayon_torse=%.4f sous_torse_m=%.4f angle_torse_deg=%.2f debut_fut=%.3f\n",
							   corrRr, corrY, corrAngleT, corrS0);
			NkPrintfOutput("RIGCORR torse=%.4f bras=%.4f angle_deg=%.2f sommets_g=%u sommets_d=%u\n", corrTorse,
						   corrBras, corrAngle, (uint32)corrEp[0].sommets.Size(), (uint32)corrEp[1].sommets.Size());
			// (23/12, lot -16) la forme du creux de l'aisselle (NkCsRig.h) ; NK_CS_RIG_AISSELLE=<gain>
			// (0 : coupee, la mutation de retour ; -1 : la contre-epreuve, la forme retournee),
			// NK_CS_RIG_AISSELLE_IT=<n>, NK_CS_RIG_AISSELLE_R=<m> (banc). Coupee, rien n'est prepare ni ecrit :
			// l'ancien calcul au bit.
			float64 aisselle = kNkCsRigAisselle;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_AISSELLE"))
				aisselle = NkCsLireReel(e);
			int32 aisselleIt = kNkCsRigAisselleIt;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_AISSELLE_IT"))
				aisselleIt = (int32)NkCsLireReel(e);
			float64 aisselleR = kNkCsRigAisselleR;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_AISSELLE_R"))
				aisselleR = NkCsLireReel(e);
			// (15 h 42, voie 7) NK_CS_RIG_AISSELLE_MODE=1 : le lissage de Taubin des sommets libres
			// (kNkCsRigAisselleMode)
			int32 aisselleMode = kNkCsRigAisselleMode;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_AISSELLE_MODE"))
				aisselleMode = (int32)NkCsLireReel(e);
			static CorrAisselle corrAis[2];
			for (int32 c = 0; c < 2; ++c) {
				corrAis[c].mobiles.Resize(0u);
				if (aisselle != 0.0)
					PreparerCorrAisselle(corrEp[c], repos, aisselleR, c, aisselleMode == 1, corrAis[c]);
			}
			if (aisselle != 0.0)
				NkPrintfOutput("RIGAISSELLE gain=%.4f passes=%d rayon_m=%.3f\n", aisselle, aisselleIt, aisselleR);
			// (23/12, lot -16b) la forme sculptee du creux (NkCsRig.h) ; NK_CS_RIG_CREUX=<gain> (0 : coupee, rien n'est
			// prepare ni ecrit, l'ancien calcul au bit ; -1 : la contre-epreuve), _IT, _R, _A, _B (banc)
			float64 creux = kNkCsRigCreux;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX"))
				creux = NkCsLireReel(e);
			int32 creuxIt = kNkCsRigCreuxIt;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX_IT"))
				creuxIt = (int32)NkCsLireReel(e);
			float64 creuxR = kNkCsRigCreuxR;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX_R"))
				creuxR = NkCsLireReel(e);
			float64 creuxA = kNkCsRigCreuxA;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX_A"))
				creuxA = NkCsLireReel(e);
			float64 creuxB = kNkCsRigCreuxB;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX_B"))
				creuxB = NkCsLireReel(e);
			// (16 h 00, c2) NK_CS_RIG_CREUX_FILTRE=0 : la forme c1 (sans filtre ni amortissement)
			bool creuxFiltre = kNkCsRigCreuxFiltre != 0;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX_FILTRE"))
				creuxFiltre = e[0] == '1';
			// (lot -16c) NK_CS_RIG_CREUX_GLISSE=1 : la peau du creux glisse dans le plan tangent (kNkCsRigCreuxGlisse)
			// (16 h 32) NK_CS_RIG_CREUX_GLISSE=2 : la glisse sur la surface posee (sommet d'accueil, retour sur son
			// plan) bool creuxGlisse = kNkCsRigCreuxGlisse != 0;  (16 h 32 : devient un mode 0, 1 ou 2 ; 1 rend
			// l'ancien calcul)
			int32 creuxGlisse = kNkCsRigCreuxGlisse;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_CREUX_GLISSE"))
				creuxGlisse = (e[0] == '1') ? 1 : ((e[0] == '2') ? 2 : 0);
			if (creuxGlisse != 0 && creux != 0.0)
				NkPrintfOutput("RIGCREUXGLISSE %d\n", (int)creuxGlisse);
			static CorrCreux corrCreux[2];
			for (int32 c = 0; c < 2; ++c) {
				corrCreux[c].mobiles.Resize(0u);
				if (creux != 0.0)
					PreparerCorrCreux(corrEp[c], repos, creuxR, c, creuxFiltre, corrCreux[c]);
			}
			// (lot -16c suite) avec le maillage fin, la forme du creux agit sur le maillage fin (preparee sur son
			// repos)
			static CorrCreux corrCreuxFin[2];
			for (int32 c = 0; c < 2; ++c) {
				corrCreuxFin[c].mobiles.Resize(0u);
				if (creux != 0.0 && raffine)
					PreparerCorrCreux(corrEp[c], raf.repos, creuxR, c, creuxFiltre, corrCreuxFin[c]);
			}
			if (creux != 0.0)
				NkPrintfOutput("RIGCREUX gain=%.4f passes=%d rayon_m=%.3f angles_deg=%.1f %.1f\n", creux, creuxIt,
							   creuxR, creuxA, creuxB);
			// (23/12, lot -16) NK_CS_RIG_JEU=aisselle : kPosesAisselle (les captures du creux, 0, 90 et 150 deg sur le
			// cote). Ancien choix, garde (raison : un troisieme jeu s'y ajoute) : const Pose *jeu = jeuBras ?
			// kPosesBras : (jeuZones2 ? kPosesZones2 : kPoses);
			const char *jeAis = env::GetEnvVar("NK_CS_RIG_JEU");
			const bool jeuAisselle = jeAis && jeAis[0] == 'a';
			// (24/12, lot -17) NK_CS_RIG_JEU=torsion : kPosesTorsion17. Ancien choix, garde (raison : un quatrieme jeu)
			// : const Pose *jeu = jeuAisselle ? kPosesAisselle : (jeuBras ? kPosesBras : (jeuZones2 ? kPosesZones2 :
			// kPoses)); const uint32 nJeu = jeuAisselle ? ... : (uint32)(sizeof(kPoses) / sizeof(kPoses[0]));
			const bool jeuTorsion = jeAis && jeAis[0] == 't';
			// (24/12, lot -17 (2)) NK_CS_RIG_JEU=ik : kPosesIK
			const bool jeuIK = jeAis && jeAis[0] == 'i';
			const Pose *jeu = jeuIK			? kPosesIK
							  : jeuTorsion	? kPosesTorsion17
							  : jeuAisselle ? kPosesAisselle
											: (jeuBras ? kPosesBras : (jeuZones2 ? kPosesZones2 : kPoses));
			const uint32 nJeu = jeuIK		  ? (uint32)(sizeof(kPosesIK) / sizeof(kPosesIK[0]))
								: jeuTorsion  ? (uint32)(sizeof(kPosesTorsion17) / sizeof(kPosesTorsion17[0]))
								: jeuAisselle ? (uint32)(sizeof(kPosesAisselle) / sizeof(kPosesAisselle[0]))
								: jeuBras	  ? (uint32)(sizeof(kPosesBras) / sizeof(kPosesBras[0]))
								: jeuZones2	  ? (uint32)(sizeof(kPosesZones2) / sizeof(kPosesZones2[0]))
											  : (uint32)(sizeof(kPoses) / sizeof(kPoses[0]));
			// (24/12, lot -17) NK_CS_RIG_TORSION_LIENS=1 : les liens de torsion (kLiensTorsion), eteints par defaut ;
			// NK_CS_RIG_TORSION_JAMBE_F et _COU_F : leurs fractions (0,5 et 0,5).
			// (24/12) NK_CS_RIG_TORSION_AVANTBRAS_F : la fraction du groupe 2, l'avant-bras (0,5).
			bool liensTorsion = false;
			// (24/12) NK_CS_RIG_TORSION_COLONNE_F : la fraction du groupe 3, la colonne (0,5).
			// ancien, garde (raison : trois groupes avant la colonne) : float64 fracTorsion[3] = {0.5, 0.5, 0.5};
			float64 fracTorsion[4] = {0.5, 0.5, 0.5, 0.5};
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_LIENS"))
				liensTorsion = e[0] == '1';
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_JAMBE_F"))
				if (e[0])
					fracTorsion[0] = NkCsLireReel(e);
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_COU_F"))
				if (e[0])
					fracTorsion[1] = NkCsLireReel(e);
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_AVANTBRAS_F"))
				if (e[0])
					fracTorsion[2] = NkCsLireReel(e);
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_COLONNE_F"))
				if (e[0])
					fracTorsion[3] = NkCsLireReel(e);
			// (24/12, criteres_courbe_m16.json) NK_CS_RIG_COLONNE_COURBE=1 (eteint par defaut) : une pose
			// de spine03 d'axe 0, 1 ou 2 se partage avec les lombaires par les liens du groupe 3, chacun autour de SA
			// tete (une courbe au lieu d'un pli a une jointure). Raison : diagnostic_flexion_m16.json (laterale
			// 1,50-1,67 au flanc). (25/12/2026, coordinateur : « OUI pour allumer NK_CS_RIG_COLONNE_COURBE et
			// NK_CS_RIG_TISSU par defaut ») LA COURBE ET LE TISSU SONT ALLUMES PAR DEFAUT ; =0 rend l'ancien
			// comportement au bit. L'ancien defaut, garde avec ses mesures (zones2, 10 corps ; banc87 apres la refonte
			// et banc du tissu) : les deux eteints, colonne_flexion_30 0/10 (volume -2,4 a -2,7 %), colonne_laterale_30
			// 2/10 (etirement 1,50-1,67), colonne_torsion_30 6/10 ; la courbe seule : 1/10 (volume -1,85 a -2,16 %),
			// 7/10 (1,508-1,526), 10/10 ; la courbe et le tissu : 10/10, 10/10, 10/10. ancien, garde (raison : eteint
			// par defaut jusqu'au 25/12) : bool colonneCourbe = false; if (const char *e =
			// env::GetEnvVar("NK_CS_RIG_COLONNE_COURBE")) 	colonneCourbe = e[0] == '1';
			bool colonneCourbe = true;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_COLONNE_COURBE"))
				if (e[0])
					colonneCourbe = e[0] != '0';
			// (25/12/2026, criteres_tissu.json) NK_CS_RIG_TISSU (allume par defaut depuis le 25/12, voir plus haut ; =0
			// l'eteint) : le tissu incompressible sur une pose de spine03 d'axe 0, 1 ou 2 (AppliquerTissu, juste apres
			// le skinning) ; rho = distance tete de spine03 - tete de spine05 du corps. Raison : la flexion avant
			// (volume) et la laterale (etirement) restent rouges avec la courbe seule. ancien, garde (raison : eteint
			// par defaut jusqu'au 25/12) : bool tissu = false; if (const char *e = env::GetEnvVar("NK_CS_RIG_TISSU"))
			// 	tissu = e[0] == '1';
			bool tissu = true;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TISSU"))
				if (e[0])
					tissu = e[0] != '0';
			const int32 iSpine03Tissu = TrouverOs(S, "spine03");
			const int32 iSpine05Tissu = TrouverOs(S, "spine05");
			float64 rhoTissu = 0.0;
			if (iSpine03Tissu >= 0 && iSpine05Tissu >= 0 && S.bones[(uint32)iSpine03Tissu].headIndex >= 0 &&
				S.bones[(uint32)iSpine05Tissu].headIndex >= 0) {
				const math::NkVec3f &t3 = J[(uint32)S.bones[(uint32)iSpine03Tissu].headIndex];
				const math::NkVec3f &t5 = J[(uint32)S.bones[(uint32)iSpine05Tissu].headIndex];
				const V3 d35 = Fv(0.1 * ((float64)t3.x - (float64)t5.x), 0.1 * ((float64)t3.y - (float64)t5.y),
								  0.1 * ((float64)t3.z - (float64)t5.z));
				rhoTissu = math::NkSqrt(Len2(d35));
			}
			if (tissu)
				NkPrintfOutput("RIGTISSU actif=1 rho=%.4f\n", rhoTissu);
			// (24/12, addendum_avb1) NK_CS_RIG_TORSION_AVANTBRAS_COUDE=0 : lowerarm01 n'est pas lie (le calcul d'exe54)
			bool lienCoude = true;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_AVANTBRAS_COUDE"))
				lienCoude = e[0] != '0';
			const uint32 nLiens = (uint32)(sizeof(kLiensTorsion) / sizeof(kLiensTorsion[0]));
			int32 lienOs[sizeof(kLiensTorsion) / sizeof(kLiensTorsion[0])];
			int32 lienSource[sizeof(kLiensTorsion) / sizeof(kLiensTorsion[0])];
			for (uint32 l = 0; l < nLiens; ++l) {
				lienOs[l] = TrouverOs(S, kLiensTorsion[l].os);
				lienSource[l] = TrouverOs(S, kLiensTorsion[l].source);
			}
			static NkVector<uint8> lienActif;
			static NkVector<Rigide> lienLocal;
			lienActif.Resize(nos);
			lienLocal.Resize(nos);
			NkPrintfOutput("RIGJEU %s delta_deg=%.9f rythme=%.4f dqs_sans_t=%d\n",
						   jeuTorsion
							   ? "torsion"
							   : (jeuAisselle ? "aisselle" : (jeuBras ? "bras" : (jeuZones2 ? "zones2" : "six_poses"))),
						   deltaDeg, rythme, dqsSansT ? 1 : 0);
			// (24/12) le reglage en vigueur (m4 par defaut, d31 sur NK_CS_RIG_REGLAGE=d31) et ce que chaque levier en
			// recoit
			{
				const char *rc = NkCsValeurRig("NK_CS_RIG_RYTHME_COTE");
				const char *mc = NkCsValeurRig("NK_CS_RIG_MASSE_CIBLE");
				const char *mp = NkCsValeurRig("NK_CS_RIG_MASSE_PORTE");
				const char *pr = NkCsValeurRig("NK_CS_RIG_PLI_RELACHE");
				const char *pc = NkCsValeurRig("NK_CS_RIG_PLI_RELACHE_COU");
				NkPrintfOutput(
					"RIGREGLAGE rythme_cote=%s masse_cible=%s masse_porte=%s pli_relache=%s pli_relache_cou=%s\n",
					rc ? rc : "-", mc ? mc : "-", mp ? mp : "-", pr ? pr : "-", pc ? pc : "-");
			}
			NkPrintfOutput("RIGTORSIONLIENS actifs=%d jambe_f=%.3f cou_f=%.3f avantbras_f=%.3f avantbras_coude=%d "
						   "colonne_f=%.3f colonne_courbe=%d\n",
						   liensTorsion ? 1 : 0, fracTorsion[0], fracTorsion[1], fracTorsion[2], lienCoude ? 1 : 0,
						   fracTorsion[3], colonneCourbe ? 1 : 0);
			// (24/12, lot -17 (2)) L'IK : NK_CS_RIG_IK=1 (eteint par defaut) sur le jeu ik ;
			// NK_CS_RIG_IK_POLE_INVERSE=1 : le pole renverse (la contre-epreuve : le coude, le genou plient a
			// l'envers). L'etat d'une pose IK vit entre ses passes (la passe 0 est la FK de reference ; les suivantes
			// rejouent la meme pose avec la direction de l'IK).
			bool ikActif = false, ikPoleInverse = false;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_IK"))
				ikActif = e[0] == '1';
			if (const char *e = env::GetEnvVar("NK_CS_RIG_IK_POLE_INVERSE"))
				ikPoleInverse = e[0] == '1';
			// (24/12 a 01 h 40, addendum_i1) NK_CS_RIG_IK_MAJ_DIRECTE=1 : l'ancienne mise a jour du bras (dt =
			// direction du coude resolu, 12 passes) ; absent : la correction dt <- R(coude FK -> coude resolu) . dt, 24
			// passes (la FK vise l'axe de upperarm01, le coude n'est pas sur cet axe)
			bool ikMajDirecte = false;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_IK_MAJ_DIRECTE"))
				ikMajDirecte = e[0] == '1';
			const int32 ikPassesMax = ikMajDirecte ? 12 : 24;
			// (24/12 a 01 h 45, addendum_i2) NK_CS_RIG_IK_POLE_DECLARE=1 : le pole declare partout (l'ancien calcul) ;
			// NK_CS_RIG_IK_RYTHME_MODE=1 : MUTATION de banc (contre-epreuve de I2) : en IK la ceinture suit le mode
			// (rythme nul)
			bool ikPoleDeclare = false, ikRythmeMode = false;
			if (const char *e = env::GetEnvVar("NK_CS_RIG_IK_POLE_DECLARE"))
				ikPoleDeclare = e[0] == '1';
			if (const char *e = env::GetEnvVar("NK_CS_RIG_IK_RYTHME_MODE"))
				ikRythmeMode = e[0] == '1';
			int32 ikPasse = 0;
			V3 ikCible = Fv(0.0, 0.0, 0.0), ikPole = Fv(0.0, 0.0, 0.0), ikPoleAnat = Fv(0.0, 0.0, 0.0),
			   ikDir = Fv(0.0, -1.0, 0.0);
			V3 ikDtFk = Fv(0.0, -1.0, 0.0); // le dt de la FK de reference (passe 0), point de depart de la correction
			float64 ikThetaFk = 0.0;
			const int32 iGenouIK = TrouverOs(S, "lowerleg01.L"), iPiedIK = TrouverOs(S, "foot.L");
			// ancien, garde (raison : la ligne s'allonge des leviers des addenda i1 et i2) :
			// NkPrintfOutput("RIGIKJEU actif=%d pole_inverse=%d\n", ikActif ? 1 : 0, ikPoleInverse ? 1 : 0);
			NkPrintfOutput("RIGIKJEU actif=%d pole_inverse=%d maj_directe=%d pole_declare=%d rythme_mode=%d\n",
						   ikActif ? 1 : 0, ikPoleInverse ? 1 : 0, ikMajDirecte ? 1 : 0, ikPoleDeclare ? 1 : 0,
						   ikRythmeMode ? 1 : 0);
			for (uint32 ip = 0; ip < nJeu; ++ip) {
				const Pose &ps = jeu[ip];
				const int32 cible = TrouverOs(S, ps.os);
				if (cible < 0 || S.bones[(uint32)cible].headIndex < 0 || S.bones[(uint32)cible].queueIndex < 0) {
					NkPrintfOutput("[valider-rig] ECHEC : os %s absent\n", ps.os);
					return 2;
				}
				const math::NkVec3f &th = J[(uint32)S.bones[(uint32)cible].headIndex];
				const math::NkVec3f &tq = J[(uint32)S.bones[(uint32)cible].queueIndex];
				const V3 tete = Fv(0.1 * th.x, 0.1 * th.y, 0.1 * th.z);
				const V3 queue = Fv(0.1 * tq.x, 0.1 * tq.y, 0.1 * tq.z);
				V3 axe = ps.axe == 1 ? Fv(0.0, 1.0, 0.0) : Fv(0.0, 0.0, 1.0);
				if (ps.axe == 0) {
					axe = Cross(Sub(queue, tete), Fv(0.0, 0.0, 1.0));
					const float64 l = math::NkSqrt(Len2(axe));
					axe = l > 1e-12 ? Mul(axe, 1.0 / l) : Fv(1.0, 0.0, 0.0);
				}
				// (23/12) axe 3 : le long de l'os (tete -> queue), la torsion (jeu zones2)
				if (ps.axe == 3) {
					axe = Sub(queue, tete);
					const float64 l = math::NkSqrt(Len2(axe));
					axe = l > 1e-12 ? Mul(axe, 1.0 / l) : Fv(0.0, 1.0, 0.0);
				}
				// (24/12, lot -17) axe 4 : l'axe de l'os PARENT (tete -> queue), par la tete de l'os pose : le pied
				// tourne autour de l'axe de la jambe (jeu torsion)
				if (ps.axe == 4) {
					const int32 par4 = S.bones[(uint32)cible].parentIndex;
					axe = Fv(0.0, 1.0, 0.0);
					if (par4 >= 0 && S.bones[(uint32)par4].headIndex >= 0 && S.bones[(uint32)par4].queueIndex >= 0) {
						const math::NkVec3f &ph = J[(uint32)S.bones[(uint32)par4].headIndex];
						const math::NkVec3f &pq = J[(uint32)S.bones[(uint32)par4].queueIndex];
						axe = Fv(0.1 * (pq.x - ph.x), 0.1 * (pq.y - ph.y), 0.1 * (pq.z - ph.z));
						const float64 l = math::NkSqrt(Len2(axe));
						axe = l > 1e-12 ? Mul(axe, 1.0 / l) : Fv(0.0, 1.0, 0.0);
					}
				}
				const float64 kRad = 3.14159265358979323846 / 180.0;
				Rigide local = Rotation(axe, (ps.deg + deltaDeg) * kRad, tete);
				// (06/12) le bras leve : la direction visee depuis le bras pendant ; au-dela de
				// max(30 deg, angle du repos), la CEINTURE (clavicle.L autour de la sterno-claviculaire, shoulder01.L
				// autour de l'acromion, moitie chacune) prend rythme x (angle - seuil), autour du meme axe que le bras
				// ; l'humerus prend le reste, si bien que le bras finit exactement dans la direction visee.
				Rigide localClav, localEpa;
				bool ceinture = false;
				bool clavSuit = false; // (lot -16i) la clavicule des sources a pris la ceinture
				// (06/12) la part de la torsion portee par upperarm02 (l'articulation de torsion)
				Rigide localHum2;
				bool torsion2 = false;
				float64 torsionDeg = 0.0;
				// (06/12) le coude tendu : l'avant-bras (lowerarm01.L) tourne autour du coude, de la
				// direction coude -> poignet du repos vers la direction tete humerale -> coude (rotation minimale)
				Rigide localCoude;
				bool coudeTendu = false;
				if (ps.bras != 0 && coudeRig == 1 && ia >= 0 && iPoignet >= 0 && S.bones[(uint32)ia].headIndex >= 0 &&
					S.bones[(uint32)iPoignet].headIndex >= 0) {
					const math::NkVec3f &ce = J[(uint32)S.bones[(uint32)ia].headIndex];
					const math::NkVec3f &cp = J[(uint32)S.bones[(uint32)iPoignet].headIndex];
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
					// ancien, garde (raison : hors IK, ce calcul est rendu tel quel) : th et dt etaient const
					float64 th = (ps.deg + deltaDeg) * kRad;
					const float64 sx = d0.x >= 0.0 ? 1.0 : -1.0;
					V3 dt = ps.bras == 1 ? Fv(sx * math::NkSin(th), -math::NkCos(th), 0.0)
										 : Fv(0.0, -math::NkCos(th), math::NkSin(th));
					// (24/12, lot -17 (2)) l'IK, passes 1 et suivantes : la direction de l'humerus vient du solveur, et
					// l'angle depuis le bras pendant en sort ; la ceinture (le rythme) le lit plus bas, comme en FK
					if (ikActif && jeuIK && ikPasse > 0) {
						dt = ikDir;
						th = math::NkAtan2(math::NkSqrt(dt.x * dt.x + dt.z * dt.z), -dt.y);
					} else if (ikActif && jeuIK)
						ikDtFk = dt;
					const float64 th0 = math::NkAtan2(math::NkSqrt(d0.x * d0.x + d0.z * d0.z), -d0.y);
					const float64 seuil = th0 > 30.0 * kRad ? th0 : 30.0 * kRad;
					// (23/12 vers 23 h 45, lot -16L) NK_CS_RIG_RYTHME_COTE=<k> : le rythme du bras sur le cote
					// seulement (les photos de Rodolf, bras leve sur le cote ; la ceinture 0,5 cassait le bras devant :
					// S3, K2). Absent : rythme. ancien, garde (raison : RYTHME_COTE absent rend ce calcul) : const
					// float64 st = th > seuil ? rythme * (th - seuil) : 0.0;
					float64 rythmePose = rythme;
					if (ps.bras == 1)
						// ancien, garde (raison : m4 devient le defaut le 24/12 ; NK_CS_RIG_REGLAGE=d31 rend ce calcul)
						// : if (const char *e = env::GetEnvVar("NK_CS_RIG_RYTHME_COTE"))
						if (const char *e = NkCsValeurRig("NK_CS_RIG_RYTHME_COTE"))
							if (e[0])
								rythmePose = NkCsLireReel(e);
					if (ikRythmeMode && ikActif && jeuIK && ikPasse > 0)
						rythmePose = 0.0; // MUTATION de banc (addendum_i2) : la ceinture suivrait le mode, pas l'angle
					const float64 st = th > seuil ? rythmePose * (th - seuil) : 0.0;
					V3 dtl = dt;
					V3 a = Cross(d0, dt);
					const float64 la = math::NkSqrt(Len2(a));
					// (06/12) le chemin anatomique : l'axe L qui leve le bras pendant vers dt (lateral
					// devant, antero-posterieur sur le cote) ; la ceinture tourne alors autour de L, comme l'humerus.
					const V3 bas = Fv(0.0, -1.0, 0.0);
					V3 axeL = Cross(bas, dt);
					const float64 lL = math::NkSqrt(Len2(axeL));
					const bool anatomique = cheminRig > 0.5 && lL > 1e-12;
					if (anatomique)
						axeL = Mul(axeL, 1.0 / lL);
					// (lot -16f, R2) les axes et les pivots de la ceinture, pour le mode 2
					V3 axeBase = Fv(0.0, 0.0, 0.0), axeOmo = Fv(0.0, 0.0, 0.0);
					V3 pivClav = Fv(0.0, 0.0, 0.0), pivEpa = Fv(0.0, 0.0, 0.0);
					const bool omo2 = (omoplate == 2 || omoplate == -2) && ps.bras == 2;
					// (17 h 40, R2bis) mode 3 : le chemin de la base est calcule d'abord (comme en mode 2), puis
					// remplace
					const bool omo3 = (omoplate == 3 || omoplate == -3) && ps.bras == 2;
					if (st > 0.0 && la > 1e-12 && iClav >= 0 && iEpa >= 0 && S.bones[(uint32)iClav].headIndex >= 0 &&
						S.bones[(uint32)iEpa].headIndex >= 0) {
						a = Mul(a, 1.0 / la);
						// ancien, garde (raison : le levier -16d change l'axe devant ; 0 rend ce calcul) :
						// const V3 axeC = anatomique ? axeL : a;
						V3 axeC = anatomique ? axeL : a;
						// (23/12, lot -16d) le bras devant : la ceinture tourne vers le haut autour de l'axe
						// antero-posterieur (0, 0, sx), celui du bras sur le cote ; -1 : vers le bas (la
						// contre-epreuve)
						if (omoplate != 0 && ps.bras == 2) {
							// ancien (o1, 16 h 52), garde : axeC = Fv(0.0, 0.0, omoplate > 0 ? sx : -sx);
							// (16 h 58) le melange : normalise(f haut + (1 - f) axe du bras) ; f = 1 rend o1
							const V3 haut = Fv(0.0, 0.0, omoplate > 0 ? sx : -sx);
							V3 axeO = axeC;
							if (omoplateF >= 1.0)
								axeO = haut;
							else {
								const V3 mel = Add(Mul(haut, omoplateF), Mul(axeC, 1.0 - omoplateF));
								const float64 lm = math::NkSqrt(Len2(mel));
								if (lm > 1e-12)
									axeO = Mul(mel, 1.0 / lm);
							}
							// (lot -16f, R2) mode 2 : la ceinture de la base d'abord (le bras de la base), l'axe vers
							// le haut est garde pour la fin
							axeBase = axeC;
							axeOmo = axeO;
							if (omoplate == 1 || omoplate == -1)
								axeC = axeO;
						}
						const math::NkVec3f &hc = J[(uint32)S.bones[(uint32)iClav].headIndex];
						const math::NkVec3f &he = J[(uint32)S.bones[(uint32)iEpa].headIndex];
						pivClav = Fv(0.1 * hc.x, 0.1 * hc.y, 0.1 * hc.z);
						pivEpa = Fv(0.1 * he.x, 0.1 * he.y, 0.1 * he.z);
						localClav = Rotation(axeC, 0.5 * st, Fv(0.1 * hc.x, 0.1 * hc.y, 0.1 * hc.z));
						localEpa = Rotation(axeC, 0.5 * st, Fv(0.1 * he.x, 0.1 * he.y, 0.1 * he.z));
						dtl = Appliquer(Rotation(axeC, -st, Fv(0.0, 0.0, 0.0)), dt);
						ceinture = true;
						// (23/12, lot -16i) la clavicule des sources : elevation puis retraction a la
						// sterno-claviculaire, l'omoplate le reste de st autour de axeC ; le bras vise G^T dt (G : la
						// ceinture entiere, lineaire)
						if (clavicule && (omoplate == 0 || omoplate == 1 || omoplate == -1)) {
							const float64 dth = th - seuil;
							const float64 eps = clavFigee ? 0.0 : clavElev * dth;
							const float64 rho = clavFigee ? 0.0 : clavRetr * dth;
							localClav = Composer(Rotation(Fv(0.0, 0.0, sx), eps, pivClav),
												 Rotation(Fv(0.0, sx, 0.0), rho, pivClav));
							localEpa = Rotation(axeC, st - eps, pivEpa);
							const Rigide gw = Composer(localClav, localEpa);
							dtl = Fv(gw.r[0] * dt.x + gw.r[3] * dt.y + gw.r[6] * dt.z,
									 gw.r[1] * dt.x + gw.r[4] * dt.y + gw.r[7] * dt.z,
									 gw.r[2] * dt.x + gw.r[5] * dt.y + gw.r[8] * dt.z);
							clavSuit = true;
							NkPrintfOutput("RIGCLAVPOSE %s elev_deg=%.3f retr_deg=%.3f omoplate_deg=%.3f\n", ps.nom,
										   eps / kRad, rho / kRad, (st - eps) / kRad);
						}
					}
					local = RotationMinimale(d0, dtl, tete);
					if (anatomique) {
						// pendre, puis lever autour de L du reste de l'angle (la ceinture a pris st) : la direction
						// finale est dtl, comme la rotation minimale S ; les deux different d'une torsion tau autour de
						// d0 : anatomique = S o Torsion(d0, tau). tau se lit sur un vecteur p perpendiculaire a d0.
						// ancien, garde (raison : avec le levier -16d, dtl sort du plan de L ; 0 rend ce calcul) :
						// const Rigide anat = Composer(Rotation(axeL, th - (ceinture ? st : 0.0), tete),
						// 							 RotationMinimale(d0, bas, tete));
						Rigide leve = Rotation(axeL, th - (ceinture ? st : 0.0), tete);
						// (lot -16d) la ceinture a tourne vers le haut : l'humerus pend puis se leve vers la direction
						// qui reste, dtl (la rotation minimale du bras pendant vers dtl) ancien (16 h 52), garde : if
						// (omoplate != 0 && ps.bras == 2 && ceinture) ancien, garde (raison : avec la clavicule des
						// sources, lot -16i, dtl sort aussi du plan sur le cote) : if ((omoplate == 1 || omoplate ==
						// -1) && ps.bras == 2 && ceinture)
						if (((omoplate == 1 || omoplate == -1) && ps.bras == 2 && ceinture) || clavSuit)
							leve = RotationMinimale(bas, dtl, tete);
						const Rigide anat = Composer(leve, RotationMinimale(d0, bas, tete));
						V3 pT = Cross(d0, Fv(0.0, 0.0, 1.0));
						if (Len2(pT) < 1e-12)
							pT = Cross(d0, Fv(1.0, 0.0, 0.0));
						pT = Mul(pT, 1.0 / math::NkSqrt(Len2(pT)));
						const V3 origine = Fv(0.0, 0.0, 0.0);
						const V3 pA = Sub(Appliquer(anat, pT), Appliquer(anat, origine));
						const V3 pS = Sub(Appliquer(local, pT), Appliquer(local, origine));
						const float64 tau = math::NkAtan2(Dot(Cross(pS, pA), dtl), Dot(pS, pA));
						torsionDeg = tau / kRad;
						// l'articulation de torsion : upperarm01 garde torsionHaut x tau, upperarm02 le reste, autour
						// du meme axe (d0 par la tete humerale) : le coude et la main finissent comme `anat`.
						if (iHum2 >= 0 && iHum2 != cible && S.bones[(uint32)iHum2].parentIndex == cible) {
							local = Composer(local, Rotation(d0, torsionHaut * tau, tete));
							localHum2 = Rotation(d0, (1.0 - torsionHaut) * tau, tete);
							torsion2 = true;
						} else
							local = anat;
					}
					// (lot -16f, R2) mode 2 : le bras de la base (direction et torsion), la ceinture vers le haut :
					// l'humerus recoit Rot(haut, -st) Rot(base, st) x sa rotation de la base, autour de la tete
					// humerale
					if (omo2 && ceinture) {
						localClav = Rotation(axeOmo, 0.5 * st, pivClav);
						localEpa = Rotation(axeOmo, 0.5 * st, pivEpa);
						local = Composer(Rotation(axeOmo, -st, tete), Composer(Rotation(axeBase, st, tete), local));
					}
					// (17 h 40, R2bis) mode 3 : la ceinture et l'humerus (upperarm01) d'o1 ; upperarm02 recoit la
					// torsion autour de la tete humerale qui rend a l'avant-bras et a la main l'orientation de la base
					// : Lx = (Go Lo)^T (Gb Lb Lh2b), G : la ceinture (clavicule puis omoplate), L : les parties
					// lineaires.
					if (omo3 && ceinture && torsion2 && anatomique) {
						const V3 origine = Fv(0.0, 0.0, 0.0);
						const Rigide gb =
							Composer(Rotation(axeBase, 0.5 * st, pivClav), Rotation(axeBase, 0.5 * st, pivEpa));
						const Rigide cibleBase = Composer(gb, Composer(local, localHum2));
						// le chemin d'o1 (le meme calcul que les lignes au-dessus avec axeC = axeOmo)
						const V3 dtlO = Appliquer(Rotation(axeOmo, -st, origine), dt);
						Rigide localO = RotationMinimale(d0, dtlO, tete);
						const Rigide anatO =
							Composer(RotationMinimale(bas, dtlO, tete), RotationMinimale(d0, bas, tete));
						V3 pT = Cross(d0, Fv(0.0, 0.0, 1.0));
						if (Len2(pT) < 1e-12)
							pT = Cross(d0, Fv(1.0, 0.0, 0.0));
						pT = Mul(pT, 1.0 / math::NkSqrt(Len2(pT)));
						const V3 pA = Sub(Appliquer(anatO, pT), Appliquer(anatO, origine));
						const V3 pS = Sub(Appliquer(localO, pT), Appliquer(localO, origine));
						const float64 tauO = math::NkAtan2(Dot(Cross(pS, pA), dtlO), Dot(pS, pA));
						localO = Composer(localO, Rotation(d0, torsionHaut * tauO, tete));
						localClav = Rotation(axeOmo, 0.5 * st, pivClav);
						localEpa = Rotation(axeOmo, 0.5 * st, pivEpa);
						const Rigide courant = Composer(Composer(localClav, localEpa), localO);
						Rigide lx;
						for (int32 i = 0; i < 3; ++i)
							for (int32 j = 0; j < 3; ++j)
								lx.r[3 * i + j] = courant.r[i] * cibleBase.r[j] +
												  courant.r[3 + i] * cibleBase.r[3 + j] +
												  courant.r[6 + i] * cibleBase.r[6 + j];
						const V3 lt = Appliquer(lx, tete);
						lx.t[0] = tete.x - lt.x;
						lx.t[1] = tete.y - lt.y;
						lx.t[2] = tete.z - lt.z;
						local = localO;
						localHum2 = lx;
						NkPrintfOutput("RIGOMOPLATE3 %s torsion_o1_deg=%.3f\n", ps.nom, tauO / kRad);
					}
					NkPrintfOutput("RIGBRAS %s angle_repos_deg=%.2f vise_deg=%.2f ceinture_deg=%.3f\n", ps.nom,
								   th0 / kRad, th / kRad, ceinture ? st / kRad : 0.0);
					if (anatomique)
						NkPrintfOutput("RIGTORSION %s torsion_deg=%.3f part_haut=%.4f articulation=%d\n", ps.nom,
									   torsionDeg, torsionHaut, torsion2 ? 1 : 0);
				}
				// (24/12, lot -17) LES LIENS DE TORSION : si l'os pose est la source d'os de torsion (ses ancetres
				// listes dans kLiensTorsion), chaque os de torsion recoit (f - f_ancetre) theta autour de la meme
				// droite (axe, tete), et la source garde (1 - f_dernier) theta : les rotations commutent, la source
				// finit ou la pose l'envoie. Liens eteints : rien ne change (local et M comme avant). (24/12, lot -17
				// (2)) la jambe en IK, passes 1 et suivantes : pas de rotation de FK (la hanche part du repos, l'IK la
				// tourne apres le calcul des matrices)
				if (ikActif && jeuIK && ikPasse > 0 && kParamsIK[ip].membre == 1)
					local = Rigide();
				for (uint32 b = 0; b < nos; ++b)
					lienActif[b] = 0u;
				// seulement une TORSION (axe 3 le long de l'os, axe 4 le long du parent) : une flexion de la cheville
				// ne passe pas a la jambe (24/12, criteres_courbe_m16.json) la courbe de la colonne : une flexion, une
				// laterale ou la verticale (axes 0 a 2) passe aux seuls liens du groupe 3 (les lombaires), chacun par
				// sa propre tete
				const bool courbe = colonneCourbe && ps.bras == 0 && ps.axe >= 0 && ps.axe <= 2;
				// ancien, garde (raison : la courbe s'ajoute ; COURBE absent rend ce test) :
				// if (liensTorsion && ps.bras == 0 && (ps.axe == 3 || ps.axe == 4)) {
				if ((liensTorsion && ps.bras == 0 && (ps.axe == 3 || ps.axe == 4)) || courbe) {
					const float64 theta = (ps.deg + deltaDeg) * kRad;
					float64 fDernier = 0.0;
					// des ancetres de la source vers la racine ; chaque os de torsion lie a CETTE source
					float64 fOs[sizeof(kLiensTorsion) / sizeof(kLiensTorsion[0])];
					int32 osLie[sizeof(kLiensTorsion) / sizeof(kLiensTorsion[0])];
					uint32 nLie = 0u;
					for (int32 a = S.bones[(uint32)cible].parentIndex; a >= 0; a = S.bones[(uint32)a].parentIndex)
						for (uint32 l = 0; l < nLiens; ++l)
							if (lienOs[l] == a && lienSource[l] == cible && (lienCoude || !kLiensTorsion[l].coude) &&
								(!courbe || kLiensTorsion[l].groupe == 3)) {
								fOs[nLie] = kLiensTorsion[l].part * fracTorsion[kLiensTorsion[l].groupe];
								osLie[nLie] = a;
								++nLie;
							}
					// osLie va de l'enfant vers la racine : la part propre de chacun est f - f de son ancetre lie
					// (lot -17, addendum_t4) NK_CS_RIG_TORSION_PIVOT=1 : chaque os de torsion tourne autour de la
					// direction de l'axe par SA PROPRE tete (la base du cou reste en place ; la tete garde son
					// orientation exacte, sa position bouge un peu) ; absent : la droite de la source pour tous (la
					// source finit exactement ou la pose l'envoie)
					bool pivotPropre = false;
					if (const char *e = env::GetEnvVar("NK_CS_RIG_TORSION_PIVOT"))
						pivotPropre = e[0] == '1';
					for (uint32 k = 0; k < nLie; ++k) {
						const float64 fAnc = k + 1u < nLie ? fOs[k + 1u] : 0.0;
						V3 pivotLien = tete;
						// ancien, garde (raison : la courbe tourne toujours par la tete propre) :
						// if (pivotPropre && S.os[(uint32)osLie[k]].headIndex >= 0) {
						if ((pivotPropre || courbe) && S.bones[(uint32)osLie[k]].headIndex >= 0) {
							const math::NkVec3f &tl = J[(uint32)S.bones[(uint32)osLie[k]].headIndex];
							pivotLien = Fv(0.1 * tl.x, 0.1 * tl.y, 0.1 * tl.z);
						}
						// ancien, garde (raison : PIVOT absent rend ce calcul) : Rotation(axe, (fOs[k] - fAnc) * theta,
						// tete)
						lienLocal[(uint32)osLie[k]] = Rotation(axe, (fOs[k] - fAnc) * theta, pivotLien);
						lienActif[(uint32)osLie[k]] = 1u;
						fDernier = fOs[k] > fDernier ? fOs[k] : fDernier;
					}
					if (nLie > 0u) {
						// ancien, garde (raison : liens eteints rend ce calcul) : local = Rotation(axe, theta, tete)
						// (plus haut)
						local = Rotation(axe, (1.0 - fDernier) * theta, tete);
						NkPrintfOutput("RIGLIENS %s liens=%u f_dernier=%.3f courbe=%d\n", ps.nom, nLie, fDernier,
									   courbe ? 1 : 0);
					}
				}
				// du parent vers l'enfant (passes jusqu'a ce que tout soit fait)
				for (uint32 b = 0; b < nos; ++b)
					fait[b] = 0u;
				for (uint32 passe = 0; passe < nos; ++passe) {
					bool reste = false;
					for (uint32 b = 0; b < nos; ++b) {
						if (fait[b])
							continue;
						const int32 par = S.bones[b].parentIndex;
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
						else if (lienActif[b]) // (24/12, lot -17) un os de torsion lie a l'os pose
							M[b] = Composer(base, lienLocal[b]);
						else
							M[b] = base;
						fait[b] = 1u;
					}
					if (!reste)
						break;
				}
				// (24/12, lot -17 (2)) L'IK, apres les matrices : passe 0, la FK de reference donne la cible et le pole
				// ; passes suivantes, la jambe tourne autour de la hanche vers le genou resolu (pas de ceinture), puis
				// l'avant-bras (la jambe) tourne autour du coude (du genou) vers la cible ; le bras recommence tant que
				// le poignet n'est pas a 0,01 mm de la cible (la tete humerale suit la ceinture, qui suit l'angle). Le
				// solveur : NkSolveTwoBoneIK.
				if (ikActif && jeuIK) {
					const ParamIK &pik = kParamsIK[ip];
					const bool jambe = pik.membre == 1;
					const int32 iMil = jambe ? iGenouIK : ia;
					const int32 iBout = jambe ? iPiedIK : iPoignet;
					if (iMil < 0 || iBout < 0 || S.bones[(uint32)iMil].headIndex < 0 ||
						S.bones[(uint32)iBout].headIndex < 0) {
						NkPrintfOutput("[valider-rig] ECHEC : chaine IK incomplete pour %s\n", ps.nom);
						return 2;
					}
					auto repos3 = [&](int32 b) {
						const math::NkVec3f &q = J[(uint32)S.bones[(uint32)b].headIndex];
						return Fv(0.1 * q.x, 0.1 * q.y, 0.1 * q.z);
					};
					auto monde = [&](int32 b) {
						// Corps de la fonction locale.
						return Appliquer(M[(uint32)b], repos3(b));
					};
					auto tournerSousArbre = [&](int32 racine, const Rigide &R) {
						for (uint32 b = 0; b < nos; ++b)
							for (int32 a = (int32)b; a >= 0; a = S.bones[(uint32)a].parentIndex)
								if (a == racine) {
									M[b] = Composer(R, M[b]);
									break;
								}
					};
					auto unitaire = [](const V3 &v) {
						const float64 l = math::NkSqrt(Len2(v));
						return l > 1e-15 ? Mul(v, 1.0 / l) : v;
					};
					auto f3 = [](const V3 &v) {
						// Corps de la fonction locale.
						return math::NkVec3f{(float32)v.x, (float32)v.y, (float32)v.z};
					};
					auto d3 = [](const math::NkVec3f &v) {
						// Corps de la fonction locale.
						return Fv((float64)v.x, (float64)v.y, (float64)v.z);
					};
					auto resoudre = [&](const V3 &a, const V3 &b, const V3 &c, V3 &bOut) {
						math::NkVec3f bo{0.f, 0.f, 0.f}, co{0.f, 0.f, 0.f};
						(void)anim::NkSolveTwoBoneIK(f3(a), f3(b), f3(c), f3(ikCible), f3(ikPole), bo, co);
						bOut = d3(bo);
					};
					if (ikPasse == 0) {
						const V3 r = monde(cible), mi = monde(iMil), e = monde(iBout);
						ikCible = Add(r, Mul(Sub(e, r), pik.portee));
						const float64 sxIK = repos3(cible).x >= 0.0 ? 1.0 : -1.0;
						// ancien, garde (raison : NK_CS_RIG_IK_POLE_DECLARE=1, ou poleFk nul, rend ce calcul) :
						// const V3 pd = unitaire(Fv(pik.pole[0] * sxIK, pik.pole[1], pik.pole[2]));
						V3 pd = unitaire(Fv(pik.pole[0] * sxIK, pik.pole[1], pik.pole[2]));
						if (pik.poleFk != 0 && !ikPoleDeclare) {
							const V3 ul = unitaire(Sub(ikCible, r));
							V3 pc = Sub(mi, r);
							pc = Sub(pc, Mul(ul, Dot(pc, ul)));
							if (Len2(pc) > 1e-12) // un bras FK exactement tendu garde le pole declare
								pd = unitaire(pc);
						}
						ikPoleAnat = Add(r, Mul(pd, 0.3));
						ikPole = Add(r, Mul(pd, ikPoleInverse ? -0.3 : 0.3));
						const V3 dh = unitaire(Sub(mi, r));
						ikThetaFk = math::NkAtan2(math::NkSqrt(dh.x * dh.x + dh.z * dh.z), -dh.y);
						V3 bOut;
						resoudre(r, mi, e, bOut);
						// ancien, garde (raison : NK_CS_RIG_IK_MAJ_DIRECTE=1 rend ce calcul) : ikDir =
						// unitaire(Sub(bOut, r));
						if (ikMajDirecte || jambe)
							ikDir = unitaire(Sub(bOut, r));
						else
							ikDir = unitaire(Appliquer(
								RotationMinimale(unitaire(Sub(mi, r)), unitaire(Sub(bOut, r)), Fv(0.0, 0.0, 0.0)),
								ikDtFk));
						ikPasse = 1;
						--ip;
						continue;
					}
					if (jambe) {
						const V3 a = monde(cible), b = monde(iMil), c = monde(iBout);
						V3 bOut;
						resoudre(a, b, c, bOut);
						tournerSousArbre(cible, RotationMinimale(unitaire(Sub(b, a)), unitaire(Sub(bOut, a)), a));
					}
					{
						const V3 E = monde(iMil), W = monde(iBout);
						tournerSousArbre(iMil, RotationMinimale(unitaire(Sub(W, E)), unitaire(Sub(ikCible, E)), E));
					}
					const V3 r = monde(cible), mi = monde(iMil), e = monde(iBout);
					const float64 err = math::NkSqrt(Len2(Sub(e, ikCible)));
					// ancien, garde (raison : NK_CS_RIG_IK_MAJ_DIRECTE=1 rend ce calcul) : if (!jambe && err > 1e-5 &&
					// ikPasse < 12) {
					if (!jambe && err > 1e-5 && ikPasse < ikPassesMax) {
						V3 bOut;
						resoudre(r, mi, e, bOut);
						// ancien, garde (meme raison) : ikDir = unitaire(Sub(bOut, r));
						if (ikMajDirecte)
							ikDir = unitaire(Sub(bOut, r));
						else // le coude FK actuel est porte sur le coude resolu : dt tourne de la meme rotation
							ikDir = unitaire(Appliquer(
								RotationMinimale(unitaire(Sub(mi, r)), unitaire(Sub(bOut, r)), Fv(0.0, 0.0, 0.0)),
								ikDir));
						++ikPasse;
						--ip;
						continue;
					}
					// le cote du coude (du genou) : distance signee a la droite (racine, cible), le long de la
					// composante du pole perpendiculaire a cette droite ; « anat » : le pole declare (l'anatomie), «
					// pole » : celui utilise
					const V3 u = unitaire(Sub(ikCible, r));
					auto coteDe = [&](const V3 &P) {
						V3 pp = Sub(P, r);
						pp = Sub(pp, Mul(u, Dot(pp, u)));
						return Dot(Sub(mi, r), unitaire(pp));
					};
					const V3 dh = unitaire(Sub(mi, r));
					NkPrintfOutput("RIGIK %s membre=%s passes=%d err_mm=%.6f theta_fk_deg=%.4f theta_ik_deg=%.4f "
								   "cote_pole_cm=%.4f "
								   "cote_anat_cm=%.4f\n",
								   ps.nom, jambe ? "jambe" : "bras", ikPasse, 1000.0 * err, ikThetaFk / kRad,
								   math::NkAtan2(math::NkSqrt(dh.x * dh.x + dh.z * dh.z), -dh.y) / kRad,
								   100.0 * coteDe(ikPole), 100.0 * coteDe(ikPoleAnat));
					ikPasse = 0;
				}
				// (06/12) l'aide de chaque epaule : le parent de upperarm01, puis la moitie de la
				// rotation locale de l'humerus (identite si l'humerus n'est pas l'os pose)
				for (int32 c = 0; c < 2; ++c) {
					Haide[c] = Rigide();
					echelleAide[c] = 1.0;
					if (iBrasC[c] < 0)
						continue;
					const int32 par = S.bones[(uint32)iBrasC[c]].parentIndex;
					const Rigide base = par >= 0 ? M[(uint32)par] : Rigide();
					const int32 ti = S.bones[(uint32)iBrasC[c]].headIndex;
					// (24/12, criteres_humerus_m16.json) upperarm02 pose : l'aide prend la moitie de SA rotation
					// locale, autour de sa tete (upperarm01 ne bouge pas dans ces poses : M de upperarm01 = base)
					const int32 ti2 = iHum2C[c] >= 0 ? S.bones[(uint32)iHum2C[c]].headIndex : -1;
					if (iBrasC[c] == cible && ti >= 0) {
						const math::NkVec3f &tb = J[(uint32)ti];
						Haide[c] = Composer(base, DemiRotation(local, Fv(0.1 * tb.x, 0.1 * tb.y, 0.1 * tb.z)));
					} else if (aideHumerus2 == 2 && iHum2C[c] >= 0 && iHum2C[c] == cible && ti2 >= 0 &&
							   S.bones[(uint32)iHum2C[c]].parentIndex == iBrasC[c]) {
						// mode 2 (exe56) : la demi-rotation de upperarm02 autour de sa tete
						const math::NkVec3f &tb2 = J[(uint32)ti2];
						Haide[c] = Composer(base, DemiRotation(local, Fv(0.1 * tb2.x, 0.1 * tb2.y, 0.1 * tb2.z)));
					} else {
						Haide[c] = base;
						// mode 1 (defaut) : upperarm02 pose de ce cote, l'aide se retire (poids d'origine)
						if (aideHumerus2 == 1 && iHum2C[c] >= 0 && iHum2C[c] == cible &&
							S.bones[(uint32)iHum2C[c]].parentIndex == iBrasC[c])
							echelleAide[c] = 0.0;
					}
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
					for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
						const uint32 v = W.vertices[k];
						pose.p[v] =
							Add(pose.p[v], Mul(Appliquer(M[bt], repos.p[v]), (float64)W.weight[k] * facteurAide(b, v)));
					}
				}
				// (06/12) la part de l'aide (en unites de wsum, divisee ensuite comme les autres)
				for (uint32 i = 0; i < nv; ++i)
					if (coteAide[i])
						pose.p[i] = Add(pose.p[i], Mul(Appliquer(Haide[coteAide[i] - 1u], repos.p[i]),
													   (hAide[i] * echelleAide[coteAide[i] - 1u]) * wsum[i]));
				for (uint32 i = 0; i < nv; ++i)
					pose.p[i] = wsum[i] > 0.0 ? Mul(pose.p[i], 1.0 / wsum[i]) : repos.p[i];
				// (06/12) DQS ou mixte : p = (1 - a) lineaire + a DQS, a = la part du DQS du sommet
				// (1 partout en dqs ; la moyenne ponderee de PartDqsMixte de ses os en mixte). Signes alignes sur l'os
				// de plus grand poids du sommet.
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
						for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
							const uint32 v = W.vertices[k];
							const float64 w = (float64)W.weight[k];
							if (w > refPoids[v]) {
								refPoids[v] = w;
								refOs[v] = b;
							}
							partSommet[v] += w * (modeSkin == 1 ? 1.0 : partOs[b]);
						}
					for (uint32 b = 0; b < nos; ++b)
						for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
							const uint32 v = W.vertices[k];
							const QuatDual &q = Q[b];
							const QuatDual &qr = Q[refOs[v]];
							const float64 pr =
								q.r[0] * qr.r[0] + q.r[1] * qr.r[1] + q.r[2] * qr.r[2] + q.r[3] * qr.r[3];
							const float64 wf = (float64)W.weight[k] * facteurAide(b, v);
							const float64 w = pr < 0.0 ? -wf : wf;
							for (int32 c = 0; c < 4; ++c) {
								acc[v].r[c] += w * q.r[c];
								acc[v].d[c] += w * q.d[c];
							}
						}
					// (06/12) l'aide de l'epaule, signe aligne comme les os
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
						const float64 w =
							(pr < 0.0 ? -1.0 : 1.0) * (hAide[i] * echelleAide[coteAide[i] - 1u]) * wsum[i];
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
				// (25/12/2026, criteres_tissu.json) le tissu incompressible, juste apres le skinning
				// (NK_CS_RIG_TISSU=1, une pose de spine03 d'axe 0 a 2) : alpha = l'angle dont le skinning fait tourner
				// chaque sommet autour de l'axe de la pose (ses poids, aide comprise, fois l'angle de chaque
				// transformation), puis AppliquerTissu
				if (tissu && ps.bras == 0 && ps.axe >= 0 && ps.axe <= 2 && cible == iSpine03Tissu && rhoTissu > 0.0) {
					static NkVector<float64> alphaTissu;
					alphaTissu.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						alphaTissu[i] = 0.0;
					for (uint32 b = 0; b < nos; ++b) {
						uint32 bt = b;
						if (echanger && (int32)b == ia)
							bt = (uint32)ib;
						else if (echanger && (int32)b == ib)
							bt = (uint32)ia;
						const float64 ab = AngleAutour(M[bt], axe);
						if (ab == 0.0)
							continue;
						for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
							const uint32 v = W.vertices[k];
							alphaTissu[v] += (float64)W.weight[k] * facteurAide(b, v) * ab;
						}
					}
					for (uint32 i = 0; i < nv; ++i) {
						alphaTissu[i] = wsum[i] > 0.0 ? alphaTissu[i] / wsum[i] : 0.0;
						if (coteAide[i])
							alphaTissu[i] +=
								hAide[i] * echelleAide[coteAide[i] - 1u] * AngleAutour(Haide[coteAide[i] - 1u], axe);
					}
					float64 lamMin = 1.0, lamMax = 1.0;
					const uint32 nTissu = AppliquerTissu(repos, alphaTissu, axe, tete, rhoTissu, pose, lamMin, lamMax);
					NkPrintfOutput("RIGTISSU %s sommets=%u lambda=%.4f..%.4f rho=%.4f\n", ps.nom, nTissu, lamMin,
								   lamMax, rhoTissu);
				}
				// (07/12) les formes correctrices de l'epaule et de l'aisselle, apres le skinning
				float64 wcCote[2] = {0.0, 0.0};
				float64 thCote[2] = {0.0, 0.0};
				for (int32 c = 0; c < 2; ++c) {
					const float64 g = AppliquerCorrEpaule(corrEp[c], M, repos, corrTorse, corrBras, corrAngle,
														  corrAngleT, corrRot, pose);
					if (g > 0.0)
						NkPrintfOutput("RIGCORRPOSE %s cote=%d g=%.4f\n", ps.nom, c, g);
					// (23/12, lot -16f, R1) l'aide de l'aisselle posterieure : un sommet du dos derriere et sous la
					// tete humerale suit l'omoplate (shoulder01) pour la part f phi (phi : 1 jusqu'a 7,5 cm, 0 a 15 cm,
					// fois la part hors bras de ses poids) ; apres la forme de l'epaule, qui ancrerait le dos au torse
					if (aissellePost != 0.0 && c == 0 && ps.bras != 0 && (!aissellePostDevant || ps.bras == 2) &&
						cible >= 0 && iEpa >= 0 && S.bones[(uint32)cible].parentIndex == iEpa) {
						const Rigide &Mo = M[(uint32)iEpa];
						const float64 sxp = tete.x >= 0.0 ? 1.0 : -1.0;
						for (uint32 i = 0; i < nv; ++i) {
							const V3 &r = repos.p[i];
							// ancien, garde (raison : R4 ouvre l'aide devant ; AISSELLE_AV absent rend ce test) :
							// if (!(r.x * sxp > 0.0 && r.z < tete.z && r.y < tete.y) || wsum[i] <= 0.0)
							if (!(r.x * sxp > 0.0 && (aisselleAv || r.z < tete.z) && r.y < tete.y) || wsum[i] <= 0.0)
								continue;
							const float64 dd = math::NkSqrt(Len2(Sub(r, tete)));
							// ancien, garde (raison : le rayon de R4 ; 0,15 rend R1) : if (dd >= 0.15) ... (0.15 - dd)
							// / 0.075
							if (dd >= aissellePostR)
								continue;
							float64 u = (aissellePostR - dd) / (0.5 * aissellePostR);
							u = u > 1.0 ? 1.0 : u;
							float64 hors = 1.0 - partBras[i] / wsum[i];
							hors = hors < 0.0 ? 0.0 : (hors > 1.0 ? 1.0 : hors);
							const float64 f = aissellePost * u * u * (3.0 - 2.0 * u) * hors;
							pose.p[i] = Add(Mul(pose.p[i], 1.0 - f), Mul(Appliquer(Mo, r), f));
						}
					}
					// (23/12, lot -16f, R3) la forme correctrice du volume du dessus de l'epaule, pilotee par g : un
					// sommet (12 cm de la tete humerale, au-dessus de tete - 2 cm, amorti au-dela de 6 cm) qui s'est
					// rapproche de la tete humerale posee est repousse vers sa distance de repos, pour la part a g phi
					// ancien, garde (raison : R3ter, la forme bras devant seulement ; VOL_DEVANT absent rend ce test) :
					// if (epauleVol != 0.0 && g > 0.0 && corrEp[c].iHum1 >= 0) {
					if (epauleVol != 0.0 && g > 0.0 && corrEp[c].iHum1 >= 0 && (!epauleVolDevant || ps.bras == 2)) {
						const V3 g0 = corrEp[c].gh;
						const V3 gp = Appliquer(M[(uint32)corrEp[c].iHum1], g0);
						const float64 sxc = g0.x >= 0.0 ? 1.0 : -1.0;
						for (uint32 i = 0; i < nv; ++i) {
							const V3 &r = repos.p[i];
							if (!(r.x * sxc > 0.0 && r.y > g0.y - 0.02))
								continue;
							const float64 d0r = math::NkSqrt(Len2(Sub(r, g0)));
							// (17 h 40) le rayon : epauleVolR (0,12 rend R3), amorti au-dela de la moitie
							if (d0r >= epauleVolR)
								continue;
							const V3 q = Sub(pose.p[i], gp);
							const float64 d1 = math::NkSqrt(Len2(q));
							if (d1 < 1e-9 || d1 >= d0r)
								continue;
							float64 u = (epauleVolR - d0r) / (0.5 * epauleVolR);
							u = u > 1.0 ? 1.0 : u;
							pose.p[i] =
								Add(pose.p[i], Mul(q, epauleVol * g * u * u * (3.0 - 2.0 * u) * (d0r - d1) / d1));
						}
					}
					// (23/12, lot -16) la forme du creux de l'aisselle, pilotee par le meme g
					const float64 dAis = AppliquerCorrAisselle(corrAis[c], aisselle, g, aisselleIt, aisselleMode, pose);
					if (dAis > 0.0)
						NkPrintfOutput("RIGAISSELLEPOSE %s cote=%d g=%.4f depl_max_cm=%.3f\n", ps.nom, c, g,
									   100.0 * dAis);
					// (23/12, lot -16b) la forme sculptee du creux, ponderee par l'elevation (theta0 + g (angle -
					// theta0))
					if (creux != 0.0 && g > 0.0 && creuxB > creuxA) {
						const float64 th = corrEp[c].th0 + g * (corrAngle - corrEp[c].th0);
						float64 u = (th - creuxA) / (creuxB - creuxA);
						u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
						const float64 wc = u * u * (3.0 - 2.0 * u);
						wcCote[c] = wc;
						thCote[c] = th;
						// (lot -16c suite) avec le maillage fin, la forme agit plus bas, sur le maillage fin
						const float64 dCr =
							raffine ? 0.0
									: AppliquerCorrCreux(corrCreux[c], creux, wc, creuxIt, creuxGlisse, repos, pose);
						if (dCr > 0.0)
							NkPrintfOutput("RIGCREUXPOSE %s cote=%d theta_deg=%.2f w=%.4f depl_max_cm=%.3f\n", ps.nom,
										   c, th, wc, 100.0 * dCr);
					}
				}
				// (23/12 vers 19 h 40, lot -16i) NK_CS_RIG_TRAPEZE_FORME=<k> : LE DESSUS DU TRAPEZE SUIT LA CLAVICULE,
				// EN DOUCEUR (criteres_cou_epaule.json, addendum_forme_19h40). Le transfert de poids (TRAPEZE_SUIT)
				// faisait sauter la part de clavicle.L de 0,2 a 0,9 d'un sommet a l'autre (coupures au cou, en z, en x)
				// : des plis vifs. Ici un melange de la pose vers la clavicule rigide, p <- p + a (Mclav r - p) (en
				// LBS, le meme qu'un transfert de poids), a lisse dans toutes les directions : s de 0,35 a 0,8 puis
				// retombe de 0,95 a 1,25 (le deltoide garde ses os) ; y de 4 cm sous la ligne a la ligne ; |z - z
				// acromion| de 5 a 9 cm ; la part du cou de 0,3 a 0,7 (le cou reste) ; l'angle de la clavicule de 0 a
				// 10 degres ; puis NK_CS_RIG_TRAPEZE_FORME_IT (8) passes de Jacobi sur les aretes. Absent : rien ne
				// change.
				if (const char *tf = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME")) {
					const float64 kForme = tf[0] ? NkCsLireReel(tf) : 0.0;
					int32 itForme = 8;
					if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_IT"))
						if (e[0])
							itForme = (int32)NkCsLireReel(e);
					// (19 h 50, addendum_forme_19h50) NK_CS_RIG_TRAPEZE_FORME_COU_APRES=1 : apres le lissage, a fois
					// sm((0,55 - part du cou)/0,2) (le cou de K2 ne recoit plus a par le lissage) ;
					// NK_CS_RIG_TRAPEZE_FORME_Y=1 : seule la composante verticale ; NK_CS_RIG_TRAPEZE_FORME_S1=<s1> :
					// la retombee laterale sm((s1 - s)/0,2) (absent : sm((1,25 - s)/0,3)) ; a est borne a 1 apres le
					// lissage (neutre pour k <= 1)
					const char *fcEnv = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_COU_APRES");
					const bool formeCouApres = fcEnv && fcEnv[0] == '1';
					const char *fyEnv = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_Y");
					const bool formeY = fyEnv && fyEnv[0] == '1';
					float64 formeS1 = -1.0;
					if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_S1"))
						if (e[0])
							formeS1 = NkCsLireReel(e);
					const int32 iClF = TrouverOs(S, "clavicle.L");
					if (kForme != 0.0 && iClF >= 0 && S.bones[(uint32)iClF].headIndex >= 0 &&
						S.bones[(uint32)iClF].queueIndex >= 0) {
						const math::NkVec3f &jsc = J[(uint32)S.bones[(uint32)iClF].headIndex];
						const math::NkVec3f &jac = J[(uint32)S.bones[(uint32)iClF].queueIndex];
						const V3 sc = Fv(0.1 * jsc.x, 0.1 * jsc.y, 0.1 * jsc.z);
						const V3 acr = Fv(0.1 * jac.x, 0.1 * jac.y, 0.1 * jac.z);
						const Rigide &Mc = M[(uint32)iClF];
						// l'angle de la rotation de la clavicule : atan2(|vecteur axial|, trace - 1)
						const float64 ax = Mc.r[7] - Mc.r[5], ay = Mc.r[2] - Mc.r[6], az = Mc.r[3] - Mc.r[1];
						const float64 angClav =
							math::NkAtan2(math::NkSqrt(ax * ax + ay * ay + az * az), Mc.r[0] + Mc.r[4] + Mc.r[8] - 1.0);
						auto lisse = [](float64 u) {
							u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
							return u * u * (3.0 - 2.0 * u);
						};
						const float64 pilote = lisse(angClav / (10.0 * kRad));
						const int32 iCouF[3] = {TrouverOs(S, "neck01"), TrouverOs(S, "neck02"), TrouverOs(S, "head")};
						NkVector<float64> aF, aT, totF, couF;
						aF.Resize(nv);
						aT.Resize(nv);
						totF.Resize(nv);
						couF.Resize(nv);
						for (uint32 i = 0; i < nv; ++i) {
							aF[i] = 0.0;
							totF[i] = 0.0;
							couF[i] = 0.0;
						}
						for (uint32 b = 0; b < nos; ++b)
							for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
								totF[W.vertices[k]] += (float64)W.weight[k];
								if ((int32)b == iCouF[0] || (int32)b == iCouF[1] || (int32)b == iCouF[2])
									couF[W.vertices[k]] += (float64)W.weight[k];
							}
						// la part du cou gardee a part : totF sert ensuite au compte des voisins du lissage
						NkVector<float64> partF;
						partF.Resize(nv);
						for (uint32 i = 0; i < nv; ++i)
							partF[i] = totF[i] > 0.0 ? couF[i] / totF[i] : 0.0;
						const float64 dxF = acr.x - sc.x;
						for (uint32 i = 0; i < nv && dxF > 1e-6 && pilote > 0.0; ++i) {
							const V3 &r = repos.p[i];
							const float64 s = (r.x - sc.x) / dxF;
							const float64 yLigne = sc.y + (s < 1.0 ? (s > 0.0 ? s : 0.0) : 1.0) * (acr.y - sc.y);
							const float64 dz = math::NkFabs(r.z - acr.z);
							const float64 part = totF[i] > 0.0 ? couF[i] / totF[i] : 0.0;
							const float64 retombee =
								formeS1 > 0.0 ? lisse((formeS1 - s) / 0.2) : lisse((1.25 - s) / 0.3);
							// ancien, garde (raison : NK_CS_RIG_TRAPEZE_FORME_S1 absent rend ce calcul) :
							// aF[i] = kForme * pilote * lisse((s - 0.35) / 0.45) * lisse((1.25 - s) / 0.3) * ...
							aF[i] = kForme * pilote * lisse((s - 0.35) / 0.45) * retombee *
									lisse((r.y - (yLigne - 0.04)) / 0.04) * lisse((0.09 - dz) / 0.04) *
									lisse((0.7 - part) / 0.4);
						}
						const uint32 nTri = (uint32)repos.t.Size() / 3u;
						for (int32 it = 0; it < itForme && pilote > 0.0; ++it) {
							for (uint32 i = 0; i < nv; ++i) {
								aT[i] = 0.0;
								totF[i] = 0.0;
							}
							for (uint32 f = 0; f < nTri; ++f)
								for (uint32 e = 0; e < 3u; ++e) {
									const uint32 x = repos.t[3u * f + e], y = repos.t[3u * f + (e + 1u) % 3u];
									if (x >= nv || y >= nv)
										continue;
									aT[x] += aF[y];
									totF[x] += 1.0;
									aT[y] += aF[x];
									totF[y] += 1.0;
								}
							for (uint32 i = 0; i < nv; ++i)
								if (totF[i] > 0.0)
									aF[i] = 0.5 * aF[i] + 0.5 * aT[i] / totF[i];
						}
						// (20 h 00, lot -16j) NK_CS_RIG_TRAPEZE_FORME_COU_D=<D m> : la porte du cou en DISTANCE au
						// repos, a fois sm(d/D), d la distance au sommet le plus proche dont la part du cou depasse
						// 0,5. Raison : la part du cou saute de 0,50 a 0,36 d'un sommet au voisin (plis_cou.py sur g2),
						// la porte COU_APRES en part changeait a de 0,16 a 0,99 sur une arete : le pli fin au bord du
						// cou. Donne, il remplace COU_APRES.
						float64 formeCouD = 0.0;
						if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_COU_D"))
							if (e[0])
								formeCouD = NkCsLireReel(e);
						NkVector<float64> porteCou;
						porteCou.Resize(nv);
						for (uint32 i = 0; i < nv; ++i)
							porteCou[i] = 1.0;
						if (formeCouD > 0.0 && pilote > 0.0) {
							NkVector<uint32> couIdx;
							for (uint32 i = 0; i < nv; ++i)
								if (partF[i] > 0.5)
									couIdx.PushBack(i);
							// (20 h 20) la porte est gardee pour chaque sommet : LISSE_D la reapplique apres le lissage
							// du deplacement (un sommet de a nul peut alors en recevoir) ancien, garde (raison : la
							// porte de a nul ne change rien a a) : if (aF[i] <= 0.0) continue;
							for (uint32 i = 0; i < nv; ++i) {
								float64 d2 = formeCouD * formeCouD;
								for (uint32 j = 0; j < (uint32)couIdx.Size(); ++j) {
									const float64 q = Len2(Sub(repos.p[i], repos.p[couIdx[j]]));
									d2 = q < d2 ? q : d2;
								}
								porteCou[i] = lisse(math::NkSqrt(d2) / formeCouD);
								aF[i] *= porteCou[i];
							}
						}
						// (20 h 35, addendum_16j_20h35) NK_CS_RIG_TRAPEZE_FORME_AMAX=<m> : a borne a m (1 par defaut) ;
						// avec le lissage du deplacement, qui rabat la crete, m > 1 rend la montee de la ligne
						float64 aBorne = 1.0;
						if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_AMAX"))
							if (e[0])
								aBorne = NkCsLireReel(e);
						for (uint32 i = 0; i < nv; ++i) {
							if (formeCouApres && formeCouD <= 0.0)
								aF[i] *= lisse((0.55 - partF[i]) / 0.2);
							// ancien, garde (raison : AMAX absent rend ce calcul) : aF[i] = aF[i] > 1.0 ? 1.0 : aF[i];
							aF[i] = aF[i] > aBorne ? aBorne : aF[i];
						}
						// (20 h 20, addendum_16j_20h20) NK_CS_RIG_TRAPEZE_FORME_LISSE_D=<n> : n passes de Jacobi sur le
						// DEPLACEMENT (les montees voisines differentes aiguisaient la crete du trapeze), puis la porte
						// du cou et, avec NK_CS_RIG_TRAPEZE_FORME_S1_APRES=1, la retombee laterale sm((s1 - s)/0,2)
						// reappliquees (le lissage debordait sur le dessus de l'epaule, deja comprime par le bras :
						// A2). Absent : l'ancien calcul.
						int32 lisseD = 0;
						if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_LISSE_D"))
							if (e[0])
								lisseD = (int32)NkCsLireReel(e);
						const char *s1aEnv = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_S1_APRES");
						const bool s1Apres = s1aEnv && s1aEnv[0] == '1' && formeS1 > 0.0;
						NkVector<V3> dv, dT;
						dv.Resize(nv);
						for (uint32 i = 0; i < nv; ++i) {
							dv[i] = Fv(0.0, 0.0, 0.0);
							if (aF[i] <= 0.0 || pilote <= 0.0)
								continue;
							dv[i] = Mul(Sub(Appliquer(Mc, repos.p[i]), pose.p[i]), aF[i]);
							if (formeY)
								dv[i] = Fv(0.0, dv[i].y, 0.0);
						}
						if (lisseD > 0 && pilote > 0.0) {
							dT.Resize(nv);
							for (int32 it = 0; it < lisseD; ++it) {
								for (uint32 i = 0; i < nv; ++i) {
									dT[i] = Fv(0.0, 0.0, 0.0);
									totF[i] = 0.0;
								}
								for (uint32 f = 0; f < nTri; ++f)
									for (uint32 e = 0; e < 3u; ++e) {
										const uint32 x = repos.t[3u * f + e], y = repos.t[3u * f + (e + 1u) % 3u];
										if (x >= nv || y >= nv)
											continue;
										dT[x] = Add(dT[x], dv[y]);
										totF[x] += 1.0;
										dT[y] = Add(dT[y], dv[x]);
										totF[y] += 1.0;
									}
								for (uint32 i = 0; i < nv; ++i)
									if (totF[i] > 0.0)
										dv[i] = Add(Mul(dv[i], 0.5), Mul(dT[i], 0.5 / totF[i]));
							}
							// (20 h 55, lot -16k) NK_CS_RIG_TRAPEZE_FORME_S2=<s2> (+ _S2_L=<w>, 0,4) : le deplacement
							// lisse fois sm((s2 - s)/w). Raison : les plis neufs de k1 a l'avant de l'aisselle sont
							// tous au-dela de l'acromion (s 1,67-2,07, 6-7 cm de la tete humerale), atteints par les
							// deux lissages.
							float64 formeS2 = -1.0, formeS2L = 0.4;
							if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_S2"))
								if (e[0])
									formeS2 = NkCsLireReel(e);
							if (const char *e = env::GetEnvVar("NK_CS_RIG_TRAPEZE_FORME_S2_L"))
								if (e[0])
									formeS2L = NkCsLireReel(e);
							for (uint32 i = 0; i < nv; ++i) {
								float64 g = porteCou[i];
								const float64 s = (repos.p[i].x - sc.x) / dxF;
								if (s1Apres)
									g *= lisse((formeS1 - s) / 0.2);
								if (formeS2 > 0.0 && formeS2L > 0.0)
									g *= lisse((formeS2 - s) / formeS2L);
								dv[i] = Mul(dv[i], g);
							}
						}
						float64 aMax = 0.0, dMax = 0.0;
						for (uint32 i = 0; i < nv && pilote > 0.0; ++i) {
							// ancien, garde (raison : LISSE_D absent rend ce calcul ; le deplacement est maintenant dv)
							// : if (aF[i] <= 0.0) continue; V3 d = Mul(Sub(Appliquer(Mc, repos.p[i]), pose.p[i]),
							// aF[i]); if (formeY) d = Fv(0.0, d.y, 0.0);
							const V3 &d = dv[i];
							pose.p[i] = Add(pose.p[i], d);
							aMax = aF[i] > aMax ? aF[i] : aMax;
							const float64 l = math::NkSqrt(Len2(d));
							dMax = l > dMax ? l : dMax;
						}
						NkPrintfOutput("RIGTRAPEZEFORME %s k=%.3f angle_clav_deg=%.2f a_max=%.3f depl_max_cm=%.3f\n",
									   ps.nom, kForme, angClav / kRad, aMax, 100.0 * dMax);
					}
				}
				// (23/12 vers 22 h 15, lot -16L) NK_CS_RIG_MASSE=<A m> : LA MASSE DU TRAPEZE ET DU DELTOIDE, cote leve
				// (criteres_silhouette_photos.json, addendum_22h15). Les photos de Rodolf bras leve : la silhouette
				// part de la base du cou et monte dans le bras a hauteur du lobe de l'oreille ; le creux en V est
				// rempli par le trapeze contracte et le deltoide, bombes, plus la graisse chez le corpulent.
				// Deplacement VERTICAL d = A fc pilote b(s) zeta(z) h(y) : b(s) de s 0,25 a 0,6 puis retombe de 1,0 a
				// 1,4 ; zeta : |z - z acromion| de 5 a 10 cm ; h : de la ligne de la clavicule a 6 cm au-dessus (le
				// dessus monte plus que le fond : la masse s'epaissit) ; la porte du cou en distance (3 cm) ; pilote :
				// l'angle de la clavicule de 10 a 30 degres ; fc = sm((corp - 0,25)/0,75), corp = poids + (muscle -
				// 0,5) du .nkmh (NK_CS_RIG_MASSE_CORP=<c> le force) ; puis 8 passes de Jacobi sur le deplacement et la
				// porte du cou reappliquee. Absent : rien ne change.
				if (const char *ma = env::GetEnvVar("NK_CS_RIG_MASSE")) {
					const float64 aMasse = ma[0] ? NkCsLireReel(ma) : 0.0;
					float64 corp = (float64)per.global.macro[2] + ((float64)per.global.macro[3] - 0.5);
					if (const char *e = env::GetEnvVar("NK_CS_RIG_MASSE_CORP"))
						if (e[0])
							corp = NkCsLireReel(e);
					const int32 iClM = TrouverOs(S, "clavicle.L");
					if (aMasse != 0.0 && iClM >= 0 && S.bones[(uint32)iClM].headIndex >= 0 &&
						S.bones[(uint32)iClM].queueIndex >= 0) {
						auto lisseM = [](float64 u) {
							u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
							return u * u * (3.0 - 2.0 * u);
						};
						const math::NkVec3f &jsc = J[(uint32)S.bones[(uint32)iClM].headIndex];
						const math::NkVec3f &jac = J[(uint32)S.bones[(uint32)iClM].queueIndex];
						const V3 sc = Fv(0.1 * jsc.x, 0.1 * jsc.y, 0.1 * jsc.z);
						const V3 acr = Fv(0.1 * jac.x, 0.1 * jac.y, 0.1 * jac.z);
						const Rigide &Mc = M[(uint32)iClM];
						const float64 ax = Mc.r[7] - Mc.r[5], ay = Mc.r[2] - Mc.r[6], az = Mc.r[3] - Mc.r[1];
						const float64 angClav =
							math::NkAtan2(math::NkSqrt(ax * ax + ay * ay + az * az), Mc.r[0] + Mc.r[4] + Mc.r[8] - 1.0);
						const float64 pilote = lisseM((angClav / kRad - 10.0) / 20.0);
						const float64 fc = lisseM((corp - 0.25) / 0.75);
						const float64 dxM = acr.x - sc.x;
						if (pilote > 0.0 && fc > 0.0 && dxM > 1e-6) {
							const int32 iCouM[3] = {TrouverOs(S, "neck01"), TrouverOs(S, "neck02"),
													TrouverOs(S, "head")};
							NkVector<float64> totM, couM, porteM, nbM;
							NkVector<V3> dM, dTM;
							totM.Resize(nv);
							couM.Resize(nv);
							porteM.Resize(nv);
							nbM.Resize(nv);
							dM.Resize(nv);
							dTM.Resize(nv);
							for (uint32 i = 0; i < nv; ++i) {
								totM[i] = 0.0;
								couM[i] = 0.0;
								porteM[i] = 1.0;
							}
							for (uint32 b = 0; b < nos; ++b)
								for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
									totM[W.vertices[k]] += (float64)W.weight[k];
									if ((int32)b == iCouM[0] || (int32)b == iCouM[1] || (int32)b == iCouM[2])
										couM[W.vertices[k]] += (float64)W.weight[k];
								}
							NkVector<uint32> couIdxM;
							for (uint32 i = 0; i < nv; ++i)
								if (totM[i] > 0.0 && couM[i] > 0.5 * totM[i])
									couIdxM.PushBack(i);
							for (uint32 i = 0; i < nv; ++i) {
								dM[i] = Fv(0.0, 0.0, 0.0);
								const V3 &r = repos.p[i];
								const float64 s = (r.x - sc.x) / dxM;
								if (s <= 0.2 || s >= 1.45)
									continue;
								const float64 yLigne = sc.y + (s < 1.0 ? s : 1.0) * (acr.y - sc.y);
								const float64 dz = math::NkFabs(r.z - acr.z);
								const float64 f = lisseM((s - 0.25) / 0.35) * lisseM((1.4 - s) / 0.4) *
												  lisseM((0.10 - dz) / 0.05) * lisseM((r.y - yLigne) / 0.06);
								if (f <= 0.0)
									continue;
								float64 d2 = 0.03 * 0.03;
								for (uint32 j = 0; j < (uint32)couIdxM.Size(); ++j) {
									const float64 q = Len2(Sub(r, repos.p[couIdxM[j]]));
									d2 = q < d2 ? q : d2;
								}
								porteM[i] = lisseM(math::NkSqrt(d2) / 0.03);
								dM[i] = Fv(0.0, aMasse * fc * pilote * f * porteM[i], 0.0);
							}
							// la porte du cou pour tous les sommets proches (le lissage peut y porter du deplacement)
							for (uint32 i = 0; i < nv; ++i) {
								if (porteM[i] < 1.0)
									continue;
								const V3 &r = repos.p[i];
								if (r.x < sc.x - 0.05 || r.x > acr.x + 0.1)
									continue;
								float64 d2 = 0.03 * 0.03;
								for (uint32 j = 0; j < (uint32)couIdxM.Size(); ++j) {
									const float64 q = Len2(Sub(r, repos.p[couIdxM[j]]));
									d2 = q < d2 ? q : d2;
								}
								porteM[i] = lisseM(math::NkSqrt(d2) / 0.03);
							}
							const uint32 nTriM = (uint32)repos.t.Size() / 3u;
							for (int32 it = 0; it < 8; ++it) {
								for (uint32 i = 0; i < nv; ++i) {
									dTM[i] = Fv(0.0, 0.0, 0.0);
									nbM[i] = 0.0;
								}
								for (uint32 f = 0; f < nTriM; ++f)
									for (uint32 e = 0; e < 3u; ++e) {
										const uint32 x = repos.t[3u * f + e], y = repos.t[3u * f + (e + 1u) % 3u];
										if (x >= nv || y >= nv)
											continue;
										dTM[x] = Add(dTM[x], dM[y]);
										nbM[x] += 1.0;
										dTM[y] = Add(dTM[y], dM[x]);
										nbM[y] += 1.0;
									}
								for (uint32 i = 0; i < nv; ++i)
									if (nbM[i] > 0.0)
										dM[i] = Add(Mul(dM[i], 0.5), Mul(dTM[i], 0.5 / nbM[i]));
							}
							float64 dMaxM = 0.0;
							for (uint32 i = 0; i < nv; ++i) {
								dM[i] = Mul(dM[i], porteM[i]);
								pose.p[i] = Add(pose.p[i], dM[i]);
								const float64 l = math::NkSqrt(Len2(dM[i]));
								dMaxM = l > dMaxM ? l : dMaxM;
							}
							NkPrintfOutput("RIGMASSE %s A=%.3f corp=%.2f fc=%.3f angle_clav_deg=%.2f pilote=%.3f "
										   "depl_max_cm=%.3f\n",
										   ps.nom, aMasse, corp, fc, angClav / kRad, pilote, 100.0 * dMaxM);
						}
					}
				}
				// (23/12 vers 22 h 55, lot -16L, addendum_22h55) NK_CS_RIG_MASSE_CIBLE=1 : LA MASSE DEFINIE EN POSE PAR
				// LA SILHOUETTE. Raison : le point bas du creux est le dessus du deltoide que la ceinture amene contre
				// le cou (au repos s 1,85), hors d'une masse definie au repos. Reperes poses (memes definitions que
				// mesure_silhouette.py) : sommets de tete (part head > 0,5), sommet du crane, bord lateral, lobe, Ht.
				// Contour par tranche de 0,5 cm (corps hors tete) ; le bras est atteint ou le contour depasse lobe +
				// Ht/2. Cible : lobe - tau Ht du bord du cou au bord de la tete, puis la corde jusqu'au contour du bras
				// ; tau = 0,55 - 0,35 fc (fc : la corpulence, comme NK_CS_RIG_MASSE). Un sommet a moins de Dm sous le
				// contour monte de (cible - contour) sm((y - contour + Dm)/Dm) : le dessus entier, le fond moins (la
				// masse s'epaissit). Pilote : l'angle de la clavicule (10 a 30 deg) ; 8 passes de Jacobi ; porte du cou
				// en distance 1 cm (le pli doux du contact). Absent : rien ne change. ancien, garde (raison : m4
				// devient le defaut le 24/12 ; NK_CS_RIG_REGLAGE=d31 rend ce calcul) : if (const char *mc =
				// env::GetEnvVar("NK_CS_RIG_MASSE_CIBLE"))
				if (const char *mc = NkCsValeurRig("NK_CS_RIG_MASSE_CIBLE"))
					if (mc[0] == '1') {
						auto lisseC = [](float64 u) {
							u = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
							return u * u * (3.0 - 2.0 * u);
						};
						float64 corp = (float64)per.global.macro[2] + ((float64)per.global.macro[3] - 0.5);
						if (const char *e = env::GetEnvVar("NK_CS_RIG_MASSE_CORP"))
							if (e[0])
								corp = NkCsLireReel(e);
						float64 dm = 0.05;
						if (const char *e = env::GetEnvVar("NK_CS_RIG_MASSE_DM"))
							if (e[0])
								dm = NkCsLireReel(e);
						float64 porteC = 0.01;
						// ancien, garde (meme raison) : if (const char *e = env::GetEnvVar("NK_CS_RIG_MASSE_PORTE"))
						if (const char *e = NkCsValeurRig("NK_CS_RIG_MASSE_PORTE"))
							if (e[0])
								porteC = NkCsLireReel(e);
						const float64 fc = lisseC((corp - 0.25) / 0.75);
						const float64 tau = 0.55 - 0.35 * fc;
						const int32 iClC = TrouverOs(S, "clavicle.L");
						const int32 iTete = TrouverOs(S, "head");
						const int32 iN1 = TrouverOs(S, "neck01"), iN2 = TrouverOs(S, "neck02");
						float64 pilote = 0.0;
						if (iClC >= 0) {
							const Rigide &Mc = M[(uint32)iClC];
							const float64 ax = Mc.r[7] - Mc.r[5], ay = Mc.r[2] - Mc.r[6], az = Mc.r[3] - Mc.r[1];
							const float64 angClav = math::NkAtan2(math::NkSqrt(ax * ax + ay * ay + az * az),
																  Mc.r[0] + Mc.r[4] + Mc.r[8] - 1.0);
							pilote = lisseC((angClav / kRad - 10.0) / 20.0);
						}
						if (pilote > 0.0 && iTete >= 0 && iN1 >= 0 && S.bones[(uint32)iN1].headIndex >= 0) {
							NkVector<float64> totC, teteC, couC, nbC;
							NkVector<uint8> enT;
							NkVector<V3> dC, dTC;
							totC.Resize(nv);
							teteC.Resize(nv);
							couC.Resize(nv);
							nbC.Resize(nv);
							enT.Resize(nv);
							dC.Resize(nv);
							dTC.Resize(nv);
							for (uint32 i = 0; i < nv; ++i) {
								totC[i] = 0.0;
								teteC[i] = 0.0;
								couC[i] = 0.0;
								enT[i] = 0u;
								dC[i] = Fv(0.0, 0.0, 0.0);
							}
							const uint32 nTriC = (uint32)repos.t.Size() / 3u;
							for (uint32 k = 0; k < (uint32)repos.t.Size(); ++k)
								if (repos.t[k] < nv)
									enT[repos.t[k]] = 1u;
							for (uint32 b = 0; b < nos; ++b)
								for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
									const uint32 v = W.vertices[k];
									totC[v] += (float64)W.weight[k];
									if ((int32)b == iTete)
										teteC[v] += (float64)W.weight[k];
									if ((int32)b == iTete || (int32)b == iN1 || (int32)b == iN2)
										couC[v] += (float64)W.weight[k];
								}
							float64 haut = -9.0, xg = -9.0;
							for (uint32 i = 0; i < nv; ++i)
								if (enT[i] && totC[i] > 0.0 && teteC[i] > 0.5 * totC[i]) {
									haut = pose.p[i].y > haut ? pose.p[i].y : haut;
									xg = pose.p[i].x > xg ? pose.p[i].x : xg;
								}
							float64 lobe = 9.0;
							for (uint32 i = 0; i < nv; ++i)
								if (enT[i] && totC[i] > 0.0 && teteC[i] > 0.5 * totC[i] && pose.p[i].x > xg - 0.015)
									lobe = pose.p[i].y < lobe ? pose.p[i].y : lobe;
							const float64 ht = haut - lobe;
							const math::NkVec3f &jn = J[(uint32)S.bones[(uint32)iN1].headIndex];
							const float64 yCou = 0.1 * jn.y;
							float64 xCou = 0.0;
							for (uint32 i = 0; i < nv; ++i)
								if (enT[i] && totC[i] > 0.0 && couC[i] - teteC[i] > 0.5 * totC[i] &&
									math::NkFabs(pose.p[i].y - yCou) < 0.01 && pose.p[i].x > xCou)
									xCou = pose.p[i].x;
							// le contour hors tete, tranches de 0,5 cm sur x de 0 a 0,4 m
							const int32 nB = 80;
							float64 cont[80];
							for (int32 k = 0; k < nB; ++k)
								cont[k] = -9.0;
							auto tranche = [](float64 x) {
								// Corps de la fonction locale.
								return (int32)math::NkFloor(x / 0.005 + 0.5);
							};
							for (uint32 i = 0; i < nv; ++i) {
								if (!enT[i] || (totC[i] > 0.0 && teteC[i] > 0.5 * totC[i]))
									continue;
								const int32 k = tranche(pose.p[i].x);
								if (k >= 0 && k < nB && pose.p[i].y > cont[k])
									cont[k] = pose.p[i].y;
							}
							const int32 k0 = tranche(xCou), kg = tranche(xg);
							int32 ka = -1;
							for (int32 k = kg + 1; k < nB; ++k)
								if (cont[k] >= lobe + 0.5 * ht) {
									ka = k;
									break;
								}
							if (ht > 0.05 && ka > kg && k0 >= 0 && k0 <= kg) {
								float64 rempli[80];
								const float64 yT0 = lobe - tau * ht;
								for (int32 k = 0; k < nB; ++k) {
									rempli[k] = 0.0;
									if (k < k0 || k >= ka || cont[k] < -1.0)
										continue;
									const float64 yt =
										k <= kg ? yT0 : yT0 + (cont[ka] - yT0) * (float64)(k - kg) / (float64)(ka - kg);
									rempli[k] = yt > cont[k] ? yt - cont[k] : 0.0;
								}
								for (uint32 i = 0; i < nv; ++i) {
									if (!enT[i] || (totC[i] > 0.0 && teteC[i] > 0.5 * totC[i]))
										continue;
									const int32 k = tranche(pose.p[i].x);
									if (k < 0 || k >= nB || rempli[k] <= 0.0)
										continue;
									const float64 h = lisseC((pose.p[i].y - (cont[k] - dm)) / dm);
									dC[i] = Fv(0.0, pilote * rempli[k] * h, 0.0);
								}
								for (int32 it = 0; it < 8; ++it) {
									for (uint32 i = 0; i < nv; ++i) {
										dTC[i] = Fv(0.0, 0.0, 0.0);
										nbC[i] = 0.0;
									}
									for (uint32 f = 0; f < nTriC; ++f)
										for (uint32 e = 0; e < 3u; ++e) {
											const uint32 x = repos.t[3u * f + e], y = repos.t[3u * f + (e + 1u) % 3u];
											if (x >= nv || y >= nv)
												continue;
											dTC[x] = Add(dTC[x], dC[y]);
											nbC[x] += 1.0;
											dTC[y] = Add(dTC[y], dC[x]);
											nbC[y] += 1.0;
										}
									for (uint32 i = 0; i < nv; ++i)
										if (nbC[i] > 0.0)
											dC[i] = Add(Mul(dC[i], 0.5), Mul(dTC[i], 0.5 / nbC[i]));
								}
								NkVector<uint32> couIdxC;
								for (uint32 i = 0; i < nv; ++i)
									if (totC[i] > 0.0 && couC[i] > 0.5 * totC[i])
										couIdxC.PushBack(i);
								float64 dMaxC = 0.0;
								for (uint32 i = 0; i < nv; ++i) {
									if (dC[i].y == 0.0)
										continue;
									// (23 h 45) NK_CS_RIG_MASSE_PORTE=<m> : la porte du cou (1 cm), elargie pour un pli
									// plus doux ancien, garde (raison : MASSE_PORTE absent rend ce calcul) : 0.01 en
									// dur ci-dessous
									float64 d2 = porteC * porteC;
									for (uint32 j = 0; j < (uint32)couIdxC.Size(); ++j) {
										const float64 q = Len2(Sub(repos.p[i], repos.p[couIdxC[j]]));
										d2 = q < d2 ? q : d2;
									}
									dC[i] = Mul(dC[i], lisseC(math::NkSqrt(d2) / porteC));
									pose.p[i] = Add(pose.p[i], dC[i]);
									dMaxC = dC[i].y > dMaxC ? dC[i].y : dMaxC;
								}
								NkPrintfOutput("RIGMASSECIBLE %s corp=%.2f tau=%.3f ht_cm=%.2f lobe=%.4f "
											   "bas_avant_cm=%.2f depl_max_cm=%.3f\n",
											   ps.nom, corp, tau, 100.0 * ht, lobe, 100.0 * (lobe - cont[kg + 1]),
											   100.0 * dMaxC);
							}
						}
					}
				// (23/12 vers 22 h 35, lot -16M) NK_CS_RIG_PLI_RELACHE=<n> : un lissage correctif LOCAL, seulement la
				// ou un pli nait (comme le Corrective Smooth de Blender, borne aux plis). n passes ; a chaque passe,
				// toute arete interieure dont une extremite est a moins de R (0,18 m, _R) de la tete humerale au repos,
				// de diedre > theta en pose (50 deg, _SEUIL) et < 30 deg au repos, marque les 4 sommets de ses deux
				// triangles ; chaque sommet marque va a mi-chemin de la moyenne de ses voisins (Jacobi). Raison : les
				// plis neufs de z5 (l'avant de la racine du bras, la base du cou, le contact de rond_gras). Absent :
				// rien ne change. ancien, garde (raison : m4 devient le defaut le 24/12 ; NK_CS_RIG_REGLAGE=d31 rend ce
				// calcul) : if (const char *pr = env::GetEnvVar("NK_CS_RIG_PLI_RELACHE"))
				if (const char *pr = NkCsValeurRig("NK_CS_RIG_PLI_RELACHE"))
					if (pr[0]) {
						const int32 nPasses = (int32)NkCsLireReel(pr);
						float64 rPli = 0.18, seuilPli = 50.0;
						if (const char *e = env::GetEnvVar("NK_CS_RIG_PLI_RELACHE_R"))
							if (e[0])
								rPli = NkCsLireReel(e);
						if (const char *e = env::GetEnvVar("NK_CS_RIG_PLI_RELACHE_SEUIL"))
							if (e[0])
								seuilPli = NkCsLireReel(e);
						const int32 iUp = TrouverOs(S, "upperarm01.L");
						if (nPasses > 0 && iUp >= 0 && S.bones[(uint32)iUp].headIndex >= 0) {
							const math::NkVec3f &tup = J[(uint32)S.bones[(uint32)iUp].headIndex];
							const V3 ghP = Fv(0.1 * tup.x, 0.1 * tup.y, 0.1 * tup.z);
							const uint32 nTriP = (uint32)repos.t.Size() / 3u;
							// l'incidence sommet -> triangles (CSR)
							static NkVector<uint32> incDebut, incTri, incRemp;
							incDebut.Resize(nv + 1u);
							incRemp.Resize(nv);
							for (uint32 i = 0; i <= nv; ++i)
								incDebut[i] = 0u;
							for (uint32 k = 0; k < 3u * nTriP; ++k)
								if (repos.t[k] < nv)
									++incDebut[repos.t[k] + 1u];
							for (uint32 i = 0; i < nv; ++i)
								incDebut[i + 1u] += incDebut[i];
							incTri.Resize(incDebut[nv]);
							for (uint32 i = 0; i < nv; ++i)
								incRemp[i] = incDebut[i];
							for (uint32 f = 0; f < nTriP; ++f)
								for (uint32 e = 0; e < 3u; ++e) {
									const uint32 x = repos.t[3u * f + e];
									if (x < nv)
										incTri[incRemp[x]++] = f;
								}
							auto normaleTri = [&](const NkVector<V3> &P, uint32 f, V3 &n) {
								const V3 &a = P[repos.t[3u * f]], &b = P[repos.t[3u * f + 1u]],
										 &c = P[repos.t[3u * f + 2u]];
								n = Cross(Sub(b, a), Sub(c, a));
								const float64 l = math::NkSqrt(Len2(n));
								if (l < 1e-12)
									return false;
								n = Mul(n, 1.0 / l);
								return true;
							};
							const float64 cosSeuil = math::NkCos(seuilPli * kRad), cos30 = math::NkCos(30.0 * kRad);
							static NkVector<uint8> marque;
							static NkVector<V3> cibleP, sommeP, departP;
							static NkVector<float64> nbP;
							marque.Resize(nv);
							cibleP.Resize(nv);
							sommeP.Resize(nv);
							departP.Resize(nv);
							nbP.Resize(nv);
							for (uint32 i = 0; i < nv; ++i)
								departP[i] = pose.p[i];
							// (00 h 15, lot_16M_b) NK_CS_RIG_PLI_RELACHE_COU=1 : les sommets du cou (part neck01 +
							// neck02 + head > 0,5, la definition de K2) restent fixes ; ils restent voisins. Raison :
							// m2 bougeait le cou (K2 rouge a bras_cote_120). Absent : tous les sommets marques bougent
							// (le calcul de m2).
							static NkVector<uint8> couFixe;
							couFixe.Resize(nv);
							for (uint32 i = 0; i < nv; ++i)
								couFixe[i] = 0u;
							// ancien, garde (meme raison) : if (const char *e =
							// env::GetEnvVar("NK_CS_RIG_PLI_RELACHE_COU"))
							if (const char *e = NkCsValeurRig("NK_CS_RIG_PLI_RELACHE_COU"))
								if (e[0] == '1') {
									const int32 iTeteP = TrouverOs(S, "head");
									const int32 iN1P = TrouverOs(S, "neck01"), iN2P = TrouverOs(S, "neck02");
									static NkVector<float64> totP, couP;
									totP.Resize(nv);
									couP.Resize(nv);
									for (uint32 i = 0; i < nv; ++i) {
										totP[i] = 0.0;
										couP[i] = 0.0;
									}
									for (uint32 b = 0; b < nos; ++b)
										for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
											const uint32 v = W.vertices[k];
											totP[v] += (float64)W.weight[k];
											if ((int32)b == iTeteP || (int32)b == iN1P || (int32)b == iN2P)
												couP[v] += (float64)W.weight[k];
										}
									for (uint32 i = 0; i < nv; ++i)
										couFixe[i] = totP[i] > 0.0 && couP[i] > 0.5 * totP[i] ? 1u : 0u;
								}
							float64 deplMaxP = 0.0;
							uint32 marquesPremier = 0u, marquesDernier = 0u;
							for (int32 it = 0; it < nPasses; ++it) {
								uint32 nMarques = 0u;
								for (uint32 i = 0; i < nv; ++i)
									marque[i] = 0u;
								for (uint32 f = 0; f < nTriP; ++f)
									for (uint32 e = 0; e < 3u; ++e) {
										const uint32 x = repos.t[3u * f + e], y = repos.t[3u * f + (e + 1u) % 3u];
										if (x >= nv || y >= nv || Len2(Sub(repos.p[x], ghP)) > rPli * rPli)
											continue;
										// l'autre triangle de l'arete (x, y) ; chaque arete vue une fois (depuis f < g)
										uint32 g = nTriP;
										for (uint32 k = incDebut[x]; k < incDebut[x + 1u]; ++k) {
											const uint32 h = incTri[k];
											if (h != f && (repos.t[3u * h] == y || repos.t[3u * h + 1u] == y ||
														   repos.t[3u * h + 2u] == y)) {
												g = h;
												break;
											}
										}
										if (g >= nTriP || g < f)
											continue;
										V3 n1, n2, r1, r2;
										if (!normaleTri(pose.p, f, n1) || !normaleTri(pose.p, g, n2) ||
											!normaleTri(repos.p, f, r1) || !normaleTri(repos.p, g, r2))
											continue;
										if (Dot(n1, n2) < cosSeuil && Dot(r1, r2) > cos30)
											for (uint32 s = 0; s < 3u; ++s) {
												marque[repos.t[3u * f + s]] = 1u;
												marque[repos.t[3u * g + s]] = 1u;
											}
									}
								for (uint32 i = 0; i < nv; ++i) {
									sommeP[i] = Fv(0.0, 0.0, 0.0);
									nbP[i] = 0.0;
									nMarques += marque[i];
								}
								if (it == 0)
									marquesPremier = nMarques;
								marquesDernier = nMarques;
								if (nMarques == 0u)
									break;
								for (uint32 f = 0; f < nTriP; ++f)
									for (uint32 e = 0; e < 3u; ++e) {
										const uint32 x = repos.t[3u * f + e], y = repos.t[3u * f + (e + 1u) % 3u];
										if (x >= nv || y >= nv)
											continue;
										if (marque[x]) {
											sommeP[x] = Add(sommeP[x], pose.p[y]);
											nbP[x] += 1.0;
										}
										if (marque[y]) {
											sommeP[y] = Add(sommeP[y], pose.p[x]);
											nbP[y] += 1.0;
										}
									}
								for (uint32 i = 0; i < nv; ++i)
									cibleP[i] = marque[i] && !couFixe[i] && nbP[i] > 0.0
													? Add(Mul(pose.p[i], 0.5), Mul(sommeP[i], 0.5 / nbP[i]))
													: pose.p[i];
								for (uint32 i = 0; i < nv; ++i)
									pose.p[i] = cibleP[i];
							}
							for (uint32 i = 0; i < nv; ++i) {
								const float64 d = math::NkSqrt(Len2(Sub(pose.p[i], departP[i])));
								deplMaxP = d > deplMaxP ? d : deplMaxP;
							}
							NkPrintfOutput(
								"RIGPLI %s passes=%d marques_premiere=%u marques_derniere=%u depl_max_cm=%.3f\n",
								ps.nom, nPasses, marquesPremier, marquesDernier, 100.0 * deplMaxP);
						}
					}
				// (24/12, lot T2 du cou) NK_CS_RIG_COU_CORRECTIVE : la forme corrective du cou pilotee par
				// l'angle de la tete (m4 : allumee ; NK_CS_RIG_REGLAGE=d31, 0 ou vide : eteinte). Raison : tete
				// tournee, la peau du cou tourne plus devant (ponderee tete) que derriere (ponderee cou) et les bandes
				// se recouvrent (lot -17 : 62 contre 48 deg chez homme_carre). theta : l'angle de la rotation de head
				// relativement au parent de neck01 (axe k, pivot : la tete de head au repos) ; sous 0,5 deg rien n'est
				// calcule. Zone libre : les sommets ponderes cou ou tete, part head < _TETE (0,995) ; bords fixes : le
				// torse et le crane. phi, l'angle de chaque sommet autour de (pivot, k) dans le repere du parent, est
				// lisse sur le maillage (Jacobi, _PASSES 60, poids 1) ; chaque sommet libre tourne de w (phi lisse -
				// phi) autour de k, w = smoothstep(theta / 45 deg) : sa hauteur et son rayon sont gardes.
				if (const char *cc = NkCsValeurRig("NK_CS_RIG_COU_CORRECTIVE"))
					if (cc[0] == '1') {
						// ancien, garde (raison : PASSES=40 rend ce calcul ; banc74 : 60 passes a COU_F 1,0, 0 paire
						// neuve) : nPassesC = 40
						int32 nPassesC = 60;
						float64 seuilTeteC = 0.995;
						if (const char *e = env::GetEnvVar("NK_CS_RIG_COU_CORRECTIVE_PASSES"))
							if (e[0])
								nPassesC = (int32)NkCsLireReel(e);
						if (const char *e = env::GetEnvVar("NK_CS_RIG_COU_CORRECTIVE_TETE"))
							if (e[0])
								seuilTeteC = NkCsLireReel(e);
						const int32 iTeteC = TrouverOs(S, "head");
						const int32 iN1C = TrouverOs(S, "neck01"), iN2C = TrouverOs(S, "neck02"),
									iN3C = TrouverOs(S, "neck03");
						const int32 iParC = iN1C >= 0 ? S.bones[(uint32)iN1C].parentIndex : -1;
						if (iTeteC >= 0 && iParC >= 0 && S.bones[(uint32)iTeteC].headIndex >= 0) {
							const Rigide &Mp = M[(uint32)iParC];
							const Rigide &Mh = M[(uint32)iTeteC];
							// la rotation relative Rp^T Rh, son angle et son axe
							float64 rr[9];
							for (int32 i = 0; i < 3; ++i)
								for (int32 j = 0; j < 3; ++j)
									rr[3 * i + j] =
										Mp.r[i] * Mh.r[j] + Mp.r[3 + i] * Mh.r[3 + j] + Mp.r[6 + i] * Mh.r[6 + j];
							V3 kC = Fv(rr[7] - rr[5], rr[2] - rr[6], rr[3] - rr[1]);
							const float64 lk = math::NkSqrt(Len2(kC));
							const float64 thetaC = math::NkAtan2(0.5 * lk, 0.5 * (rr[0] + rr[4] + rr[8] - 1.0));
							if (thetaC >= 0.5 * kRad && lk > 1e-12) {
								kC = Mul(kC, 1.0 / lk);
								float64 uC = thetaC / (45.0 * kRad);
								uC = uC > 1.0 ? 1.0 : uC;
								const float64 wC = uC * uC * (3.0 - 2.0 * uC);
								const math::NkVec3f &jt = J[(uint32)S.bones[(uint32)iTeteC].headIndex];
								const V3 pivC = Fv(0.1 * jt.x, 0.1 * jt.y, 0.1 * jt.z);
								// les parts de poids : tete, cou (neck01 a neck03), total
								static NkVector<float64> totC, teteC, couC, phiC, phiS, phiT;
								static NkVector<uint8> libreC;
								static NkVector<V3> locC, radC;
								radC.Resize(nv);
								totC.Resize(nv);
								teteC.Resize(nv);
								couC.Resize(nv);
								phiC.Resize(nv);
								phiS.Resize(nv);
								phiT.Resize(nv);
								libreC.Resize(nv);
								locC.Resize(nv);
								for (uint32 i = 0; i < nv; ++i) {
									totC[i] = 0.0;
									teteC[i] = 0.0;
									couC[i] = 0.0;
								}
								// (addendum 1, 03 h 05) la part tete compte head ET sa descendance (machoire, yeux,
								// langue : rigides avec la tete) ; NK_CS_RIG_COU_CORRECTIVE_ENFANTS=0 rend le calcul
								// d'exe50 (head seul)
								bool enfantsC = true;
								if (const char *e = env::GetEnvVar("NK_CS_RIG_COU_CORRECTIVE_ENFANTS"))
									enfantsC = e[0] != '0';
								for (uint32 b = 0; b < nos; ++b) {
									// ancien, garde (raison : ENFANTS=0 rend ce calcul) : const bool dansTete =
									// (int32)b == iTeteC;
									bool dansTete = (int32)b == iTeteC;
									if (enfantsC)
										for (int32 a = S.bones[b].parentIndex; a >= 0 && !dansTete;
											 a = S.bones[(uint32)a].parentIndex)
											dansTete = a == iTeteC;
									for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
										const uint32 v = W.vertices[k];
										totC[v] += (float64)W.weight[k];
										if (dansTete)
											teteC[v] += (float64)W.weight[k];
										else if ((int32)b == iN1C || (int32)b == iN2C || (int32)b == iN3C)
											couC[v] += (float64)W.weight[k];
									}
								}
								// l'angle de chaque sommet autour de (pivC, kC), la pose ramenee dans le repere du
								// parent
								uint32 nLibres = 0u;
								for (uint32 i = 0; i < nv; ++i) {
									const V3 d = Sub(pose.p[i], Fv(Mp.t[0], Mp.t[1], Mp.t[2]));
									const V3 q = Fv(Mp.r[0] * d.x + Mp.r[3] * d.y + Mp.r[6] * d.z,
													Mp.r[1] * d.x + Mp.r[4] * d.y + Mp.r[7] * d.z,
													Mp.r[2] * d.x + Mp.r[5] * d.y + Mp.r[8] * d.z);
									locC[i] = q;
									V3 rr0 = Sub(repos.p[i], pivC);
									rr0 = Sub(rr0, Mul(kC, Dot(rr0, kC)));
									V3 rp0 = Sub(q, pivC);
									rp0 = Sub(rp0, Mul(kC, Dot(rp0, kC)));
									phiC[i] = math::NkAtan2(Dot(kC, Cross(rr0, rp0)), Dot(rr0, rp0));
									phiS[i] = phiC[i];
									radC[i] = rr0;
									const bool libre = totC[i] > 0.0 && teteC[i] + couC[i] > 0.01 * totC[i] &&
													   teteC[i] < seuilTeteC * totC[i] && Len2(rr0) > 0.005 * 0.005 &&
													   Len2(rp0) > 0.005 * 0.005;
									libreC[i] = libre ? 1u : 0u;
									nLibres += libre ? 1u : 0u;
								}
								// les voisins (CSR), depuis les triangles du repos
								static NkVector<uint32> adjDebut, adjListe, adjRemp;
								const uint32 nTriC = (uint32)repos.t.Size() / 3u;
								adjDebut.Resize(nv + 1u);
								adjRemp.Resize(nv);
								for (uint32 i = 0; i <= nv; ++i)
									adjDebut[i] = 0u;
								for (uint32 k = 0; k < 3u * nTriC; ++k)
									if (repos.t[k] < nv)
										adjDebut[repos.t[k] + 1u] += 2u;
								for (uint32 i = 0; i < nv; ++i)
									adjDebut[i + 1u] += adjDebut[i];
								adjListe.Resize(adjDebut[nv]);
								for (uint32 i = 0; i < nv; ++i)
									adjRemp[i] = adjDebut[i];
								for (uint32 f = 0; f < nTriC; ++f)
									for (uint32 e = 0; e < 3u; ++e) {
										const uint32 x = repos.t[3u * f + e];
										const uint32 y = repos.t[3u * f + (e + 1u) % 3u];
										const uint32 z = repos.t[3u * f + (e + 2u) % 3u];
										if (x >= nv || y >= nv || z >= nv)
											continue;
										adjListe[adjRemp[x]++] = y;
										adjListe[adjRemp[x]++] = z;
									}
								// (addendum 2, 03 h 14) NK_CS_RIG_COU_CORRECTIVE_ANNEAU=1 (eteint par defaut depuis
								// l'addendum 5) : le poids d'une arete est le carre de sa part azimutale (k x rayon du
								// sommet, au repos) : phi se lisse le long des anneaux, pas vers la machoire ; 0 rend
								// le calcul d'exe51 (poids 1) (addendum 5) les anneaux seuls sont REFUTES (banc70 :
								// pire) : eteints par defaut ; ANNEAU=1 rend exe52 ancien, garde (raison : ANNEAU=1
								// rend ce calcul) : bool anneauC = true; ... anneauC = e[0] != '0';
								bool anneauC = false;
								if (const char *e = env::GetEnvVar("NK_CS_RIG_COU_CORRECTIVE_ANNEAU"))
									anneauC = e[0] == '1';
								static NkVector<float64> adjPoids;
								adjPoids.Resize(adjListe.Size());
								for (uint32 i = 0; i < nv; ++i) {
									V3 eps = Cross(kC, radC[i]);
									const float64 le = math::NkSqrt(Len2(eps));
									if (le > 1e-12)
										eps = Mul(eps, 1.0 / le);
									for (uint32 k = adjDebut[i]; k < adjRemp[i]; ++k) {
										const V3 d = Sub(repos.p[adjListe[k]], repos.p[i]);
										const float64 l2 = Len2(d);
										const float64 dt = Dot(d, eps);
										adjPoids[k] = !anneauC ? 1.0 : (le > 1e-12 && l2 > 1e-18 ? dt * dt / l2 : 0.0);
									}
								}
								for (int32 it = 0; it < nPassesC; ++it) {
									for (uint32 i = 0; i < nv; ++i) {
										phiT[i] = phiS[i];
										if (!libreC[i] || adjRemp[i] == adjDebut[i])
											continue;
										// ancien, garde (raison : ANNEAU=0 rend ce calcul, poids 1) : s += phiS[j] ;
										// phiT = s / n
										float64 s = 0.0, sp = 0.0;
										for (uint32 k = adjDebut[i]; k < adjRemp[i]; ++k) {
											s += adjPoids[k] * phiS[adjListe[k]];
											sp += adjPoids[k];
										}
										if (sp > 1e-12)
											phiT[i] = s / sp;
									}
									for (uint32 i = 0; i < nv; ++i)
										phiS[i] = phiT[i];
								}
								float64 dphiMax = 0.0, deplMaxC = 0.0;
								for (uint32 i = 0; i < nv; ++i) {
									if (!libreC[i])
										continue;
									const float64 dphi = wC * (phiS[i] - phiC[i]);
									if (dphi == 0.0)
										continue;
									dphiMax = math::NkFabs(dphi) > dphiMax ? math::NkFabs(dphi) : dphiMax;
									const V3 q2 = Appliquer(Rotation(kC, dphi, pivC), locC[i]);
									const V3 p2 = Appliquer(Mp, q2);
									const float64 d = math::NkSqrt(Len2(Sub(p2, pose.p[i])));
									deplMaxC = d > deplMaxC ? d : deplMaxC;
									pose.p[i] = p2;
								}
								NkPrintfOutput("RIGCOUCORR %s theta_deg=%.3f w=%.4f libres=%u passes=%d "
											   "dphi_max_deg=%.3f depl_max_cm=%.3f\n",
											   ps.nom, thetaC / kRad, wC, nLibres, nPassesC, dphiMax / kRad,
											   100.0 * deplMaxC);
							}
						}
					}
				// (23/12, lot -16c suite) le maillage plus fin dans le creux : un sommet neuf est pose avec la matrice
				// de melange moyenne de ses parents (le LBS normalise, aide comprise, des poids interpoles) appliquee a
				// son repos, plus la moyenne des ecarts correctifs de ses parents (DQS, epaule, aisselle : la pose
				// finale moins ce LBS) ; les sommets d'origine gardent leur pose. Puis la forme du creux, sur le
				// maillage fin.
				static Maillage poseFine;
				if (raffine && raf.nv0 == nv) {
					static NkVector<Rigide> Bm;
					static NkVector<V3> ecart;
					Bm.Resize(nv);
					ecart.Resize(nv);
					for (uint32 i = 0; i < nv; ++i)
						if (raf.parent[i]) {
							for (int32 j = 0; j < 9; ++j)
								Bm[i].r[j] = 0.0;
							for (int32 j = 0; j < 3; ++j)
								Bm[i].t[j] = 0.0;
						}
					for (uint32 b = 0; b < nos; ++b) {
						uint32 bt = b;
						if (echanger && (int32)b == ia)
							bt = (uint32)ib;
						else if (echanger && (int32)b == ib)
							bt = (uint32)ia;
						for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
							const uint32 v = W.vertices[k];
							if (!raf.parent[v])
								continue;
							const float64 f = (float64)W.weight[k] * facteurAide(b, v);
							for (int32 j = 0; j < 9; ++j)
								Bm[v].r[j] += f * M[bt].r[j];
							for (int32 j = 0; j < 3; ++j)
								Bm[v].t[j] += f * M[bt].t[j];
						}
					}
					for (uint32 i = 0; i < nv; ++i) {
						if (!raf.parent[i])
							continue;
						if (coteAide[i]) {
							const Rigide &H = Haide[coteAide[i] - 1u];
							const float64 f = (hAide[i] * echelleAide[coteAide[i] - 1u]) * wsum[i];
							for (int32 j = 0; j < 9; ++j)
								Bm[i].r[j] += f * H.r[j];
							for (int32 j = 0; j < 3; ++j)
								Bm[i].t[j] += f * H.t[j];
						}
						if (wsum[i] > 0.0) {
							for (int32 j = 0; j < 9; ++j)
								Bm[i].r[j] /= wsum[i];
							for (int32 j = 0; j < 3; ++j)
								Bm[i].t[j] /= wsum[i];
						} else
							Bm[i] = Rigide{};
						ecart[i] = Sub(pose.p[i], Appliquer(Bm[i], repos.p[i]));
					}
					const uint32 nFin = (uint32)raf.repos.p.Size();
					poseFine.p.Resize(nFin);
					for (uint32 i = 0; i < nv; ++i)
						poseFine.p[i] = pose.p[i];
					for (uint32 i = nv; i < nFin; ++i) {
						const uint32 sn = i - nv;
						const uint32 p0 = raf.parDebut[sn], p1 = raf.parDebut[sn + 1u];
						Rigide Bmoy;
						for (int32 j = 0; j < 9; ++j)
							Bmoy.r[j] = 0.0;
						V3 em = Fv(0.0, 0.0, 0.0);
						const float64 inv = 1.0 / (float64)(p1 - p0);
						for (uint32 j = p0; j < p1; ++j) {
							const uint32 v = raf.parListe[j];
							for (int32 q = 0; q < 9; ++q)
								Bmoy.r[q] += inv * Bm[v].r[q];
							for (int32 q = 0; q < 3; ++q)
								Bmoy.t[q] += inv * Bm[v].t[q];
							em = Add(em, Mul(ecart[v], inv));
						}
						poseFine.p[i] = Add(Appliquer(Bmoy, raf.repos.p[i]), em);
						if (raffineMuter)
							poseFine.p[i] = Add(poseFine.p[i], Fv(0.0, 0.02, 0.0));
					}
					poseFine.faceDebut.Resize(0u);
					poseFine.faceSommets.Resize(0u);
					poseFine.t = raf.repos.t;
					for (int32 c = 0; c < 2; ++c) {
						if (creux == 0.0 || wcCote[c] <= 0.0)
							continue;
						const float64 dCr = AppliquerCorrCreux(corrCreuxFin[c], creux, wcCote[c], creuxIt, creuxGlisse,
															   raf.repos, poseFine);
						if (dCr > 0.0)
							NkPrintfOutput("RIGCREUXPOSE %s cote=%d theta_deg=%.2f w=%.4f depl_max_cm=%.3f fin\n",
										   ps.nom, c, thCote[c], wcCote[c], 100.0 * dCr);
					}
				}
				// (23/12, lot -16g) les contre-epreuves de G2 local (criteres_g2_local.json), sans effet si absentes.
				// NK_CS_RIG_TEST_RIGIDE=<deg> : toute la forme posee, les os et les aides tournes rigidement autour de
				// l'axe x passant par la tete humerale posee (une rotation rigide pure ne retourne rien localement).
				if (const char *e = env::GetEnvVar("NK_CS_RIG_TEST_RIGIDE")) {
					const float64 deg = e[0] ? NkCsLireReel(e) : 0.0;
					if (deg != 0.0 && cible >= 0) {
						const Rigide rt = Rotation(Fv(1.0, 0.0, 0.0), deg * kRad, Appliquer(M[(uint32)cible], tete));
						for (uint32 i = 0; i < nv; ++i)
							pose.p[i] = Appliquer(rt, pose.p[i]);
						for (uint32 b = 0; b < nos; ++b)
							M[b] = Composer(rt, M[b]);
						for (uint32 c = 0; c < 2u; ++c)
							Haide[c] = Composer(rt, Haide[c]);
						NkPrintfOutput("RIGTEST %s rigide_deg=%.1f\n", ps.nom, deg);
					}
				}
				// NK_CS_RIG_TEST_RETOURNE=<rayon m> : la piece de peau (rayon au repos) autour du sommet le plus proche
				// de la tete humerale moins 12 cm en y, retournee par un miroir le long d'une tangente (un vrai
				// retournement local)
				if (const char *e = env::GetEnvVar("NK_CS_RIG_TEST_RETOURNE")) {
					const float64 rayon = e[0] ? NkCsLireReel(e) : 0.0;
					if (rayon > 0.0 && nv > 0u) {
						const V3 vise = Fv(tete.x, tete.y - 0.12, tete.z);
						uint32 iC = 0u;
						float64 dMin = 1e30;
						for (uint32 i = 0; i < nv; ++i) {
							const float64 d2 = Len2(Sub(repos.p[i], vise));
							if (d2 < dMin) {
								dMin = d2;
								iC = i;
							}
						}
						const float64 r2 = rayon * rayon;
						V3 nc = Fv(0.0, 0.0, 0.0);
						for (uint32 i = 0; i < repos.NbTri(); ++i) {
							bool dedans = true;
							for (uint32 k = 0; k < 3u; ++k)
								dedans = dedans && Len2(Sub(repos.p[repos.t[3u * i + k]], repos.p[iC])) < r2;
							if (dedans)
								nc = Add(nc, Normale(pose, i));
						}
						V3 dir = Cross(nc, Fv(0.0, 1.0, 0.0));
						if (Len2(dir) < 1e-6 * Len2(nc))
							dir = Cross(nc, Fv(1.0, 0.0, 0.0));
						if (Len2(dir) > 1e-24) {
							dir = Mul(dir, 1.0 / math::NkSqrt(Len2(dir)));
							const V3 centre = pose.p[iC];
							uint32 nMiroir = 0u;
							for (uint32 i = 0; i < nv; ++i)
								if (Len2(Sub(repos.p[i], repos.p[iC])) < r2) {
									pose.p[i] = Sub(pose.p[i], Mul(dir, 2.0 * Dot(Sub(pose.p[i], centre), dir)));
									++nMiroir;
								}
							NkPrintfOutput("RIGTEST %s retourne_rayon=%.3f sommets=%u\n", ps.nom, rayon, nMiroir);
						}
					}
				}
				// (23/12, lot -16h) NK_CS_RIG_TEST_ETIRE=<m> : la contre-epreuve de G1 (criteres_g1_g2_strict.json) ;
				// le sommet le plus proche de la tete humerale moins 12 cm en y est deplace de <m> vers l'exterieur (x
				// du cote du bras)
				if (const char *e = env::GetEnvVar("NK_CS_RIG_TEST_ETIRE")) {
					const float64 depl = e[0] ? NkCsLireReel(e) : 0.0;
					if (depl != 0.0 && nv > 0u) {
						const V3 vise = Fv(tete.x, tete.y - 0.12, tete.z);
						uint32 iC = 0u;
						float64 dMin = 1e30;
						// (18 h 40) parmi les sommets du CORPS seulement : le plus proche etait chez trois corps un
						// sommet d'aide hors des triangles du corps (17044, 17785, 17267), l'epreuve ne mordait pas
						for (uint32 i = 0; i < nv; ++i) {
							const float64 d2 = Len2(Sub(repos.p[i], vise));
							if (dansCorps[i] && d2 < dMin) {
								dMin = d2;
								iC = i;
							}
						}
						pose.p[iC] = Add(pose.p[iC], Fv(tete.x >= 0.0 ? depl : -depl, 0.0, 0.0));
						NkPrintfOutput("RIGTEST %s etire_m=%.3f sommet=%u\n", ps.nom, depl, iC);
					}
				}
				// (06/12) NK_CS_RIG_POSES=<prefixe> : la forme posee (metres, triangles du corps) dans
				// <prefixe>_<pose>.obj, pour la planche avant/apres (rien d'autre ne change ; le repos est la pose a 0
				// degre)
				if (const char *prefixe = env::GetEnvVar("NK_CS_RIG_POSES")) {
					// ancien, garde (raison : le maillage fin s'ecrit a sa place quand il existe) :
					// if (prefixe[0])
					// 	EcrireObjPose(prefixe, ps.nom, pose);
					const bool fin = raffine && raf.nv0 == nv;
					if (prefixe[0])
						EcrireObjPose(prefixe, ps.nom, fin ? poseFine : pose);
					// (lot -16c suite) le contour de chaque triangle d'origine dans le maillage fin, une fois par
					// course
					static bool contourEcrit = false;
					if (prefixe[0] && fin && !contourEcrit) {
						contourEcrit = true;
						char cheminC[700];
						NkSnprintf(cheminC, sizeof(cheminC), "%s_contours.txt", prefixe);
						NkString tc;
						char lc[64];
						for (usize f = 0; f + 1u < raf.conDebut.Size(); ++f) {
							tc.Append("c");
							for (uint32 j = raf.conDebut[f]; j < raf.conDebut[f + 1u]; ++j) {
								NkSnprintf(lc, sizeof(lc), " %u", raf.conListe[j]);
								tc.Append(lc);
							}
							tc.Append("\n");
						}
						NkFile fc(cheminC, NkFileMode::NK_FileMode_Write_Binary);
						if (fc.IsOpen()) {
							fc.Write(tc.Data(), tc.Length());
							fc.Close();
						}
					}
					// (06/12) avec NK_CS_RIG_POIDS=1 : les os poses dans <prefixe>_<pose>.os.txt
					// (« o <nom> r0..r8 t0..t2 », metres), pour porter la tete humerale et le coude sans supposer
					// l'avant-bras rigide avec l'humerus (le coude tendu)
					const char *pp = env::GetEnvVar("NK_CS_RIG_POIDS");
					if (prefixe[0] && pp && pp[0] == '1') {
						char chemin[700];
						NkSnprintf(chemin, sizeof(chemin), "%s_%s.os.txt", prefixe, ps.nom);
						NkString t;
						char l[400];
						for (uint32 b = 0; b < nos; ++b) {
							const Rigide &m = M[b];
							NkSnprintf(l, sizeof(l),
									   "o %s %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f\n",
									   S.bones[b].name.Data(), m.r[0], m.r[1], m.r[2], m.r[3], m.r[4], m.r[5], m.r[6],
									   m.r[7], m.r[8], m.t[0], m.t[1], m.t[2]);
							t.Append(l);
						}
						NkFile fs(chemin, NkFileMode::NK_FileMode_Write_Binary);
						if (fs.IsOpen()) {
							fs.Write(t.Data(), t.Length());
							fs.Close();
						}
					}
				}
				// (06/12) la rotation LOCALE de chaque sommet : le melange lineaire des rotations de
				// ses os (meme ponderation que le skinning). Une face est « retournee localement » si sa normale posee
				// s'oppose (cosinus < -0,01) a sa normale de repos tournee par la moyenne des rotations de ses 3
				// sommets : le bras tourne rigidement de 160 deg n'est pas un retournement, l'aisselle qui se replie
				// l'est.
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
					for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k) {
						const uint32 v = W.vertices[k];
						const float64 w = wsum[v] > 0.0 ? (float64)W.weight[k] * facteurAide(b, v) / wsum[v] : 0.0;
						for (uint32 c = 0; c < 9u; ++c)
							rotV[9u * v + c] += w * M[bt].r[c];
					}
				}
				// (06/12) la rotation de l'aide, meme ponderation que le skinning
				for (uint32 i = 0; i < nv; ++i)
					if (coteAide[i])
						for (uint32 c = 0; c < 9u; ++c)
							rotV[9u * i + c] +=
								(hAide[i] * echelleAide[coteAide[i] - 1u]) * Haide[coteAide[i] - 1u].r[c];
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
					// (06/12) compte DETERMINISTE. L'ancien test `Dot(n0, n1) < 0.0` comptait une
					// face tournee RIGIDEMENT de 90 deg (genou, coude : cosinus -0,000) selon le dernier chiffre de
					// l'arrondi. Le seuil fixe est celui de la planche (planche_rig.py, cos_max) : cosinus < -0,01,
					// soit plus de 90,57 deg (affiche 90,6). Une normale posee nulle (face ecrasee) donne 0 < 0 : non
					// comptee, comme avant. NK_CS_RIG_COS0=1 rend l'ancien test (la mutation de la contre-epreuve).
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
						const V3 ne =
							Fv(r[0] * n0.x + r[1] * n0.y + r[2] * n0.z, r[3] * n0.x + r[4] * n0.y + r[5] * n0.z,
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
				NkPrintfOutput("RIG %s retournees=%u part_retournees=%.5f etirement_max=%.4f volume_rel=%.5f "
							   "auto_intersections=%u nouvelles=%d queue_m=%.3f,%.3f,%.3f->%.3f,%.3f,%.3f\n",
							   ps.nom, retournees, repos.NbTri() ? (float64)retournees / (float64)repos.NbTri() : 0.0,
							   etirement, vol0 != 0.0 ? Volume(pose) / vol0 - 1.0 : 0.0, ai, (int)ai - (int)ai0,
							   queue.x, queue.y, queue.z, qp.x, qp.y, qp.z);
				// (06/12) les retournees LOCALES (ligne a part : les lecteurs de la ligne RIG ne
				// changent pas) et, avec NK_CS_RIG_POSES, leurs indices dans <prefixe>_<pose>.rouges pour la planche
				NkPrintfOutput("RIGLOC %s retournees_locales=%u\n", ps.nom, (uint32)rougesLoc.Size());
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
						NkFile fs(chemin, NkFileMode::NK_FileMode_Write_Binary);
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
				// (06/12) RG3 de criteres_rig.json : a plus de 12 cm de la tete de l'os tourne, le plus
				// grand ecart de la part du sous-arbre entre les poids lisses et les poids bruts (0 sous
				// NK_CS_RIG_ANCIEN)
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
							x = S.bones[(uint32)x].parentIndex;
						}
						for (uint32 k = P.start[b]; k < P.start[b + 1u]; ++k) {
							w0[P.vertices[k]] += (float64)P.weight[k];
							if (dedans)
								p0[P.vertices[k]] += (float64)P.weight[k];
						}
						if (dedans)
							for (uint32 k = W.start[b]; k < W.start[b + 1u]; ++k)
								p1[W.vertices[k]] += (float64)W.weight[k];
					}
					for (uint32 i = 0; i < nv; ++i) {
						if (!dansCorps[i] || w0[i] <= 0.0 || wsum[i] <= 0.0 ||
							Len2(Sub(repos.p[i], tete)) <= 0.12 * 0.12)
							continue;
						const float64 e = math::NkFabs(p1[i] / wsum[i] - p0[i] / w0[i]);
						if (e > rigidite)
							rigidite = e;
					}
				}
				NkPrintfOutput(
					"RIG %s_detail angle_deg=%.4f tete_m=%.3f,%.3f,%.3f pire_m=%.3f,%.3f,%.3f rigidite_12cm=%.4f\n",
					ps.nom, ang * 180.0 / 3.14159265358979323846, tete.x, tete.y, tete.z, ouPire.x, ouPire.y, ouPire.z,
					rigidite);
				pireEtirement = Max2(pireEtirement, etirement);
				if (retournees > pireRetournees)
					pireRetournees = retournees;
			}
			NkPrintfOutput("RIG pire etirement_max=%.4f retournees_max=%u\n", pireEtirement, pireRetournees);
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
