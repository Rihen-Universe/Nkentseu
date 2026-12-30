// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkMeshNettoyage.cpp
// @Brief   Points isoles (SOR), lissage qui garde les aretes (filtrage bilateral
//          des normales), projection MLS. Voir NkMeshNettoyage.h.
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
#include "NKRenderer/Mesh/NkMeshNettoyage.h"

#include <math.h>

namespace nkentseu {
	namespace renderer {

		namespace {

			// ── Petites operations sur les champs, sans dependre des methodes du type ──
			inline NkVec3f V(float32 x, float32 y, float32 z) {
				NkVec3f r;
				r.x = x;
				r.y = y;
				r.z = z;
				return r;
			}

			inline NkVec3f Sub(const NkVec3f &a, const NkVec3f &b) {
				return V(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			inline float32 Dot(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			inline float32 D2(const NkVec3f &a, const NkVec3f &b) {
				const float32 dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
				return dx * dx + dy * dy + dz * dz;
			}

			// ── GRILLE SPATIALE DENSE, TRI PAR CASE (O(N)) ─────────────────────────
			// Les points d'une case sont contigus dans `ordre` : debut[c] .. debut[c+1].
			// ⚠️ LE NOMBRE DE CASES EST BORNE (au plus ~2N + 64) : une boite tres plate
			//    ou un point perdu tres loin agrandit la case au lieu d'exploser la
			//    memoire. C'est la case qui s'adapte, jamais le budget.
			struct NkCellGrid {
					const NkVec3f *p = nullptr;
					uint32 n = 0;
					float32 s = 1.f, inv = 1.f;
					float32 mx = 0.f, my = 0.f, mz = 0.f;
					int32 nx = 1, ny = 1, nz = 1;
					NkVector<uint32> begin, order;

					int32 Key(float32 v, float32 m, int32 nmax) const {
						int32 c = (int32)((v - m) * inv);
						if (c < 0)
							c = 0;
						if (c >= nmax)
							c = nmax - 1;
						return c;
					}

					uint32 Case(int32 x, int32 y, int32 z) const {
						return (uint32)x + (uint32)nx * ((uint32)y + (uint32)ny * (uint32)z);
					}

					// `taille` <= 0 : taille choisie pour ~1 point par case en volume.
					// `parPoint` : budget de cases par point (au plus parPoint x N + 64).
					void Build(const NkVec3f *pts, uint32 cnt, float32 size, float64 parPoint = 2.0) {
						p = pts;
						n = cnt;
						float32 Mx = pts[0].x, My = pts[0].y, Mz = pts[0].z;
						mx = Mx;
						my = My;
						mz = Mz;
						for (uint32 i = 1; i < cnt; ++i) {
							if (pts[i].x < mx)
								mx = pts[i].x;
							if (pts[i].y < my)
								my = pts[i].y;
							if (pts[i].z < mz)
								mz = pts[i].z;
							if (pts[i].x > Mx)
								Mx = pts[i].x;
							if (pts[i].y > My)
								My = pts[i].y;
							if (pts[i].z > Mz)
								Mz = pts[i].z;
						}
						const float32 ex = Mx - mx, ey = My - my, ez = Mz - mz;
						float32 emax = ex;
						if (ey > emax)
							emax = ey;
						if (ez > emax)
							emax = ez;
						if (emax <= 0.f)
							emax = 1.f;
						const float32 floorValue = emax * 1e-6f;
						if (size <= 0.f) {
							const float32 vol = (ex > floorValue ? ex : floorValue) *
												(ey > floorValue ? ey : floorValue) *
												(ez > floorValue ? ez : floorValue);
							size = cbrtf(vol / (float32)(cnt > 0 ? cnt : 1));
						}
						if (size < floorValue)
							size = floorValue;
						const float64 budget = parPoint * (float64)cnt + 64.0;
						for (;;) {
							const float64 cx = (float64)(int64)(ex / size) + 1.0;
							const float64 cy = (float64)(int64)(ey / size) + 1.0;
							const float64 cz = (float64)(int64)(ez / size) + 1.0;
							if (cx * cy * cz <= budget) {
								nx = (int32)cx;
								ny = (int32)cy;
								nz = (int32)cz;
								break;
							}
							size *= 1.25f;
						}
						s = size;
						inv = 1.f / size;
						const uint32 nc = (uint32)nx * (uint32)ny * (uint32)nz;
						begin.Resize(nc + 1u);
						for (uint32 c = 0; c <= nc; ++c)
							begin[c] = 0;
						NkVector<uint32> caseDe;
						caseDe.Resize(cnt);
						for (uint32 i = 0; i < cnt; ++i) {
							const uint32 c = Case(Key(pts[i].x, mx, nx), Key(pts[i].y, my, ny), Key(pts[i].z, mz, nz));
							caseDe[i] = c;
							++begin[c + 1u];
						}
						for (uint32 c = 0; c < nc; ++c)
							begin[c + 1u] += begin[c];
						order.Resize(cnt);
						NkVector<uint32> rempli;
						rempli.Resize(nc);
						for (uint32 c = 0; c < nc; ++c)
							rempli[c] = begin[c];
						for (uint32 i = 0; i < cnt; ++i)
							order[rempli[caseDe[i]]++] = i;
					}

					// Points par case OCCUPEE. Un nuage de SURFACE dans une case taillee
					// pour le volume en met ~9 : la recherche visite alors ~130 points pour
					// en garder 16. Mesure 18/11 : 100 k points, 1338 ms pour deux passes.
					float32 Occupation() const {
						uint32 occ = 0;
						const uint32 nc = (uint32)begin.Size() - 1u;
						for (uint32 c = 0; c < nc; ++c)
							if (begin[c + 1u] > begin[c])
								++occ;
						return occ ? (float32)n / (float32)occ : 0.f;
					}

					// Grille pour les k plus proches voisins. La recherche s'arrete apres la
					// couronne 1 des que la case vaut la distance au k-ieme (d_k) : on visite
					// alors une boite de 3 d_k, le minimum. d_k s'estime sur une premiere grille
					// (taille de volume s0, m points par case occupee) en lisant le nuage comme
					// une SURFACE : rho ~ m / s0^2, d_k = sqrt(k / (pi rho)). Pour un nuage
					// volumique, l'estimation est plus grande que d_k : la couronne 1 suffit
					// encore. (Premier essai : viser ~2 points par case -> case < d_k, couronne
					// 2 et 125 cases par requete : plus lent, mesure 18/11.)
					void BuildKnn(const NkVec3f *pts, uint32 cnt, uint32 k) {
						Build(pts, cnt, 0.f, 8.0);
						const float32 occ = Occupation();
						if (occ > 0.f)
							Build(pts, cnt, 1.1f * s * sqrtf((float32)k / (3.14159265f * occ)), 8.0);
					}

					// Les k plus proches voisins de `q` (indice `soi` EXCLU), distances au
					// CARRE triees croissantes dans d2[0..rendu). Parcours par COURONNES :
					// apres la couronne r, tout point non visite est a >= r.s de q (q est
					// dans la case centrale) ; on s'arrete des que le k-ieme le prouve.
					uint32 Knn(const NkVec3f &q, uint32 self, uint32 k, float32 *d2, uint32 *id) const {
						// Pointeurs nus : l'operateur [] de NkVector verifie l'indice, meme en Release.
						const uint32 *deb = begin.Data(), *ord = order.Data();
						const int32 cx = Key(q.x, mx, nx), cy = Key(q.y, my, ny), cz = Key(q.z, mz, nz);
						int32 rmax = nx;
						if (ny > rmax)
							rmax = ny;
						if (nz > rmax)
							rmax = nz;
						uint32 cntK = 0;
						for (int32 r = 0; r <= rmax; ++r) {
							for (int32 dz = -r; dz <= r; ++dz) {
								const int32 z = cz + dz;
								if (z < 0 || z >= nz)
									continue;
								for (int32 dy = -r; dy <= r; ++dy) {
									const int32 y = cy + dy;
									if (y < 0 || y >= ny)
										continue;
									const bool edgeYZ = (dz == -r || dz == r || dy == -r || dy == r);
									const int32 pas = edgeYZ ? 1 : (2 * r > 0 ? 2 * r : 1);
									for (int32 dx = -r; dx <= r; dx += pas) {
										const int32 x = cx + dx;
										if (x < 0 || x >= nx)
											continue;
										const uint32 c = Case(x, y, z);
										if (deb[c + 1u] == deb[c])
											continue;
										// ELAGAGE : une case dont le point le plus proche est deja
										// plus loin que le k-ieme ne peut rien apporter. Marge de
										// 1e-4 case : l'arrondi de `inv` peut ranger un point au
										// bord de la case voisine.
										if (cntK == k) {
											const float32 tol = 1e-4f * s;
											const float32 lx = mx + (float32)x * s, ly = my + (float32)y * s,
														  lz = mz + (float32)z * s;
											float32 ex = lx - q.x - tol, ey = ly - q.y - tol, ez = lz - q.z - tol;
											const float32 fx = q.x - (lx + s) - tol, fy = q.y - (ly + s) - tol,
														  fz = q.z - (lz + s) - tol;
											if (fx > ex)
												ex = fx;
											if (fy > ey)
												ey = fy;
											if (fz > ez)
												ez = fz;
											if (ex < 0.f)
												ex = 0.f;
											if (ey < 0.f)
												ey = 0.f;
											if (ez < 0.f)
												ez = 0.f;
											if (ex * ex + ey * ey + ez * ez >= d2[k - 1u])
												continue;
										}
										for (uint32 t = deb[c]; t < deb[c + 1u]; ++t) {
											const uint32 j = ord[t];
											if (j == self)
												continue;
											const float32 dd = D2(q, p[j]);
											if (cntK == k && dd >= d2[k - 1u])
												continue;
											uint32 pos = (cntK < k) ? cntK++ : k - 1u;
											while (pos > 0 && d2[pos - 1u] > dd) {
												d2[pos] = d2[pos - 1u];
												id[pos] = id[pos - 1u];
												--pos;
											}
											d2[pos] = dd;
											id[pos] = j;
										}
									}
								}
							}
							// BORNE EXACTE : distance de q aux faces du bloc visite, sauf celles
							// qui touchent le bord de la grille (au-dela, aucun point). Elle vaut
							// r.s plus la distance de q aux parois de sa case : souvent assez
							// pour s'arreter a la couronne 1. Marge 1e-4 case (arrondi de `inv`).
							{
								const float32 tol = 1e-4f * s, inf = 3.0e38f;
								float32 bound = inf;
								const float32 bx0 = (cx - r > 0) ? q.x - (mx + (float32)(cx - r) * s) : inf;
								const float32 bx1 = (cx + r < nx - 1) ? mx + (float32)(cx + r + 1) * s - q.x : inf;
								const float32 by0 = (cy - r > 0) ? q.y - (my + (float32)(cy - r) * s) : inf;
								const float32 by1 = (cy + r < ny - 1) ? my + (float32)(cy + r + 1) * s - q.y : inf;
								const float32 bz0 = (cz - r > 0) ? q.z - (mz + (float32)(cz - r) * s) : inf;
								const float32 bz1 = (cz + r < nz - 1) ? mz + (float32)(cz + r + 1) * s - q.z : inf;
								if (bx0 < bound)
									bound = bx0;
								if (bx1 < bound)
									bound = bx1;
								if (by0 < bound)
									bound = by0;
								if (by1 < bound)
									bound = by1;
								if (bz0 < bound)
									bound = bz0;
								if (bz1 < bound)
									bound = bz1;
								if (bound >= inf)
									break; // toute la grille est visitee
								bound -= tol;
								if (cntK == k && bound > 0.f && d2[k - 1u] <= bound * bound)
									break;
							}
						}
						return cntK;
					}

					// Tous les points a distance <= h de q (soi compris).
					void Boule(const NkVec3f &q, float32 h, NkVector<uint32> &outIds) const {
						const uint32 *deb = begin.Data(), *ord = order.Data();
						outIds.Clear();
						const float32 h2 = h * h;
						const int32 x0 = Key(q.x - h, mx, nx), x1 = Key(q.x + h, mx, nx);
						const int32 y0 = Key(q.y - h, my, ny), y1 = Key(q.y + h, my, ny);
						const int32 z0 = Key(q.z - h, mz, nz), z1 = Key(q.z + h, mz, nz);
						for (int32 z = z0; z <= z1; ++z)
							for (int32 y = y0; y <= y1; ++y)
								for (int32 x = x0; x <= x1; ++x) {
									const uint32 c = Case(x, y, z);
									for (uint32 t = deb[c]; t < deb[c + 1u]; ++t) {
										const uint32 j = ord[t];
										if (D2(q, p[j]) <= h2)
											outIds.PushBack(j);
									}
								}
					}
			};

			// ── VALEURS PROPRES D'UNE MATRICE 3x3 SYMETRIQUE (Jacobi cyclique) ──────
			// Rend le vecteur propre de la PLUS PETITE valeur propre : la normale du
			// plan des moindres carres.
			void NkSmallestEigenvector(const float64 a_[3][3], float64 outV[3]) {
				float64 a[3][3], v[3][3];
				for (int32 i = 0; i < 3; ++i)
					for (int32 j = 0; j < 3; ++j) {
						a[i][j] = a_[i][j];
						v[i][j] = (i == j) ? 1.0 : 0.0;
					}
				for (int32 sweep = 0; sweep < 32; ++sweep) {
					const float64 outside = fabs(a[0][1]) + fabs(a[0][2]) + fabs(a[1][2]);
					const float64 diag = fabs(a[0][0]) + fabs(a[1][1]) + fabs(a[2][2]);
					if (outside <= 1e-15 * (diag > 1e-300 ? diag : 1e-300))
						break;
					for (int32 pp = 0; pp < 2; ++pp)
						for (int32 qq = pp + 1; qq < 3; ++qq) {
							if (fabs(a[pp][qq]) < 1e-300)
								continue;
							const float64 theta = (a[qq][qq] - a[pp][pp]) / (2.0 * a[pp][qq]);
							const float64 t = (theta >= 0.0 ? 1.0 : -1.0) / (fabs(theta) + sqrt(theta * theta + 1.0));
							const float64 c = 1.0 / sqrt(t * t + 1.0), sn = t * c;
							for (int32 kk = 0; kk < 3; ++kk) {
								const float64 akp = a[kk][pp], akq = a[kk][qq];
								a[kk][pp] = c * akp - sn * akq;
								a[kk][qq] = sn * akp + c * akq;
							}
							for (int32 kk = 0; kk < 3; ++kk) {
								const float64 apk = a[pp][kk], aqk = a[qq][kk];
								a[pp][kk] = c * apk - sn * aqk;
								a[qq][kk] = sn * apk + c * aqk;
							}
							for (int32 kk = 0; kk < 3; ++kk) {
								const float64 vkp = v[kk][pp], vkq = v[kk][qq];
								v[kk][pp] = c * vkp - sn * vkq;
								v[kk][qq] = sn * vkp + c * vkq;
							}
						}
				}
				int32 m = 0;
				if (a[1][1] < a[m][m])
					m = 1;
				if (a[2][2] < a[m][m])
					m = 2;
				outV[0] = v[0][m];
				outV[1] = v[1][m];
				outV[2] = v[2][m];
			}

			// Resout M x = b (6x6), pivot partiel. false si singulier.
			bool NkSolve6(float64 M[6][6], float64 b[6], float64 x[6]) {
				for (int32 c = 0; c < 6; ++c) {
					int32 piv = c;
					for (int32 r = c + 1; r < 6; ++r)
						if (fabs(M[r][c]) > fabs(M[piv][c]))
							piv = r;
					if (fabs(M[piv][c]) < 1e-12)
						return false;
					if (piv != c) {
						for (int32 k = 0; k < 6; ++k) {
							const float64 t = M[c][k];
							M[c][k] = M[piv][k];
							M[piv][k] = t;
						}
						const float64 t = b[c];
						b[c] = b[piv];
						b[piv] = t;
					}
					for (int32 r = c + 1; r < 6; ++r) {
						const float64 f = M[r][c] / M[c][c];
						for (int32 k = c; k < 6; ++k)
							M[r][k] -= f * M[c][k];
						b[r] -= f * b[c];
					}
				}
				for (int32 r = 5; r >= 0; --r) {
					float64 sacc = b[r];
					for (int32 k = r + 1; k < 6; ++k)
						sacc -= M[r][k] * x[k];
					x[r] = sacc / M[r][r];
				}
				return true;
			}

			// ── L'IDENTITE SOUDEE D'UN MAILLAGE D'EDITION ───────────────────────────
			struct NkWeld {
					NkVector<uint32> idDe;	 // coin -> sommet soude
					NkVector<NkVec3f> pos;	 // sommet soude -> position
					NkVector<uint8> sel;	 // sommet soude -> une de ses copies est choisie
					NkVector<uint32> fs, fv; // faces vivantes en CSR, indices soudes
					uint32 nSel = 0;
			};

			void NkSouder(const NkEditMesh &m, NkWeld &s, bool withFaces) {
				NkVector<uint32> canon;
				m.BuildVertexMerge(canon);
				const uint32 n = m.VertCount();
				s.idDe.Resize(n);
				NkVector<uint32> idRep;
				idRep.Resize(n);
				s.pos.Clear();
				s.sel.Clear();
				for (uint32 i = 0; i < n; ++i)
					if (canon[i] == i) {
						idRep[i] = (uint32)s.pos.Size();
						s.pos.PushBack(m.verts[i].pos);
						s.sel.PushBack((uint8)0);
					}
				s.nSel = 0;
				for (uint32 i = 0; i < n; ++i) {
					const uint32 w = idRep[canon[i]];
					s.idDe[i] = w;
					if (m.verts[i].sel && !s.sel[w]) {
						s.sel[w] = 1;
						++s.nSel;
					}
				}
				s.fs.Clear();
				s.fv.Clear();
				if (!withFaces)
					return;
				s.fs.PushBack(0);
				NkVector<NkEmId> loop;
				for (uint32 f = 0; f < m.FaceCount(); ++f) {
					if (!m.faces[f].alive)
						continue;
					m.GetFaceVerts((NkEmId)f, loop);
					if (loop.Size() < 3)
						continue;
					for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
						s.fv.PushBack(s.idDe[loop[k]]);
					s.fs.PushBack((uint32)s.fv.Size());
				}
			}

			// Ecrit les positions soudees MOBILES sur toutes leurs copies.
			bool NkRecopier(NkEditMesh &m, const NkWeld &s, const NkVec3f *nouv, const uint8 *mobile) {
				bool change = false;
				for (uint32 i = 0; i < m.VertCount(); ++i) {
					const uint32 w = s.idDe[i];
					if (mobile && !mobile[w])
						continue;
					const NkVec3f q = nouv[w];
					if (q.x != m.verts[i].pos.x || q.y != m.verts[i].pos.y || q.z != m.verts[i].pos.z) {
						m.verts[i].pos = q;
						change = true;
					}
				}
				if (change)
					m.RecomputeNormals();
				return change;
			}

		} // namespace

		// =====================================================================
		// 1. POINTS ISOLES
		// =====================================================================
		uint32 NkPointsIsoles(const NkVec3f *p, uint32 n, const NkIsolatedParams &prm, uint8 *aberrant,
							  NkIsolatedReport *rapport, float32 *distMoy) noexcept {
			if (rapport)
				*rapport = NkIsolatedReport{};
			if (!p || !aberrant || n == 0)
				return 0;
			for (uint32 i = 0; i < n; ++i)
				aberrant[i] = 0;
			if (n < 2) {
				if (rapport)
					rapport->points = n;
				return 0;
			}
			const uint32 kRequest = (prm.neighbors < 1) ? 1u : (prm.neighbors > 64 ? 64u : (uint32)prm.neighbors);
			const int32 passes = (prm.passes < 1) ? 1 : prm.passes;
			// Les points encore en lice, et leurs positions recopiees (la grille veut un tableau).
			NkVector<uint32> alive;
			NkVector<NkVec3f> q;
			NkVector<float32> dm;
			alive.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				alive[i] = i;
			float32 d2[64];
			uint32 ids[64];
			uint32 nb = 0;
			float64 moy = 0.0, et = 0.0, threshold = 0.0;
			// LA PASSE SUIVANTE NE REFAIT QUE CE QUI A CHANGE. Un point dont aucun des k
			// voisins n'a ete retire garde EXACTEMENT les memes voisins (retirer des
			// points n'en rapproche aucun) : sa distance moyenne est reprise telle quelle.
			// Seuls les voisins des retires sont recalcules. Le juge exterieur recalcule
			// tout, a force brute : c'est lui qui garde cette economie.
			const uint32 k0 = (kRequest > n - 1u) ? n - 1u : kRequest;
			NkVector<uint32> voisDe; // k0 voisins (indices GLOBAUX) par point
			NkVector<float32> dmDe;	 // distance moyenne par point (indice global)
			voisDe.Resize(n * k0);
			dmDe.Resize(n);
			uint32 kPrec = 0;
			for (int32 pass = 0; pass < passes; ++pass) {
				const uint32 m = (uint32)alive.Size();
				if (m < 2u)
					break;
				const uint32 k = (kRequest > m - 1u) ? m - 1u : kRequest;
				q.Resize(m);
				dm.Resize(m);
				for (uint32 t = 0; t < m; ++t)
					q[t] = p[alive[t]];
				NkCellGrid g;
				bool grille = false;
				float64 sum = 0.0;
				for (uint32 t = 0; t < m; ++t) {
					const uint32 i = alive[t];
					uint32 *vi = voisDe.Data() + (uint64)i * k0;
					bool refaire = (pass == 0 || k != kPrec);
					for (uint32 u = 0; u < k && !refaire; ++u)
						if (aberrant[vi[u]])
							refaire = true;
					if (!refaire) {
						dm[t] = dmDe[i];
						sum += (float64)dm[t];
						continue;
					}
					if (!grille) {
						g.BuildKnn(q.Data(), m, k);
						grille = true;
					}
					const uint32 c = g.Knn(q[t], t, k, d2, ids);
					for (uint32 u = 0; u < c; ++u)
						vi[u] = alive[ids[u]];
					float64 acc = 0.0;
					for (uint32 u = 0; u < c; ++u)
						acc += sqrt((float64)d2[u]);
					dm[t] = (c > 0) ? (float32)(acc / (float64)c) : 0.f;
					dmDe[i] = dm[t];
					sum += (float64)dm[t];
				}
				kPrec = k;
				moy = sum / (float64)m;
				float64 sq = 0.0;
				for (uint32 t = 0; t < m; ++t) {
					const float64 e = (float64)dm[t] - moy;
					sq += e * e;
				}
				et = sqrt(sq / (float64)(m - 1u));
				threshold = moy + (float64)prm.standardDeviations * et;
				uint32 retires = 0, w = 0;
				for (uint32 t = 0; t < m; ++t) {
					if (distMoy)
						distMoy[alive[t]] = dm[t];
					if ((float64)dm[t] > threshold) {
						aberrant[alive[t]] = 1;
						++retires;
					} else
						alive[w++] = alive[t];
				}
				alive.Resize(w);
				nb += retires;
				if (retires == 0)
					break;
			}
			if (rapport) {
				rapport->points = n;
				rapport->aberrants = nb;
				rapport->mean = (float32)moy;
				rapport->standardDeviation = (float32)et;
				rapport->threshold = (float32)threshold;
			}
			return nb;
		}

		// =====================================================================
		// 2. LISSER EN GARDANT LES ARETES
		// =====================================================================
		bool NkLisserAretes(NkVec3f *pos, uint32 nv, const uint32 *faceStart, uint32 nf, const uint32 *faceVerts,
							const uint8 *mobile, const NkEdgeSmoothingParams &prm,
							NkSmoothingReport *rapport) noexcept {
			if (rapport)
				*rapport = NkSmoothingReport{};
			if (!pos || !faceStart || !faceVerts || nv == 0 || nf == 0)
				return false;
			// Sommet -> faces (CSR).
			NkVector<uint32> vfStart, vf;
			vfStart.Resize(nv + 1u);
			for (uint32 i = 0; i <= nv; ++i)
				vfStart[i] = 0;
			for (uint32 f = 0; f < nf; ++f)
				for (uint32 t = faceStart[f]; t < faceStart[f + 1u]; ++t)
					if (faceVerts[t] < nv)
						++vfStart[faceVerts[t] + 1u];
			for (uint32 i = 0; i < nv; ++i)
				vfStart[i + 1u] += vfStart[i];
			vf.Resize(vfStart[nv]);
			{
				NkVector<uint32> r;
				r.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					r[i] = vfStart[i];
				for (uint32 f = 0; f < nf; ++f)
					for (uint32 t = faceStart[f]; t < faceStart[f + 1u]; ++t)
						if (faceVerts[t] < nv)
							vf[r[faceVerts[t]]++] = f;
			}
			// Face -> faces qui partagent un sommet avec elle (elle comprise), sans doublon.
			NkVector<uint32> ffStart, ff, mark;
			ffStart.Resize(nf + 1u);
			mark.Resize(nf);
			for (uint32 f = 0; f < nf; ++f)
				mark[f] = 0xFFFFFFFFu;
			ffStart[0] = 0;
			for (uint32 f = 0; f < nf; ++f) {
				for (uint32 t = faceStart[f]; t < faceStart[f + 1u]; ++t) {
					const uint32 v = faceVerts[t];
					if (v >= nv)
						continue;
					for (uint32 u = vfStart[v]; u < vfStart[v + 1u]; ++u) {
						const uint32 g = vf[u];
						if (mark[g] != f) {
							mark[g] = f;
							ff.PushBack(g);
						}
					}
				}
				ffStart[f + 1u] = (uint32)ff.Size();
			}
			// Centres, normales unitaires (Newell), aires.
			NkVector<NkVec3f> c, nrm, nrm2;
			NkVector<float32> aire;
			c.Resize(nf);
			nrm.Resize(nf);
			nrm2.Resize(nf);
			aire.Resize(nf);
			auto Geometrie = [&](uint32 f, NkVec3f &centre, NkVec3f &nn, float32 &a) {
				const uint32 s0 = faceStart[f], s1 = faceStart[f + 1u];
				float32 cx = 0.f, cy = 0.f, cz = 0.f, nx = 0.f, ny = 0.f, nz = 0.f;
				const uint32 cnt = s1 - s0;
				for (uint32 t = s0; t < s1; ++t) {
					const NkVec3f &a0 = pos[faceVerts[t]];
					const NkVec3f &a1 = pos[faceVerts[(t + 1u < s1) ? t + 1u : s0]];
					cx += a0.x;
					cy += a0.y;
					cz += a0.z;
					nx += (a0.y - a1.y) * (a0.z + a1.z);
					ny += (a0.z - a1.z) * (a0.x + a1.x);
					nz += (a0.x - a1.x) * (a0.y + a1.y);
				}
				const float32 invc = (cnt > 0) ? 1.f / (float32)cnt : 0.f;
				centre = V(cx * invc, cy * invc, cz * invc);
				const float32 l = sqrtf(nx * nx + ny * ny + nz * nz);
				a = 0.5f * l;
				nn = (l > 1e-20f) ? V(nx / l, ny / l, nz / l) : V(0.f, 0.f, 0.f);
			};
			for (uint32 f = 0; f < nf; ++f)
				Geometrie(f, c[f], nrm[f], aire[f]);
			// sigma des centres : distance moyenne des centres de faces voisines.
			float64 sd = 0.0;
			uint64 nd = 0;
			for (uint32 f = 0; f < nf; ++f)
				for (uint32 u = ffStart[f]; u < ffStart[f + 1u]; ++u)
					if (ff[u] != f) {
						sd += sqrt((float64)D2(c[f], c[ff[u]]));
						++nd;
					}
			float32 sigmaC = (nd > 0) ? (float32)(sd / (float64)nd) : 1.f;
			sigmaC *= (prm.spatialRadius > 0.f) ? prm.spatialRadius : 1.f;
			if (sigmaC <= 0.f)
				sigmaC = 1.f;
			const float32 invC = 1.f / (2.f * sigmaC * sigmaC);
			const bool withWs = (prm.sigmaNormales > 0.f);
			const float32 invS = withWs ? 1.f / (2.f * prm.sigmaNormales * prm.sigmaNormales) : 0.f;
			// Filtrage des normales (centres FIXES, ceux de l'entree).
			// Le poids SPATIAL (aire x Wc) ne depend que des centres FIXES : calcule une fois.
			const int32 itN = (prm.iterNormales < 0) ? 0 : prm.iterNormales;
			NkVector<float32> wc;
			wc.Resize((uint32)ff.Size());
			{
				const uint32 *fd = ffStart.Data(), *fl = ff.Data();
				for (uint32 f = 0; f < nf; ++f)
					for (uint32 u = fd[f]; u < fd[f + 1u]; ++u)
						wc[u] = aire[fl[u]] * expf(-D2(c[f], c[fl[u]]) * invC);
			}
			{
				// Pointeurs nus : l'operateur [] de NkVector verifie l'indice, meme en Release.
				const uint32 *fd = ffStart.Data(), *fl = ff.Data();
				const float32 *wp = wc.Data();
				NkVec3f *N = nrm.Data(), *N2 = nrm2.Data();
				for (int32 it = 0; it < itN; ++it) {
					for (uint32 f = 0; f < nf; ++f) {
						float32 sx = 0.f, sy = 0.f, sz = 0.f;
						const NkVec3f nf0 = N[f];
						for (uint32 u = fd[f]; u < fd[f + 1u]; ++u) {
							const NkVec3f &ng = N[fl[u]];
							float32 w = wp[u];
							if (withWs)
								w *= expf(-D2(nf0, ng) * invS);
							sx += w * ng.x;
							sy += w * ng.y;
							sz += w * ng.z;
						}
						const float32 l = sqrtf(sx * sx + sy * sy + sz * sz);
						N2[f] = (l > 1e-20f) ? V(sx / l, sy / l, sz / l) : nf0;
					}
					for (uint32 f = 0; f < nf; ++f)
						N[f] = N2[f];
				}
			}
			// Les sommets suivent les normales filtrees (Sun et al. 2007).
			NkVector<NkVec3f> start, delta;
			start.Resize(nv);
			delta.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				start[i] = pos[i];
			const int32 itS = (prm.iterSommets < 0) ? 0 : prm.iterSommets;
			for (int32 it = 0; it < itS; ++it) {
				for (uint32 f = 0; f < nf; ++f) {
					NkVec3f nn;
					float32 a;
					Geometrie(f, c[f], nn, a);
				}
				for (uint32 v = 0; v < nv; ++v) {
					delta[v] = V(0.f, 0.f, 0.f);
					if (mobile && !mobile[v])
						continue;
					const uint32 cnt = vfStart[v + 1u] - vfStart[v];
					if (cnt == 0)
						continue;
					float32 dx = 0.f, dy = 0.f, dz = 0.f;
					for (uint32 u = vfStart[v]; u < vfStart[v + 1u]; ++u) {
						const uint32 f = vf[u];
						const float32 h = Dot(nrm[f], Sub(c[f], pos[v]));
						dx += nrm[f].x * h;
						dy += nrm[f].y * h;
						dz += nrm[f].z * h;
					}
					const float32 inv = 1.f / (float32)cnt;
					delta[v] = V(dx * inv, dy * inv, dz * inv);
				}
				for (uint32 v = 0; v < nv; ++v) {
					pos[v].x += delta[v].x;
					pos[v].y += delta[v].y;
					pos[v].z += delta[v].z;
				}
			}
			float64 dep = 0.0;
			uint32 nm = 0;
			for (uint32 v = 0; v < nv; ++v)
				if (!mobile || mobile[v]) {
					dep += sqrt((float64)D2(pos[v], start[v]));
					++nm;
				}
			if (rapport) {
				rapport->faces = nf;
				rapport->sommets = nv;
				rapport->sommetsMobiles = nm;
				rapport->sigmaCentres = sigmaC;
				rapport->meanDisplacement = (nm > 0) ? (float32)(dep / (float64)nm) : 0.f;
			}
			return dep > 0.0;
		}

		// =====================================================================
		// 3. PROJETER SUR UNE SURFACE LISSE (MLS)
		// =====================================================================
		bool NkProjeterMLS(const NkVec3f *src, uint32 n, const uint8 *mobile, const NkProjectionMLSParams &prm,
						   NkVec3f *out, NkMLSReport *rapport) noexcept {
			if (rapport)
				*rapport = NkMLSReport{};
			if (!src || !out || n < 2)
				return false;
			// Espacement : distance moyenne au plus proche voisin.
			NkCellGrid g0;
			g0.BuildKnn(src, n, 1u);
			float64 se = 0.0;
			{
				float32 d2[1];
				uint32 id[1];
				for (uint32 i = 0; i < n; ++i)
					if (g0.Knn(src[i], i, 1u, d2, id) == 1u)
						se += sqrt((float64)d2[0]);
			}
			const float32 esp = (float32)(se / (float64)n);
			const float32 h = esp * ((prm.relativeRadius > 0.f) ? prm.relativeRadius : 4.f);
			if (h <= 0.f)
				return false;
			NkCellGrid g;
			g.Build(src, n, h);
			NkVector<NkVec3f> res;
			res.Resize(n);
			NkVector<uint32> vois;
			NkVector<float64> wts;
			uint32 projetes = 0, pauvres = 0;
			float64 dep = 0.0;
			const float64 invH = 1.0 / (float64)h;
			for (uint32 i = 0; i < n; ++i) {
				res[i] = src[i];
				if (mobile && !mobile[i])
					continue;
				const NkVec3f p = src[i];
				g.Boule(p, h, vois);
				const uint32 nb = (uint32)vois.Size();
				if (nb < 3u) {
					++pauvres;
					continue;
				}
				// Poids de Wendland (calcules UNE fois par voisin), centre pondere.
				wts.Resize(nb);
				const uint32 *vo = vois.Data();
				float64 *wt = wts.Data();
				float64 sw = 0.0, qx = 0.0, qy = 0.0, qz = 0.0;
				for (uint32 t = 0; t < nb; ++t) {
					const NkVec3f &a = src[vo[t]];
					const float64 d = sqrt((float64)D2(p, a)) * invH;
					const float64 u = 1.0 - d;
					const float64 w = (u > 0.0) ? u * u * u * u * (4.0 * d + 1.0) : 0.0;
					wt[t] = w;
					sw += w;
					qx += w * (float64)a.x;
					qy += w * (float64)a.y;
					qz += w * (float64)a.z;
				}
				if (sw <= 0.0) {
					++pauvres;
					continue;
				}
				qx /= sw;
				qy /= sw;
				qz /= sw;
				float64 C[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
				for (uint32 t = 0; t < nb; ++t) {
					const NkVec3f &a = src[vo[t]];
					const float64 w = wt[t];
					const float64 e[3] = {(float64)a.x - qx, (float64)a.y - qy, (float64)a.z - qz};
					for (int32 r = 0; r < 3; ++r)
						for (int32 s2 = 0; s2 < 3; ++s2)
							C[r][s2] += w * e[r] * e[s2];
				}
				float64 nn[3];
				NkSmallestEigenvector(C, nn);
				const float64 ln = sqrt(nn[0] * nn[0] + nn[1] * nn[1] + nn[2] * nn[2]);
				if (ln < 1e-12) {
					++pauvres;
					continue;
				}
				nn[0] /= ln;
				nn[1] /= ln;
				nn[2] /= ln;
				// Origine locale : p projete sur le plan.
				const float64 hp =
					((float64)p.x - qx) * nn[0] + ((float64)p.y - qy) * nn[1] + ((float64)p.z - qz) * nn[2];
				const float64 ox = (float64)p.x - hp * nn[0], oy = (float64)p.y - hp * nn[1],
							  oz = (float64)p.z - hp * nn[2];
				float64 a0 = 0.0;
				if (prm.order >= 2 && nb >= 6u) {
					// Repere (u, v, n) ; coordonnees a l'echelle 1/h pour le conditionnement.
					float64 ux, uy, uz;
					if (fabs(nn[0]) < 0.9) {
						ux = 0.0;
						uy = -nn[2];
						uz = nn[1];
					} else {
						ux = nn[2];
						uy = 0.0;
						uz = -nn[0];
					}
					const float64 lu = sqrt(ux * ux + uy * uy + uz * uz);
					ux /= lu;
					uy /= lu;
					uz /= lu;
					const float64 vx = nn[1] * uz - nn[2] * uy, vy = nn[2] * ux - nn[0] * uz,
								  vz = nn[0] * uy - nn[1] * ux;
					float64 M[6][6], b[6], x[6];
					for (int32 r = 0; r < 6; ++r) {
						b[r] = 0.0;
						x[r] = 0.0;
						for (int32 s2 = 0; s2 < 6; ++s2)
							M[r][s2] = 0.0;
					}
					for (uint32 t = 0; t < nb; ++t) {
						const NkVec3f &a = src[vo[t]];
						const float64 w = wt[t];
						const float64 ex = (float64)a.x - ox, ey = (float64)a.y - oy, ez = (float64)a.z - oz;
						const float64 lx = (ex * ux + ey * uy + ez * uz) * invH;
						const float64 ly = (ex * vx + ey * vy + ez * vz) * invH;
						const float64 lz = (ex * nn[0] + ey * nn[1] + ez * nn[2]) * invH;
						const float64 phi[6] = {1.0, lx, ly, lx * lx, lx * ly, ly * ly};
						for (int32 r = 0; r < 6; ++r) {
							b[r] += w * phi[r] * lz;
							for (int32 s2 = 0; s2 < 6; ++s2)
								M[r][s2] += w * phi[r] * phi[s2];
						}
					}
					if (NkSolve6(M, b, x))
						a0 = x[0] * (float64)h;
				}
				res[i] = V((float32)(ox + a0 * nn[0]), (float32)(oy + a0 * nn[1]), (float32)(oz + a0 * nn[2]));
				dep += sqrt((float64)D2(res[i], p));
				++projetes;
			}
			for (uint32 i = 0; i < n; ++i)
				out[i] = res[i];
			if (rapport) {
				rapport->points = n;
				rapport->projetes = projetes;
				rapport->tooFewNeighbors = pauvres;
				rapport->espacement = esp;
				rapport->radius = h;
				rapport->meanDisplacement = (projetes > 0) ? (float32)(dep / (float64)projetes) : 0.f;
			}
			return projetes > 0 && dep > 0.0;
		}

		// =====================================================================
		// ENVELOPPES SUR LE MAILLAGE D'EDITION
		// =====================================================================
		// Retire les sommets SOUDES marques (toutes leurs copies), les faces qui s'appuient
		// dessus, et GARDE les sommets sans face qui ne sont pas marques. DeleteSelected ne
		// sait pas le faire : il ne compacte que les sommets portes par une face restante,
		// donc un nuage (aucune face) n'y perdait rien et un sommet libre non marque y
		// disparaissait. Attributs de face transportes ; selection videe (comme Blender).
		static bool NkSupprimerSoudes(NkEditMesh &m, const NkWeld &s, const uint8 *aSuppr) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv, nfs, nfv;
			NkVector<NkEditMesh::FaceAttrib> fa, nfa;
			m.ToPolygons(pv, fs, fv, &fa);
			const uint32 nv = (uint32)pv.Size();
			NkVector<int32> remap;
			remap.Resize(nv);
			NkVector<NkVertex3D> guard;
			uint32 retires = 0;
			for (uint32 i = 0; i < nv; ++i) {
				if (i < (uint32)s.idDe.Size() && aSuppr[s.idDe[i]]) {
					remap[i] = -1;
					++retires;
				} else {
					remap[i] = (int32)guard.Size();
					guard.PushBack(pv[i]);
				}
			}
			if (retires == 0)
				return false;
			nfs.PushBack(0);
			const uint32 nf = (fs.Size() > 0) ? (uint32)fs.Size() - 1u : 0u;
			for (uint32 f = 0; f < nf; ++f) {
				bool hit = false;
				for (uint32 t = fs[f]; t < fs[f + 1u] && !hit; ++t)
					hit = (remap[fv[t]] < 0);
				if (hit)
					continue;
				for (uint32 t = fs[f]; t < fs[f + 1u]; ++t)
					nfv.PushBack((uint32)remap[fv[t]]);
				nfs.PushBack((uint32)nfv.Size());
				NkEditMesh::FaceAttrib a = (f < (uint32)fa.Size()) ? fa[f] : NkEditMesh::FaceAttrib{};
				a.sel = 0;
				nfa.PushBack(a);
			}
			m.BuildFromPolygons(guard.Data(), (uint32)guard.Size(), nfs.Data(), (uint32)nfs.Size() - 1u, nfv.Data(),
								nfa.Data());
			for (uint32 i = 0; i < m.VertCount(); ++i)
				m.verts[i].sel = 0;
			return true;
		}

		bool NkEditCleanIsolated(NkEditMesh &m, const NkIsolatedParams &prm, NkIsolatedReport *r) {
			if (r)
				*r = NkIsolatedReport{};
			NkWeld s;
			NkSouder(m, s, true);
			if (s.nSel == 0)
				return false;
			const uint32 nw = (uint32)s.pos.Size();
			const uint32 nf = (s.fs.Size() > 0) ? (uint32)s.fs.Size() - 1u : 0u;
			// ── QUE DESIGNE LA SELECTION ? Une face dont TOUS les sommets sont choisis ->
			//    MAILLAGE (ilots). Aucune -> NUAGE (SOR sur les sommets choisis).
			NkVector<uint8> pickedFace;
			pickedFace.Resize(nf);
			uint32 nFaces = 0;
			for (uint32 f = 0; f < nf; ++f) {
				bool all = true;
				for (uint32 t = s.fs[f]; t < s.fs[f + 1u] && all; ++t)
					all = (s.sel[s.fv[t]] != 0);
				pickedFace[f] = all ? 1 : 0;
				nFaces += all ? 1u : 0u;
			}
			if (nFaces > 0) {
				// Composantes connexes des faces choisies (par sommets soudes partages) :
				// union-find sur les sommets soudes.
				NkVector<uint32> parent;
				parent.Resize(nw);
				for (uint32 w = 0; w < nw; ++w)
					parent[w] = w;
				auto Root = [&parent](uint32 x) -> uint32 {
					while (parent[x] != x) {
						parent[x] = parent[parent[x]];
						x = parent[x];
					}
					return x;
				};
				for (uint32 f = 0; f < nf; ++f) {
					if (!pickedFace[f])
						continue;
					const uint32 a = Root(s.fv[s.fs[f]]);
					for (uint32 t = s.fs[f] + 1u; t < s.fs[f + 1u]; ++t) {
						const uint32 b = Root(s.fv[t]);
						if (a != b)
							parent[b] = a;
					}
				}
				NkVector<uint32> facesDe;
				facesDe.Resize(nw);
				for (uint32 w = 0; w < nw; ++w)
					facesDe[w] = 0;
				for (uint32 f = 0; f < nf; ++f)
					if (pickedFace[f])
						++facesDe[Root(s.fv[s.fs[f]])];
				uint32 plusGrande = 0;
				for (uint32 w = 0; w < nw; ++w)
					if (facesDe[w] > plusGrande)
						plusGrande = facesDe[w];
				const float32 rel = (prm.ilotRelatif < 0.f) ? 0.f : prm.ilotRelatif;
				// Un ilot : PLUS PETIT que la plus grande composante ET sous le seuil. La plus
				// grande ne part jamais, quel que soit le reglage.
				NkVector<uint8> aSuppr;
				aSuppr.Resize(nw);
				uint32 ilots = 0, sommets = 0;
				for (uint32 w = 0; w < nw; ++w)
					aSuppr[w] = 0;
				for (uint32 w = 0; w < nw; ++w) {
					if (!s.sel[w])
						continue;
					const uint32 c = facesDe[Root(w)];
					// c == 0 : sommet choisi sans face choisie -- un point LIBRE, isole par
					// definition ; il part (il n'appartient a aucune surface).
					if (c == 0 || (c < plusGrande && (float32)c <= rel * (float32)plusGrande)) {
						aSuppr[w] = 1;
						++sommets;
					}
				}
				for (uint32 w = 0; w < nw; ++w)
					if (s.sel[w] && Root(w) == w && facesDe[w] > 0 && facesDe[w] < plusGrande &&
						(float32)facesDe[w] <= rel * (float32)plusGrande)
						++ilots;
				if (r) {
					r->points = s.nSel;
					r->aberrants = sommets;
					r->ilots = ilots;
					r->maillage = 1;
				}
				if (sommets == 0)
					return false;
				return NkSupprimerSoudes(m, s, aSuppr.Data());
			}
			if (s.nSel < 2u)
				return false;
			// Le nuage traite = les sommets soudes CHOISIS.
			NkVector<NkVec3f> nuage;
			NkVector<uint32> dequel;
			for (uint32 w = 0; w < (uint32)s.pos.Size(); ++w)
				if (s.sel[w]) {
					nuage.PushBack(s.pos[w]);
					dequel.PushBack(w);
				}
			NkVector<uint8> ab;
			ab.Resize((uint32)nuage.Size());
			const uint32 nb = NkPointsIsoles(nuage.Data(), (uint32)nuage.Size(), prm, ab.Data(), r);
			if (nb == 0)
				return false;
			NkVector<uint8> aSuppr;
			aSuppr.Resize((uint32)s.pos.Size());
			for (uint32 w = 0; w < (uint32)aSuppr.Size(); ++w)
				aSuppr[w] = 0;
			for (uint32 t = 0; t < (uint32)ab.Size(); ++t)
				if (ab[t])
					aSuppr[dequel[t]] = 1;
			// Le point part (et, s'il en porte, les faces qui s'appuient dessus) ; les autres
			// sommets libres RESTENT -- c'est ce que DeleteSelected ne savait pas faire.
			return NkSupprimerSoudes(m, s, aSuppr.Data());
		}

		bool NkEditLisserAretes(NkEditMesh &m, const NkEdgeSmoothingParams &prm, NkSmoothingReport *r) {
			if (r)
				*r = NkSmoothingReport{};
			NkWeld s;
			NkSouder(m, s, true);
			if (s.nSel == 0 || s.fs.Size() < 2)
				return false;
			const uint32 nf = (uint32)s.fs.Size() - 1u;
			if (!NkLisserAretes(s.pos.Data(), (uint32)s.pos.Size(), s.fs.Data(), nf, s.fv.Data(), s.sel.Data(), prm, r))
				return false;
			return NkRecopier(m, s, s.pos.Data(), s.sel.Data());
		}

		bool NkEditProjeterMLS(NkEditMesh &m, const NkProjectionMLSParams &prm, NkMLSReport *r) {
			if (r)
				*r = NkMLSReport{};
			NkWeld s;
			NkSouder(m, s, false);
			if (s.nSel == 0 || s.pos.Size() < 2)
				return false;
			NkVector<NkVec3f> res;
			res.Resize((uint32)s.pos.Size());
			if (!NkProjeterMLS(s.pos.Data(), (uint32)s.pos.Size(), s.sel.Data(), prm, res.Data(), r))
				return false;
			return NkRecopier(m, s, res.Data(), s.sel.Data());
		}

	} // namespace renderer
} // namespace nkentseu
