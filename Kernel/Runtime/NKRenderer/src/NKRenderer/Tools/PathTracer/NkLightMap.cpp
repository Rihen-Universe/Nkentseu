// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NKRenderer/Tools/PathTracer/NkLightMap.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA CARTE DE LUMIERE CUITE PAR LE TRACEUR (09/12/2026) : voir NkLightMap.h.

#include "NKRenderer/Tools/PathTracer/NkLightMap.h"
#include "NKThreading/NkThreadPool.h"
#include "NKMemory/NkUtils.h"
#include "NKFileSystem/NkFile.h"
#include "NKContainers/Utilities/NkSort.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKCore/Text/NkOutput.h" // (09/12/2026) le diagnostic de la cuisson en des points
#include "NKPlatform/NkEnv.h"	  // (21/12/2026) NK_CARTE_ARETES_MUTATION

namespace nkentseu {
	namespace renderer {
		namespace {

			inline uint64 ClBlend(uint64 z) {
				z += 0x9E3779B97F4A7C15ULL;
				z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
				z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
				return z ^ (z >> 31);
			}

			inline float32 ClUnite(uint64 z) { // [0, 1)
				return (float32)(uint32)(z >> 40) * (1.f / 16777216.f);
			}

			inline void ClRead(const NkVec3f &v, float32 *o) {
				o[0] = v.x;
				o[1] = v.y;
				o[2] = v.z;
			}

			inline float32 ClPoint(const float32 *a, const float32 *b) {
				return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
			}

			inline float32 ClSpread(const float32 *a, const float32 *b) {
				const float32 d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
				return math::NkSqrt(ClPoint(d, d));
			}

			inline bool ClNormer(float32 *a) {
				const float32 l = math::NkSqrt(ClPoint(a, a));
				if (!(l > 1e-12f))
					return false;
				for (int32 q = 0; q < 3; ++q)
					a[q] /= l;
				return true;
			}

			// la boucle parallele QUI ATTEND SA FIN : NkThreadPool::ParallelFor depose les taches et revient aussitot
			// (les tableaux locaux que `f` capture par reference mouraient avant elles)
			template <typename F>
			void ClParalleler(threading::NkThreadPool &pool, nk_size n, const F &f, nk_size grain) {
				pool.ParallelFor(n, f, grain);
				pool.Join();
			}

			// UNE SURFACE A RANGER : un parallelogramme (deux triangles voisins) ou un triangle seul. Coins : bit 0 =
			// u, bit 1 = v.
			struct ClSurface {
					uint32 maillage = 0;
					uint32 sommet[6] = {0, 0, 0, 0, 0, 0};
					uint8 corner[6] = {0, 0, 0, 0, 0, 0};
					uint8 n = 3;
					bool paire = false;
					uint32 corners[4] = {0, 0, 0, 0}; // le sommet qui donne la place et la normale de chaque coin
					float32 lu = 0.f, lv = 0.f;
					float32 texel = 0.f;
					int32 nu = 2, nv = 2;
			};

			// Le triangle (i0, i1, i2) seul : l'origine est le sommet du plus grand angle (en face du plus long cote).
			bool ClTriangle(const NkVertex3D *s, const uint32 *i, ClSurface &o) {
				float32 p[3][3];
				for (int32 k = 0; k < 3; ++k)
					ClRead(s[i[k]].pos, p[k]);
				const float32 l[3] = {ClSpread(p[1], p[2]), ClSpread(p[2], p[0]),
									  ClSpread(p[0], p[1])}; // l[k] : en face de k
				const int32 k0 = (l[0] >= l[1] && l[0] >= l[2]) ? 0 : (l[1] >= l[2] ? 1 : 2);
				const int32 k1 = (k0 + 1) % 3, k2 = (k0 + 2) % 3;
				const float32 a[3] = {p[k1][0] - p[k0][0], p[k1][1] - p[k0][1], p[k1][2] - p[k0][2]};
				const float32 b[3] = {p[k2][0] - p[k0][0], p[k2][1] - p[k0][1], p[k2][2] - p[k0][2]};
				const float32 c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
				if (!(ClPoint(c, c) > 1e-16f)) // une aire nulle n'a pas de lumiere
					return false;
				o.paire = false;
				o.n = 3;
				o.corners[0] = i[k0];
				o.corners[1] = i[k1];
				o.corners[2] = i[k2];
				o.corners[3] = i[k1];
				const int32 kk[3] = {k0, k1, k2};
				for (int32 k = 0; k < 3; ++k) {
					o.sommet[k] = i[kk[k]];
					o.corner[k] = (uint8)k;
				}
				o.lu = l[k2];
				o.lv = l[k1];
				return true;
			}

			// Les triangles i et j forment-ils un parallelogramme (les deux moities d'une face) ?
			bool ClPaire(const NkVertex3D *s, const uint32 *i, const uint32 *j, ClSurface &o) {
				float32 p[3][3], q[3][3];
				for (int32 k = 0; k < 3; ++k) {
					ClRead(s[i[k]].pos, p[k]);
					ClRead(s[j[k]].pos, q[k]);
				}
				const float32 size = ClSpread(p[0], p[1]) + ClSpread(p[1], p[2]) + ClSpread(p[2], p[0]);
				const float32 eps = 1e-4f * size + 1e-6f;
				int32 mi[3] = {-1, -1, -1}, nCommuns = 0;
				bool taken[3] = {false, false, false};
				for (int32 a = 0; a < 3; ++a)
					for (int32 b = 0; b < 3 && mi[a] < 0; ++b)
						if (!taken[b] && ClSpread(p[a], q[b]) < eps) {
							float32 na[3], nb[3];
							ClRead(s[i[a]].normal, na);
							ClRead(s[j[b]].normal, nb);
							if (ClPoint(na, nb) < 0.99f)
								return false; // une arete vive
							mi[a] = b;
							taken[b] = true;
							++nCommuns;
						}
				if (nCommuns != 2)
					return false;
				const int32 a0 = mi[0] < 0 ? 0 : (mi[1] < 0 ? 1 : 2), a1 = (a0 + 1) % 3, a2 = (a0 + 2) % 3;
				const int32 b3 = !taken[0] ? 0 : (!taken[1] ? 1 : 2);
				for (int32 c = 0; c < 3; ++c)
					if (math::NkFabs(p[a0][c] + q[b3][c] - p[a1][c] - p[a2][c]) > 10.f * eps)
						return false;
				o.paire = true;
				o.n = 6;
				const uint32 si[3] = {i[a0], i[a1], i[a2]}, sj[3] = {j[b3], j[mi[a1]], j[mi[a2]]};
				const uint8 ci[3] = {0, 1, 2}, cj[3] = {3, 1, 2};
				for (int32 k = 0; k < 3; ++k) {
					o.sommet[k] = si[k];
					o.corner[k] = ci[k];
					o.sommet[3 + k] = sj[k];
					o.corner[3 + k] = cj[k];
				}
				o.corners[0] = si[0];
				o.corners[1] = si[1];
				o.corners[2] = si[2];
				o.corners[3] = sj[0];
				o.lu = ClSpread(p[a0], p[a1]);
				o.lv = ClSpread(p[a0], p[a2]);
				return true;
			}

			inline int32 ClSide(float32 l, float32 texel, int32 maxi) {
				const int32 k = (int32)math::NkCeil(l / texel) + 1;
				return k < 2 ? 2 : (k > maxi ? maxi : k);
			}

			// le rangement en etageres, des plus hautes aux plus basses ; rend le nombre de tranches
			int32 ClRanger(NkVector<ClSurface> &s, const NkVector<int32> &order, int32 W, int32 H,
						   NkVector<NkClRect> &r) {
				int32 x = 0, y = 0, h = 0, t = 0;
				for (usize k = 0; k < order.Size(); ++k) {
					const ClSurface &f = s[(usize)order[k]];
					if (x + f.nu > W) {
						x = 0;
						y += h;
						h = 0;
					}
					if (y + f.nv > H) {
						x = 0;
						y = 0;
						h = 0;
						++t;
					}
					NkClRect &o = r[(usize)order[k]];
					o.x = x;
					o.y = y;
					o.slice = t;
					o.nu = f.nu;
					o.nv = f.nv;
					x += f.nu;
					h = h > f.nv ? h : f.nv;
				}
				return t + 1;
			}

			// le texel d'une surface : selon sa distance a l'oeil le plus proche (NkClSettings::parMetre)
			float32 ClWantedTexel(const NkClSettings &r, const NkVertex3D *s, const ClSurface &f) {
				const usize ny = r.yeux.Size() / 3u;
				if (!(r.parMetre > 0.f) || ny == 0u)
					return r.texel;
				float32 P[3][3], c[3];
				for (int32 q = 0; q < 3; ++q)
					ClRead(s[f.corners[q]].pos, P[q]);
				for (int32 q = 0; q < 3; ++q) // le milieu du parallelogramme, ou celui de l'hypotenuse
					c[q] = 0.5f * (P[1][q] + P[2][q]);
				float32 d = 1e30f;
				for (usize k = 0; k < ny; ++k)
					d = math::NkMin(d, ClSpread(c, r.yeux.Data() + k * 3u));
				d = math::NkMax(d - 0.5f * ClSpread(P[1], P[2]),
								0.f); // le point le plus proche de la surface, a peu pres
				return math::NkMin(math::NkMax(d * r.parMetre, r.texel), math::NkMax(r.texelMax, r.texel));
			}

			inline float32 ClLum(const float32 *c) {
				return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			}

			// deux eclairements assez differents pour que leur melange se voie : `rapport` entre eux
			inline bool ClDiffers(float32 a, float32 b, float32 rapport) {
				return math::NkMax(a, b) > rapport * math::NkMin(a, b) + 1e-6f;
			}

			// DEUX POINTS SE VOIENT-ILS ? Le segment est souleve selon les normales (une surface courbe ne se coupe pas
			// elle-meme), sans depasser ce qui est pose juste au-dessus (`proche` : la distance des surfaces vues).
			bool ClSeVoient(const float32 *p, const float32 *n, const float32 *pj, const float32 *nj, float32 nearby) {
				const float32 h = math::NkMin(0.2f * ClSpread(p, pj), 0.3f * nearby);
				float32 o[3], d[3], tr[3];
				for (int32 q = 0; q < 3; ++q) {
					o[q] = p[q] + n[q] * h;
					d[q] = pj[q] + nj[q] * h - o[q];
				}
				const float32 l = math::NkSqrt(ClPoint(d, d));
				if (!(l > 1e-4f) || !ClNormer(d))
					return true;
				return !NkTcRayTransmission(o, d, l, tr) || ClLum(tr) > 0.3f; // sans scene preparee : comme avant
			}

			// LE LISSAGE DE L'INDIRECT (le bruit des tirages) entre POINTS voisins dans le monde, d'une surface a
			// l'autre : un rectangle de deux texels (une surface courbe, une lame) n'avait rien a lisser chez lui.
			// Poids : la distance, la normale, l'ecart au plan. Un point enferme (ok = 0) ne donne rien et reprend ses
			// voisins ; ok passe a 1. (21/12/2026) LE LONG DES ARETES (NkClSettings::aretes). `pente` : par point, la
			// moyenne des directions des rayons pesees par 1 / distance, ramenee au plan : pres d'une arete, elle
			// pointe vers elle (0,59 sur l'arete d'un mur, vers 0 au milieu d'un pan). Le lissage devient une ellipse :
			// la portee d'avant vers l'arete, celle de `lisse` le long d'elle ; au-dela de la portee d'avant, seuls
			// comptent les points de la meme arete, a la meme distance. NK_CARTE_ARETES_MUTATION=1 (contre-epreuve) :
			// l'ellipse tournee d'un quart de tour, le bruit reste le long du joint.
			constexpr float32 kClPenteMin = 0.25f;

			// La portee du lissage d'un point valide (m), d'apres la distance moyenne de ce qu'il voit
			inline float32 ClPortee(const NkClSettings &r, float32 tx, float32 nearby) {
				return math::NkMin(r.lisse * tx, math::NkMax(1.5f * tx, r.lisseParDistance * nearby));
			}

			void ClLisser(threading::NkThreadPool &pool, const NkClAtlas &a, const NkClSettings &r,
						  const NkVector<float32> &nearby, const NkVector<float32> &pente, NkVector<float32> &dir,
						  NkVector<float32> &ind, NkVector<uint8> &ok) {
				static const bool mutation = [] {
					const char *v = env::GetEnvVar("NK_CARTE_ARETES_MUTATION");
					return v && v[0] == '1';
				}();
				const bool aretes = r.aretes && pente.Size() == a.pos.Size();
				const usize N = a.tx.Size();
				const float32 *pos = a.pos.Data(), *nor = a.nor.Data();
				float32 txMax = 0.f;
				for (usize k = 0; k < N; ++k)
					txMax = math::NkMax(txMax, a.tx[k]);
				// les points ranges par case : deux niveaux de cases suffiraient, un seul de cote moyen est plus simple
				const float32 side = math::NkMax(1e-3f, math::NkMin(0.15f, r.lisse * txMax));
				auto key = [side](const float32 *p, int32 dx, int32 dy, int32 dz) {
					const int32 x = (int32)math::NkFloor(p[0] / side) + dx, y = (int32)math::NkFloor(p[1] / side) + dy,
								z = (int32)math::NkFloor(p[2] / side) + dz;
					return ClBlend(((uint64)(uint32)x << 42) ^ ((uint64)(uint32)y << 21) ^ (uint64)(uint32)z);
				};
				usize cap = 1u;
				while (cap < N)
					cap <<= 1u;
				NkVector<int32> head, next;
				head.Resize(cap, -1);
				next.Resize(N, -1);
				for (usize k = 0; k < N; ++k) {
					const usize h = (usize)key(pos + k * 3u, 0, 0, 0) & (cap - 1u);
					next[k] = head[h];
					head[h] = (int32)k;
				}
				NkVector<float32> D = dir, I = ind;
				NkVector<uint8> O = ok;
				ClParalleler(
					pool, (nk_size)N,
					[&](nk_size kk) {
						const usize k = (usize)kk;
						// un point enferme cherche ses voisins valides plus loin ; un point valide se lisse selon ce
						// qu'il voit
						const float32 ray = O[k] ? ClPortee(r, a.tx[k], nearby[k])
												 : (r.murs ? 1.6f : 3.f) * a.tx[k]; // `murs` : son cote du mur
						const float32 rr = math::NkMin(ray, 4.f * side);
						const float32 lk = ClLum(I.Data() + k * 3u);
						const float32 *p = pos + k * 3u, *n = nor + k * 3u;
						// (21/12/2026) l'ellipse pres d'une arete : `gk` vers elle, `bk` le long, `rl` la portee le
						// long
						const float32 *pk = aretes ? pente.Data() + k * 3u : nullptr;
						float32 gk[3] = {0.f, 0.f, 0.f}, bk[3] = {0.f, 0.f, 0.f}, lgk = 0.f;
						const float32 rl = math::NkMin(r.lisse * a.tx[k], 4.f * side);
						bool ellipse = false;
						if (aretes && O[k] && rl > 1.05f * rr) {
							lgk = math::NkSqrt(ClPoint(pk, pk));
							ellipse = lgk > kClPenteMin;
							for (int32 q = 0; q < 3 && ellipse; ++q)
								gk[q] = pk[q] / lgk;
							const float32 cr[3] = {n[1] * gk[2] - n[2] * gk[1], n[2] * gk[0] - n[0] * gk[2],
												   n[0] * gk[1] - n[1] * gk[0]};
							for (int32 q = 0; q < 3; ++q) {
								bk[q] = mutation ? gk[q] : cr[q];
								gk[q] = mutation ? cr[q] : gk[q];
							}
						}
						const int32 c = (int32)math::NkCeil((ellipse ? rl : rr) / side);
						const float32 s2 =
							1.f / math::NkMax(rr * rr * 0.25f, 1e-12f); // ecart type : la moitie du rayon
						float32 si[3] = {0.f, 0.f, 0.f}, sd[3] = {0.f, 0.f, 0.f}, w = 0.f;
						for (int32 dz = -c; dz <= c; ++dz)
							for (int32 dy = -c; dy <= c; ++dy)
								for (int32 dx = -c; dx <= c; ++dx) {
									// une case hors de portee, ou loin du plan du point : rien a y prendre
									const float32 m[3] = {
										((float32)(int32)math::NkFloor(p[0] / side) + (float32)dx + 0.5f) * side - p[0],
										((float32)(int32)math::NkFloor(p[1] / side) + (float32)dy + 0.5f) * side - p[1],
										((float32)(int32)math::NkFloor(p[2] / side) + (float32)dz + 0.5f) * side -
											p[2]};
									if (math::NkFabs(ClPoint(m, n)) > 0.87f * side + 0.25f * rr)
										continue;
									for (int32 j = head[(usize)key(p, dx, dy, dz) & (cap - 1u)]; j >= 0;
										 j = next[(usize)j]) {
										if (!O[(usize)j])
											continue;
										const float32 *pj = pos + (usize)j * 3u, *nj = nor + (usize)j * 3u;
										const float32 e[3] = {pj[0] - p[0], pj[1] - p[1], pj[2] - p[2]};
										const float32 d2 = ClPoint(e, e), cn = ClPoint(n, nj);
										float32 ex = d2 * s2; // l'ecart au carre, en ecarts types de la gaussienne
										if (ellipse) {
											if (cn < 0.8f)
												continue;
											const float32 eg = ClPoint(e, gk), eb = ClPoint(e, bk);
											const float32 m2 = (d2 - eb * eb) / (rr * rr) + eb * eb / (rl * rl);
											if (m2 > 1.f || math::NkFabs(eg) > rr)
												continue;
											if (d2 > rr * rr) { // plus loin que la portee d'avant : la meme arete, a la
																// meme distance
												const float32 *pj2 = pente.Data() + (usize)j * 3u;
												const float32 lj2 = math::NkSqrt(ClPoint(pj2, pj2));
												const float32 rp = nearby[(usize)j] / math::NkMax(nearby[k], 1e-6f);
												if (lj2 < kClPenteMin || ClPoint(pj2, pk) < 0.9f * lj2 * lgk ||
													rp > 1.6f || rp < 0.625f)
													continue;
											}
											ex = 4.f * m2;
										} else if (d2 > rr * rr || cn < 0.8f)
											continue;
										const float32 h = ClPoint(e, n);
										const float32 pl = 1.f - math::NkMin(1.f, math::NkFabs(h) / (0.25f * rr));
										float32 q = math::NkExp(-0.5f * ex) * (cn - 0.8f) * 5.f * pl * a.tx[(usize)j] *
													a.tx[(usize)j];
										if (r.murs && q > 0.f && (usize)j != k) {
											const float32 lj = ClLum(I.Data() + (usize)j * 3u);
											if (!O[k]) { // enferme : les voisins des deux cotes d'un mur, le cote
														 // sombre l'emporte
												const float32 t = lj + ClLum(D.Data() + (usize)j * 3u) + 1e-5f;
												q /= t * t;
											} else if (ClDiffers(
														   lk, lj,
														   1.5f) && // un rayon seulement la ou le melange se verrait
													   !ClSeVoient(p, n, pj, nj,
																   math::NkMin(nearby[k], nearby[(usize)j])))
												continue;
										}
										w += q;
										for (int32 b = 0; b < 3; ++b) {
											si[b] += I[(usize)j * 3u + (usize)b] * q;
											sd[b] += D[(usize)j * 3u + (usize)b] * q;
										}
									}
								}
						if (!(w > 0.f))
							return;
						for (int32 b = 0; b < 3; ++b) {
							ind[k * 3u + (usize)b] = si[b] / w;
							if (!O[k])
								dir[k * 3u + (usize)b] = sd[b] / w;
						}
						ok[k] = 1u;
					},
					(nk_size)256);
			}

			// uv2 est ecrit PAR TRIANGLE : chaque sommet ne sert qu'a un triangle
			bool ClSommetsSeuls(const uint32 *indices, usize nIndices, usize nSommets) {
				NkVector<uint8> vu;
				vu.Resize(nSommets, (uint8)0u);
				for (usize k = 0; k < nIndices; ++k) {
					if (indices[k] >= nSommets || vu[indices[k]] != 0u)
						return false;
					vu[indices[k]] = 1u;
				}
				return true;
			}

			// le sommet a (1 - t) + b t ; la couleur (une teinte par face) est celle de a
			NkVertex3D ClVertexBlend(const NkVertex3D &a, const NkVertex3D &b, float32 t) {
				NkVertex3D o = a;
				const float32 s = 1.f - t;
				o.pos = {a.pos.x * s + b.pos.x * t, a.pos.y * s + b.pos.y * t, a.pos.z * s + b.pos.z * t};
				float32 n[3] = {a.normal.x * s + b.normal.x * t, a.normal.y * s + b.normal.y * t,
								a.normal.z * s + b.normal.z * t};
				if (ClNormer(n))
					o.normal = {n[0], n[1], n[2]};
				float32 g[3] = {a.tangent.x * s + b.tangent.x * t, a.tangent.y * s + b.tangent.y * t,
								a.tangent.z * s + b.tangent.z * t};
				if (ClNormer(g))
					o.tangent = {g[0], g[1], g[2]};
				o.uv = {a.uv.x * s + b.uv.x * t, a.uv.y * s + b.uv.y * t};
				return o;
			}

		} // namespace

		usize NkClDiviser(NkVector<NkVertex3D> &sommets, NkVector<uint32> &indices, float32 side) {
			if (!(side > 0.f) || indices.Size() < 3u || !ClSommetsSeuls(indices.Data(), indices.Size(), sommets.Size()))
				return 0u;
			const usize before = indices.Size() / 3u;
			NkVector<NkVertex3D> os;
			NkVector<uint32> oi;
			os.Reserve(sommets.Size());
			oi.Reserve(indices.Size());
			auto set = [&](const NkVertex3D &a, const NkVertex3D &b, const NkVertex3D &c) {
				const NkVertex3D *t[3] = {&a, &b, &c};
				for (int32 q = 0; q < 3; ++q) {
					oi.PushBack((uint32)os.Size());
					os.PushBack(*t[q]);
				}
			};
			NkVector<NkVertex3D> stack;
			for (usize k = 0; k + 2u < indices.Size(); k += 3u) {
				ClSurface f;
				if (k + 5u < indices.Size() &&
					ClPaire(sommets.Data(), indices.Data() + k, indices.Data() + k + 3u, f)) {
					const int32 ku = (int32)math::NkCeil(f.lu / side), kv = (int32)math::NkCeil(f.lv / side);
					if (ku <= 1 && kv <= 1) {
						for (usize q = 0; q < 6u; q += 3u)
							set(sommets[indices[k + q]], sommets[indices[k + q + 1u]], sommets[indices[k + q + 2u]]);
					} else {
						const NkVertex3D C[4] = {sommets[f.corners[0]], sommets[f.corners[1]], sommets[f.corners[2]],
												 sommets[f.corners[3]]};
						auto corner = [&](int32 i, int32 j) {
							const float32 u = (float32)i / (float32)ku, v = (float32)j / (float32)kv;
							return ClVertexBlend(ClVertexBlend(C[0], C[1], u), ClVertexBlend(C[2], C[3], u), v);
						};
						for (int32 j = 0; j < kv; ++j)
							for (int32 i = 0; i < ku; ++i) {
								const NkVertex3D c0 = corner(i, j), c1 = corner(i + 1, j), c2 = corner(i, j + 1),
												 c3 = corner(i + 1, j + 1);
								set(c0, c1, c2); // le sens du premier triangle, garde
								set(c3, c2, c1);
							}
					}
					k += 3u;
					continue;
				}
				stack.Clear();
				for (usize q = 0; q < 3u; ++q)
					stack.PushBack(sommets[indices[k + q]]);
				while (stack.Size() >= 3u) {
					const usize h = stack.Size();
					const NkVertex3D a = stack[h - 3u], b = stack[h - 2u], c = stack[h - 1u];
					stack.Resize(h - 3u);
					float32 p[3][3];
					ClRead(a.pos, p[0]);
					ClRead(b.pos, p[1]);
					ClRead(c.pos, p[2]);
					// les deux cotes de son rectangle : les deux plus COURTS (ClTriangle part du plus grand angle)
					const float32 l[3] = {ClSpread(p[1], p[2]), ClSpread(p[2], p[0]), ClSpread(p[0], p[1])};
					const int32 k0 = (l[0] >= l[1] && l[0] >= l[2]) ? 0 : (l[1] >= l[2] ? 1 : 2);
					if (math::NkMax(l[(k0 + 1) % 3], l[(k0 + 2) % 3]) <= side || h > 3000u) {
						set(a, b, c);
						continue;
					}
					const NkVertex3D ab = ClVertexBlend(a, b, 0.5f), bc = ClVertexBlend(b, c, 0.5f),
									 ca = ClVertexBlend(c, a, 0.5f);
					const NkVertex3D q4[12] = {a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca};
					for (int32 q = 0; q < 12; ++q)
						stack.PushBack(q4[q]);
				}
			}
			sommets.Swap(os);
			indices.Swap(oi);
			return indices.Size() / 3u - before;
		}

		bool NkClPlacer(const NkSdGrid &g, NkClMesh *m, usize n, const NkClSettings &r, NkClAtlas &a) {
			a = NkClAtlas{};
			if (!m || n == 0u || g.nx < 2 || g.ny < 2 || g.nz < 2 || !(r.texel > 0.f) || r.rays < 8)
				return false;
			a.W = g.nx * kSdTile;
			a.H = g.nz * kSdTile;
			a.base = g.ny * 2;
			NkVector<ClSurface> surf;
			for (usize i = 0; i < n; ++i) {
				NkClMesh &M = m[i];
				if (M.excluded || !M.sommets || !M.indices || M.nIndices < 3u)
					continue;
				if (!ClSommetsSeuls(M.indices, M.nIndices, M.nSommets)) // des sommets partages : les sondes
					continue;
				for (usize k = 0; k + 2u < M.nIndices; k += 3u) {
					ClSurface f;
					f.maillage = (uint32)i;
					if (k + 5u < M.nIndices && ClPaire(M.sommets, M.indices + k, M.indices + k + 3u, f))
						k += 3u;
					else if (!ClTriangle(M.sommets, M.indices + k, f))
						continue;
					if (f.lu < f.lv) { // la longueur en u : les etageres restent basses
						const float32 l = f.lu;
						f.lu = f.lv;
						f.lv = l;
						const uint32 c = f.corners[1];
						f.corners[1] = f.corners[2];
						f.corners[2] = c;
						for (int32 q = 0; q < (int32)f.n; ++q)
							f.corner[q] = (uint8)(((f.corner[q] & 1u) << 1u) | ((f.corner[q] >> 1u) & 1u));
					}
					f.texel = ClWantedTexel(r, M.sommets, f);
					surf.PushBack(f);
				}
			}
			if (surf.Empty())
				return false;
			NkVector<int32> order;
			order.Resize(surf.Size());
			a.rects.Resize(surf.Size());
			a.texel = r.texel;
			for (int32 attempt = 0; attempt < 24; ++attempt) {
				const float32 ech = a.texel / r.texel; // l'elargissement commun quand les tranches manquent
				for (usize k = 0; k < surf.Size(); ++k) {
					order[k] = (int32)k;
					surf[k].nu = ClSide(surf[k].lu, surf[k].texel * ech, a.W);
					surf[k].nv = ClSide(surf[k].lv, surf[k].texel * ech, a.H);
				}
				const ClSurface *ps = surf.Data();
				NkSort(order.Data(), order.Data() + order.Size(), [ps](int32 x, int32 y) {
					const ClSurface &A = ps[x], &B = ps[y];
					return A.nv > B.nv || (A.nv == B.nv && (A.nu > B.nu || (A.nu == B.nu && x < y)));
				});
				a.tranches = ClRanger(surf, order, a.W, a.H, a.rects);
				if (a.tranches <= r.tranchesMax && a.base + a.tranches <= 2048)
					break;
				a.tranches = 0;
				a.texel *= 1.15f;
			}
			if (a.tranches == 0)
				return false;
			usize texels = 0u;
			for (usize k = 0; k < a.rects.Size(); ++k) {
				a.rects[k].premier = texels;
				texels += (usize)a.rects[k].nu * (usize)a.rects[k].nv;
			}
			a.point.Resize(texels);
			// LES POINTS : deux texels a la meme place (1 mm) et de meme normale partagent leur point -- moins de
			// rayons, et aucune couture entre deux triangles voisins d'une surface courbe
			usize cap = 1u;
			while (cap < texels * 2u)
				cap <<= 1u;
			NkVector<int32> table;
			table.Resize(cap, -1);
			NkVector<uint64> keys;
			for (usize k = 0; k < surf.Size(); ++k) {
				const ClSurface &f = surf[k];
				const NkClRect &R = a.rects[k];
				const NkVertex3D *s = m[f.maillage].sommets;
				float32 P[3][3], N[4][3];
				for (int32 q = 0; q < 3; ++q)
					ClRead(s[f.corners[q]].pos, P[q]);
				for (int32 q = 0; q < 4; ++q)
					ClRead(s[f.corners[q]].normal, N[q]);
				if (!f.paire)
					for (int32 q = 0; q < 3; ++q)
						N[3][q] = N[1][q] + N[2][q] - N[0][q];
				const float32 du = 1.f / (float32)(R.nu - 1), dv = 1.f / (float32)(R.nv - 1);
				// le retrait du bord (l'arete d'un mur et du sol) : un cinquieme de texel, 1 cm au plus
				const float32 mu = math::NkMin(0.2f * du, 0.01f / math::NkMax(f.lu, 1e-4f));
				const float32 mv = math::NkMin(0.2f * dv, 0.01f / math::NkMax(f.lv, 1e-4f));
				for (int32 j = 0; j < R.nv; ++j)
					for (int32 i = 0; i < R.nu; ++i) {
						float32 u = (float32)i * du, v = (float32)j * dv;
						if (!f.paire && u + v > 1.f) { // au-dela de l'hypotenuse : ramene dessus
							const float32 d = 0.5f * (u + v - 1.f);
							u -= d;
							v -= d;
						}
						float32 no[3], exact[3];
						for (int32 q = 0; q < 3; ++q) {
							exact[q] = P[0][q] + (P[1][q] - P[0][q]) * u + (P[2][q] - P[0][q]) * v;
							no[q] = (N[0][q] * (1.f - u) + N[1][q] * u) * (1.f - v) +
									(N[2][q] * (1.f - u) + N[3][q] * u) * v;
						}
						if (!ClNormer(no)) {
							ClRead(s[f.corners[0]].normal, no);
							(void)ClNormer(no);
						}
						uint64 key = 0x1F3Au;
						for (int32 q = 0; q < 3; ++q) {
							key = ClBlend(key ^ (uint64)(uint32)(int32)math::NkFloor(exact[q] * 1000.f + 0.5f));
							key = ClBlend(key ^ (uint64)(uint32)(int32)math::NkFloor(no[q] * 32.f + 0.5f));
						}
						usize h = (usize)key & (cap - 1u);
						while (table[h] >= 0 && keys[(usize)table[h]] != key)
							h = (h + 1u) & (cap - 1u);
						if (table[h] < 0) {
							table[h] = (int32)keys.Size();
							keys.PushBack(key);
							float32 uu = math::NkMin(math::NkMax(u, mu), 1.f - mu),
									vv = math::NkMin(math::NkMax(v, mv), 1.f - mv);
							if (!f.paire && uu + vv > 1.f - mu) {
								const float32 d = 0.5f * (uu + vv - 1.f + mu);
								uu = math::NkMax(uu - d, 0.f);
								vv = math::NkMax(vv - d, 0.f);
							}
							for (int32 q = 0; q < 3; ++q) {
								// decolle de 2 mm
								a.pos.PushBack(P[0][q] + (P[1][q] - P[0][q]) * uu + (P[2][q] - P[0][q]) * vv +
											   no[q] * 0.002f);
								a.nor.PushBack(no[q]);
							}
							a.tx.PushBack(f.texel * a.texel / r.texel);
						}
						a.point[R.premier + (usize)j * (usize)R.nu + (usize)i] = table[h];
					}
				// uv2 : les coins au centre de leurs texels
				for (int32 q = 0; q < (int32)f.n; ++q) {
					NkVertex3D &V = m[f.maillage].sommets[f.sommet[q]];
					V.uv2.x = (float32)(R.x + ((f.corner[q] & 1u) ? R.nu - 1 : 0)) + 0.5f;
					V.uv2.y = (float32)((a.base + R.slice) * a.H + R.y + ((f.corner[q] & 2u) ? R.nv - 1 : 0)) + 0.5f;
				}
			}
			return true;
		}

		bool NkClBancDirect(const NkClAtlas &a, const NkClSettings &r, usize n, int32 tirages, NkClBench &b,
							threading::NkThreadPool *group) {
			b = NkClBench{};
			const usize N = a.pos.Size() / 3u;
			if (N == 0u || n == 0u || tirages < 1)
				return false;
			n = math::NkMin(n, N);
			threading::NkThreadPool &pool = group ? *group : threading::NkThreadPool::GetGlobal();
			NkVector<float32> l; // par point : reference, cuit, mute ; negatif : refuse
			l.Resize(n * 3u, -1.f);
			ClParalleler(
				pool, (nk_size)n,
				[&](nk_size kk) {
					const usize k = (usize)kk, q = (usize)((uint64)kk * (uint64)N / (uint64)n);
					const float32 *p = a.pos.Data() + q * 3u, *no = a.nor.Data() + q * 3u;
					const float32 seuils[3] = {-(float32)tirages, r.threshold, r.threshold};
					for (usize m = 0; m < 3u; ++m) {
						float32 c[3];
						if (NkTcEclairementDirect(p, no, seuils[m], c, nullptr, m == 2u))
							l[k * 3u + m] = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
					}
				},
				(nk_size)8);
			for (usize k = 0; k < n; ++k) {
				if (l[k * 3u] < 0.f || l[k * 3u + 1u] < 0.f || l[k * 3u + 2u] < 0.f)
					return false;
				const usize q = (usize)((uint64)k * (uint64)N / (uint64)n);
				const float32 ny = a.nor[q * 3u + 1u];
				const int32 o = ny < -0.7f ? 0 : (ny > 0.7f ? 1 : 2);
				b.reference[o] += (float64)l[k * 3u];
				b.cuit[o] += (float64)l[k * 3u + 1u];
				b.mute[o] += (float64)l[k * 3u + 2u];
				b.points[o]++;
			}
			return true;
		}

		float32 NkClClampPeaks(const float32 *rad, int32 n, float32 factor) {
			float32 s = 0.f, m = 0.f;
			int32 bons = 0;
			for (int32 i = 0; i < n; ++i) {
				const float32 l = 0.2126f * rad[i * 3] + 0.7152f * rad[i * 3 + 1] + 0.0722f * rad[i * 3 + 2];
				if (!(l >= 0.f && l < 1e6f))
					continue;
				s += l;
				m = math::NkMax(m, l);
				++bons;
			}
			return bons > 1 ? math::NkMax(factor * (s - m) / (float32)(bons - 1), 1e-4f) : 1e6f;
		}

		// ── (09/12/2026) LE DIAGNOSTIC DE LA CUISSON EN DES POINTS (NkClSettings::diag) ───────────────────
		// Sans effet sur la carte : il lit les tableaux de la cuisson a trois etapes (brut, lisse, texels ecrits) et
		// relance les rayons de l'indirect de quelques points avec leurs graines. Rien sans `diag`.
		namespace {
			using ClBatchRays = bool (*)(const float32 *, int32, const float32 *, int32, const uint64 *, float32,
										 const NkTcSettings &, float32 *, float32 *, uint8 *, uint64 *);

			struct ClDiag {
					NkVector<int32>
						quel; ///< par point de la carte : 1 + sa place dans `pts` (0 : aucun point du diagnostic)
					NkVector<int32> pts;   ///< les points retenus, ranges par point du diagnostic
					NkVector<int32> begin; ///< par point du diagnostic : sa place dans `pts` (nDiag + 1 valeurs)
					NkVector<float32> rawD, rawI, lisseD, lisseI; ///< par point retenu : des luminances
					NkVector<uint8> enferme;
			};

			void ClPickDiagonal(const NkClAtlas &a, const NkClSettings &r, ClDiag &d) {
				const usize N = a.pos.Size() / 3u;
				d.quel.Resize(N, 0);
				d.begin.PushBack(0);
				const float32 R2 = r.radiusDiagnostic * r.radiusDiagnostic;
				for (int32 j = 0; j < r.nDiag; ++j) {
					const float32 *P = r.diag + (usize)j * 6u;
					float32 nn[3] = {P[3], P[4], P[5]};
					(void)ClNormer(nn);
					int32 taken = 0;
					for (usize k = 0; k < N && taken < 4096; ++k) {
						const float32 *p = a.pos.Data() + k * 3u;
						const float32 e[3] = {p[0] - P[0], p[1] - P[1], p[2] - P[2]};
						if (d.quel[k] != 0 || ClPoint(e, e) > R2 || ClPoint(a.nor.Data() + k * 3u, nn) < 0.7071f)
							continue;
						d.quel[k] = (int32)d.pts.Size() + 1;
						d.pts.PushBack((int32)k);
						++taken;
					}
					d.begin.PushBack((int32)d.pts.Size());
				}
				d.rawD.Resize(d.pts.Size(), 0.f);
				d.rawI.Resize(d.pts.Size(), 0.f);
				d.lisseD.Resize(d.pts.Size(), 0.f);
				d.lisseI.Resize(d.pts.Size(), 0.f);
				d.enferme.Resize(d.pts.Size(), (uint8)0u);
			}

			// LES RAYONS DE L'INDIRECT DU POINT k, comme NkClBake les a lances : memes graines (decalees d'un cran sous
			// `diagMutation`), memes directions (copie exacte : la fermeture le prouve), memes tours, meme borne des
			// pics, meme traceur (`fn` si la cuisson a garde la carte graphique). Par classe c (0 ciel libre, 1 ciel a
			// travers une vitre, 2 surface vue de face, 3 arriere d'une surface) : cls[2c] += pi / nb x la luminance
			// sommee, cls[2c + 1] += la part des rayons ; `clsProc` : la meme chose par le traceur du processeur (son
			// propre tirage). Rend l'indirect relance (la luminance de pi / nb x la somme par canal, comme la cuisson),
			// ou -1 (refus).
			float32 ClDiagPoint(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &sondes,
								const NkTcSettings &tc, int32 n, int32 tours, ClBatchRays fn, usize k, float64 *cls,
								float64 *clsProc) {
				const float32 *no = a.nor.Data() + k * 3u, *po = a.pos.Data() + k * 3u;
				float32 dirs[64 * 3], rad[64 * 3], dist[64], radp[64 * 3], distp[64];
				uint8 dos[64], dosp[64];
				float32 acc[3] = {0.f, 0.f, 0.f};
				float64 c8[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
						p8[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
				int32 faits = 0, dosN = 0;
				for (int32 tour = 0; tour < tours; ++tour) {
					if (tour > 0 && !((float32)dosN <= sondes.backThreshold * (float32)(n * faits)))
						break;
					const uint64 gr = ClBlend((uint64)k * 64u + (uint64)tour + 0xC1A0u + (r.diagMutation ? 1u : 0u));
					float32 T[3] = {math::NkFabs(no[0]) < 0.9f ? 1.f : 0.f, math::NkFabs(no[0]) < 0.9f ? 0.f : 1.f,
									0.f};
					const float32 pr = ClPoint(T, no);
					for (int32 q = 0; q < 3; ++q)
						T[q] -= pr * no[q];
					(void)ClNormer(T);
					const float32 B[3] = {no[1] * T[2] - no[2] * T[1], no[2] * T[0] - no[0] * T[2],
										  no[0] * T[1] - no[1] * T[0]};
					const float32 r1 = ClUnite(ClBlend(gr ^ 0x51u)), r2 = ClUnite(ClBlend(gr ^ 0xA7u));
					for (int32 i = 0; i < n; ++i) {
						float32 u1 = ((float32)i + r1) / (float32)n, u2 = (float32)i * 0.61803399f + r2;
						u2 -= math::NkFloor(u2);
						const float32 ra = math::NkSqrt(u1), z = math::NkSqrt(math::NkMax(1.f - u1, 1e-6f)),
									  ph = 6.2831853f * u2;
						const float32 cx = ra * math::NkCos(ph), cy = ra * math::NkSin(ph);
						for (int32 q = 0; q < 3; ++q)
							dirs[i * 3 + q] = T[q] * cx + B[q] * cy + no[q] * z;
					}
					uint64 ry = 0;
					if (!(fn && fn(po, 1, dirs, n, &gr, 1e4f, tc, rad, dist, dos, &ry)) &&
						!NkTcProbeRays(po, dirs, n, gr, 1e4f, tc, rad, dist, dos, &ry))
						return -1.f;
					if (!NkTcProbeRays(po, dirs, n, gr, 1e4f, tc, radp, distp, dosp, &ry))
						return -1.f;
					if (r.pic > 0.f) { // la borne des pics de NkClBake, a l'identique
						const float32 b = NkClClampPeaks(rad, n, r.pic);
						for (int32 i = 0; i < n; ++i) {
							float32 *L = rad + i * 3;
							const float32 l = 0.2126f * L[0] + 0.7152f * L[1] + 0.0722f * L[2];
							if (l >= 0.f && l < 1e6f && l > b)
								for (int32 q = 0; q < 3; ++q)
									L[q] *= b / l;
						}
					}
					float32 s[3] = {0.f, 0.f, 0.f};
					for (int32 i = 0; i < n; ++i) {
						const float32 *L = rad + i * 3, *Lp = radp + i * 3;
						const bool bon =
							L[0] == L[0] && L[1] == L[1] && L[2] == L[2] && L[0] < 1e6f && L[1] < 1e6f && L[2] < 1e6f;
						if (bon)
							for (int32 q = 0; q < 3; ++q)
								s[q] += L[q];
						dosN += dos[i] == 1u ? 1 : 0;
						float32 tr[3] = {0.f, 0.f, 0.f};
						const bool vitre =
							dos[i] == 0u && NkTcRayTransmission(po, dirs + i * 3, 1e4f, tr) && ClLum(tr) > 0.f;
						const int32 c = dos[i] == 2u ? 0 : (dos[i] == 1u ? 3 : (vitre ? 1 : 2));
						c8[c * 2] += bon ? (float64)ClLum(L) : 0.0;
						c8[c * 2 + 1] += 1.0;
						float32 trp[3] = {0.f, 0.f, 0.f};
						const bool vitrep =
							dosp[i] == 0u && NkTcRayTransmission(po, dirs + i * 3, 1e4f, trp) && ClLum(trp) > 0.f;
						const int32 cp = dosp[i] == 2u ? 0 : (dosp[i] == 1u ? 3 : (vitrep ? 1 : 2));
						const bool bonp = Lp[0] == Lp[0] && Lp[1] == Lp[1] && Lp[2] == Lp[2] && Lp[0] < 1e6f &&
										  Lp[1] < 1e6f && Lp[2] < 1e6f;
						p8[cp * 2] += bonp ? (float64)ClLum(Lp) : 0.0;
						p8[cp * 2 + 1] += 1.0;
					}
					++faits;
					for (int32 q = 0; q < 3; ++q)
						acc[q] += s[q];
				}
				const float32 nb = (float32)(n * math::NkMax(faits, 1));
				for (int32 q = 0; q < 3; ++q)
					acc[q] *= 3.14159265f / nb;
				for (int32 c = 0; c < 4; ++c) {
					cls[c * 2] += c8[c * 2] * 3.14159265 / (float64)nb;
					cls[c * 2 + 1] += c8[c * 2 + 1] / (float64)nb;
					clsProc[c * 2] += p8[c * 2] * 3.14159265 / (float64)nb;
					clsProc[c * 2 + 1] += p8[c * 2 + 1] / (float64)nb;
				}
				return ClLum(acc);
			}

			// LE RAPPORT, apres les texels ecrits
			void ClDiagRapport(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &sondes,
							   const NkTcSettings &tc, int32 n, const NkVector<int32> &toursFaits, ClBatchRays fn,
							   const ClDiag &d, const NkSdVolume &v) {
				const usize perSlice = (usize)a.W * (usize)a.H * 4u;
				// les texels ecrits : la luminance de D + I relue du volume, par point du diagnostic ; a part, ceux des
				// points OUVERTS (non enfermes a la cuisson : les surfaces que l'oeil voit ; un point enferme est
				// souvent un mur cache derriere un panneau, a quelques centimetres)
				NkVector<float64> tex, texO;
				NkVector<int32> nTex, nTexO;
				tex.Resize((usize)r.nDiag, 0.0);
				texO.Resize((usize)r.nDiag, 0.0);
				nTex.Resize((usize)r.nDiag, 0);
				nTexO.Resize((usize)r.nDiag, 0);
				for (usize kr = 0; kr < a.rects.Size(); ++kr) {
					const NkClRect &R = a.rects[kr];
					for (int32 y = 0; y < R.nv; ++y)
						for (int32 x = 0; x < R.nu; ++x) {
							const usize t = (usize)y * (usize)R.nu + (usize)x;
							const int32 i = d.quel[(usize)a.point[R.premier + t]] - 1;
							if (i < 0)
								continue;
							int32 j = 0;
							while (j + 1 < r.nDiag && i >= d.begin[(usize)j + 1u])
								++j;
							const uint16 *o = v.texels.Data() + perSlice * (usize)(a.base + R.slice) +
											  ((usize)(R.y + y) * (usize)a.W + (usize)(R.x + x)) * 4u;
							const float32 c[3] = {NkSdFromHalf(o[0]), NkSdFromHalf(o[1]), NkSdFromHalf(o[2])};
							tex[(usize)j] += (float64)ClLum(c);
							nTex[(usize)j]++;
							if (!d.enferme[(usize)i]) {
								texO[(usize)j] += (float64)ClLum(c);
								nTexO[(usize)j]++;
							}
						}
				}
				for (int32 j = 0; j < r.nDiag; ++j) {
					const float32 *P = r.diag + (usize)j * 6u;
					const int32 d0 = d.begin[(usize)j], d1 = d.begin[(usize)j + 1u], m = d1 - d0;
					// par etape, les points OUVERTS (o) et ENFERMES (f) a part
					float64 sDo = 0.0, sDf = 0.0, sIo = 0.0, sIf = 0.0, lDo = 0.0, lDf = 0.0, lIo = 0.0, lIf = 0.0,
							tx = 0.0;
					int32 closed = 0;
					for (int32 i = d0; i < d1; ++i) {
						const bool fe = d.enferme[(usize)i] != 0u;
						(fe ? sDf : sDo) += d.rawD[(usize)i];
						(fe ? sIf : sIo) += d.rawI[(usize)i];
						(fe ? lDf : lDo) += d.lisseD[(usize)i];
						(fe ? lIf : lIo) += d.lisseI[(usize)i];
						closed += fe ? 1 : 0;
						tx += a.tx[(usize)d.pts[(usize)i]];
					}
					const float64 fm = m > 0 ? 1.0 / (float64)m : 0.0;
					const int32 ouverts = m - closed;
					const float64 fo = ouverts > 0 ? 1.0 / (float64)ouverts : 0.0,
								  ff = closed > 0 ? 1.0 / (float64)closed : 0.0;
					NkPrintfOutput("[carte-diag] point %d (%.3f %.3f %.3f ; n %.2f %.2f %.2f) : %d point(s) a moins de "
								   "%.2f m, %d enferme(s) "
								   "(%.1f %%), texel moyen %.4f m ; OUVERTS : BRUT direct %.4f indirect %.4f, LISSE "
								   "direct %.4f indirect %.4f, "
								   "TEXELS ECRITS %.4f (%d) ; ENFERMES : BRUT direct %.4f indirect %.4f, LISSE direct "
								   "%.4f indirect %.4f ; TOUS : "
								   "TEXELS ECRITS %.4f (%d)\n",
								   j, (double)P[0], (double)P[1], (double)P[2], (double)P[3], (double)P[4],
								   (double)P[5], m, (double)r.radiusDiagnostic, closed, 100.0 * (float64)closed * fm,
								   tx * fm, sDo * fo, sIo * fo, lDo * fo, lIo * fo,
								   nTexO[(usize)j] > 0 ? texO[(usize)j] / (float64)nTexO[(usize)j] : 0.0,
								   nTexO[(usize)j], sDf * ff, sIf * ff, lDf * ff, lIf * ff,
								   nTex[(usize)j] > 0 ? tex[(usize)j] / (float64)nTex[(usize)j] : 0.0, nTex[(usize)j]);
					// les rayons relances : jusqu'a 48 points OUVERTS (non enfermes) du point du diagnostic, a pas
					// regulier
					float64 cls[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
							clp[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
					float64 maxDeviation = 0.0, relance = 0.0, raw = 0.0;
					int32 faits = 0, refusal = 0;
					const int32 pas = ouverts > 48 ? ouverts / 48 : 1;
					int32 rank = 0;
					for (int32 i = d0; i < d1 && faits < 48; ++i) {
						if (d.enferme[(usize)i] || (rank++ % pas) != 0)
							continue;
						const float32 e = ClDiagPoint(a, r, sondes, tc, n, toursFaits[(usize)d.pts[(usize)i]], fn,
													  (usize)d.pts[(usize)i], cls, clp);
						if (e < 0.f) {
							++refusal;
							continue;
						}
						const float64 b = d.rawI[(usize)i];
						maxDeviation = math::NkMax(maxDeviation, math::NkFabs((float64)e - b) / math::NkMax(b, 1e-9));
						relance += (float64)e;
						raw += b;
						++faits;
					}
					const float64 f = faits > 0 ? 1.0 / (float64)faits : 0.0;
					NkPrintfOutput(
						"[carte-diag] point %d, RAYONS relances sur %d point(s) ouvert(s) (%d refus, traceur %s%s) : "
						"FERMETURE ecart "
						"relatif max %.3e (indirect relance %.4f, brut %.4f) ; CIEL LIBRE %.4f (%.1f %% des rayons), "
						"CIEL PAR UNE "
						"VITRE %.4f (%.1f %%), SURFACES DE FACE %.4f (%.1f %%), ARRIERES %.4f (%.1f %%) ; le traceur "
						"du processeur : "
						"%.4f (%.1f %%), %.4f (%.1f %%), %.4f (%.1f %%), %.4f (%.1f %%) ; ecretage %.3g, rebonds %d\n",
						j, faits, refusal, fn ? "de la carte graphique" : "du processeur",
						r.diagMutation ? ", GRAINES MUTEES" : "", maxDeviation, relance * f, raw * f, cls[0] * f,
						100.0 * cls[1] * f, cls[2] * f, 100.0 * cls[3] * f, cls[4] * f, 100.0 * cls[5] * f, cls[6] * f,
						100.0 * cls[7] * f, clp[0] * f, 100.0 * clp[1] * f, clp[2] * f, 100.0 * clp[3] * f, clp[4] * f,
						100.0 * clp[5] * f, clp[6] * f, 100.0 * clp[7] * f, (double)tc.ecretage, (int)tc.rebonds);
				}
			}
		} // namespace

		bool NkClBake(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &sondes,
					  bool (*batchRays)(const float32 *, int32, const float32 *, int32, const uint64 *, float32,
										const NkTcSettings &, float32 *, float32 *, uint8 *, uint64 *),
					  NkSdVolume &v, NkClStats *st, threading::NkThreadPool *group) {
			const usize perSlice = (usize)a.W * (usize)a.H * 4u;
			if (!a.Pret() || v.W != a.W || v.H != a.H || v.D != a.base || v.texels.Size() != perSlice * (usize)a.base)
				return false;
			threading::NkThreadPool &pool = group ? *group : threading::NkThreadPool::GetGlobal();
			const usize N = a.pos.Size() / 3u;
			const int32 n = math::NkMin(64, r.rays); // les rayons d'un tour
			const float32 *pos = a.pos.Data(), *nor = a.nor.Data();
			// 1. LE DIRECT : toutes les sources, leurs ombres
			const NkElapsedTime t0 = NkChrono::Now();
			ClDiag diag; // (09/12/2026) NkClSettings::diag ; vide sans lui
			if (r.diag && r.nDiag > 0)
				ClPickDiagonal(a, r, diag);
			NkVector<float32> dir, ind;
			NkVector<uint8> ok;
			NkVector<uint32> nr;
			dir.Resize(N * 3u, 0.f);
			ind.Resize(N * 3u, 0.f);
			ok.Resize(N, 0u);
			nr.Resize(N, 0u);
			ClParalleler(
				pool, (nk_size)N,
				[&](nk_size k) {
					uint64 ry = 0;
					(void)NkTcEclairementDirect(pos + k * 3u, nor + k * 3u, r.threshold, dir.Data() + k * 3u, &ry);
					nr[(usize)k] = (uint32)ry;
				},
				(nk_size)128);
			uint64 rd = 0, ri = 0;
			for (usize k = 0; k < N; ++k)
				rd += nr[k];
			// 2. L'INDIRECT : r.rayons en cosinus par point, en tours de n ; un point enferme au premier tour (dans un
			// mur, sous un meuble) n'en a pas d'autre
			const NkElapsedTime t1 = NkChrono::Now();
			const int32 tours = math::NkMax(1, (r.rays + n - 1) / n);
			// (21/12/2026) `aretes` : jusqu'a quatre fois plus de tours la ou le lissage doit rester court (au
			// plus 64 : au-dela, les graines de deux points voisins se croisent). Sans `aretes` : les tours d'avant.
			const int32 toursMax = r.aretes && r.lisse > 0.f ? math::NkMax(tours, math::NkMin(64, tours * 4)) : tours;
			NkVector<float32>
				pente; // la somme des directions / distance, puis la pente du plan (ClLisser) ; vide sans `aretes`
			if (r.aretes)
				pente.Resize(N * 3u, 0.f);
			NkVector<float32>
				nearby; // la somme des 1 / distance, puis la distance moyenne harmonique des surfaces vues
			NkVector<int32> faits;
			nearby.Resize(N, 0.f);
			faits.Resize(N, 0);
			const int32 lot = math::NkMax(1, 196608 / n);
			NkVector<float32> orig, dirs, rad, dist;
			NkVector<uint8> dos, echec;
			NkVector<uint64> graines;
			NkVector<int32> quels, dosN;
			orig.Resize((usize)lot * 3u);
			dirs.Resize((usize)lot * (usize)n * 3u);
			rad.Resize((usize)lot * (usize)n * 3u);
			dist.Resize((usize)lot * (usize)n);
			dos.Resize((usize)lot * (usize)n);
			echec.Resize((usize)lot);
			graines.Resize((usize)lot);
			dosN.Resize(N, 0);
			bool map = batchRays != nullptr;
			NkTcSettings tc = sondes.tracer;
			if (r.lampes > 0)
				tc.risCandidats = math::NkMin(r.lampes, 32);
			float64 lumAll = 0.0, lumPics = 0.0;
			for (int32 tour = 0; tour < toursMax; ++tour) {
				quels.Clear();
				for (usize k = 0; k < N; ++k) {
					if (tour != 0 && !((float32)dosN[k] <= sondes.backThreshold * (float32)(n * faits[k])))
						continue;
					if (tour >= tours) { // les tours de plus : ou la portee du lissage est sous la moitie de `lisse`
						const float32 dm = (float32)(n * math::NkMax(faits[k], 1)) / math::NkMax(nearby[k], 1e-6f);
						const float32 needed = 0.5f * r.lisse * a.tx[k] / math::NkMax(ClPortee(r, a.tx[k], dm), 1e-6f);
						if ((float32)tour >= (float32)tours * math::NkMin(needed, 4.f))
							continue;
					}
					quels.PushBack((int32)k);
				}
				if (quels.Empty())
					break;
				for (usize begin = 0; begin < quels.Size(); begin += (usize)lot) {
					const int32 mm = (int32)math::NkMin((usize)lot, quels.Size() - begin);
					const int32 *qq = quels.Data() + begin;
					ClParalleler(
						pool, (nk_size)mm,
						[&](nk_size j) {
							const usize k = (usize)qq[j];
							const uint64 gr = ClBlend((uint64)k * 64u + (uint64)tour + 0xC1A0u);
							graines[(usize)j] = gr;
							const float32 *no = nor + k * 3u;
							float32 T[3] = {math::NkFabs(no[0]) < 0.9f ? 1.f : 0.f,
											math::NkFabs(no[0]) < 0.9f ? 0.f : 1.f, 0.f};
							const float32 pr = ClPoint(T, no);
							for (int32 q = 0; q < 3; ++q) {
								T[q] -= pr * no[q];
								orig[(usize)j * 3u + (usize)q] = pos[k * 3u + (usize)q];
							}
							(void)ClNormer(T);
							const float32 B[3] = {no[1] * T[2] - no[2] * T[1], no[2] * T[0] - no[0] * T[2],
												  no[0] * T[1] - no[1] * T[0]};
							const float32 r1 = ClUnite(ClBlend(gr ^ 0x51u)), r2 = ClUnite(ClBlend(gr ^ 0xA7u));
							float32 *d = dirs.Data() + (usize)j * (usize)n * 3u;
							for (int32 i = 0; i < n; ++i) {
								float32 u1 = ((float32)i + r1) / (float32)n, u2 = (float32)i * 0.61803399f + r2;
								u2 -= math::NkFloor(u2);
								const float32 ra = math::NkSqrt(u1), z = math::NkSqrt(math::NkMax(1.f - u1, 1e-6f)),
											  ph = 6.2831853f * u2;
								const float32 cx = ra * math::NkCos(ph), cy = ra * math::NkSin(ph);
								for (int32 q = 0; q < 3; ++q)
									d[i * 3 + q] = T[q] * cx + B[q] * cy + no[q] * z;
							}
						},
						(nk_size)32);
					uint64 ry = 0;
					if (map)
						map = batchRays(orig.Data(), mm, dirs.Data(), n, graines.Data(), 1e4f, tc, rad.Data(),
										dist.Data(), dos.Data(), &ry);
					if (!map) {
						for (int32 j = 0; j < mm; ++j)
							echec[(usize)j] = 0u;
						ClParalleler(
							pool, (nk_size)mm,
							[&](nk_size j) {
								uint64 r0 = 0;
								const usize d = (usize)j * (usize)n;
								if (!NkTcProbeRays(orig.Data() + j * 3u, dirs.Data() + d * 3u, n, graines[(usize)j],
												   1e4f, tc, rad.Data() + d * 3u, dist.Data() + d, dos.Data() + d, &r0))
									echec[(usize)j] = 1u;
							},
							(nk_size)4);
						for (int32 j = 0; j < mm; ++j)
							if (echec[(usize)j])
								return false;
					}
					ri += (uint64)mm * (uint64)n;
					for (int32 j = 0; j < mm; ++j) {
						const usize k = (usize)qq[j], d = (usize)j * (usize)n;
						float32 s[3] = {0.f, 0.f, 0.f};
						if (r.pic > 0.f) { // les pics bornes, avant la somme (NkClSettings::pic)
							const float32 b = NkClClampPeaks(rad.Data() + d * 3u, n, r.pic);
							for (int32 i = 0; i < n; ++i) {
								float32 *L = rad.Data() + (d + (usize)i) * 3u;
								const float32 l = 0.2126f * L[0] + 0.7152f * L[1] + 0.0722f * L[2];
								if (!(l >= 0.f && l < 1e6f))
									continue;
								lumAll += (float64)l;
								if (l > b) {
									lumPics += (float64)(l - b);
									for (int32 q = 0; q < 3; ++q)
										L[q] *= b / l;
								}
							}
						}
						for (int32 i = 0; i < n; ++i) {
							const float32 *L = rad.Data() + (d + (usize)i) * 3u;
							if (L[0] == L[0] && L[1] == L[1] && L[2] == L[2] && L[0] < 1e6f && L[1] < 1e6f &&
								L[2] < 1e6f)
								for (int32 q = 0; q < 3; ++q)
									s[q] += L[q];
							dosN[k] += dos[d + (usize)i] == 1u ? 1 : 0;
							const float32 inv = 1.f / math::NkMax(dist[d + (usize)i], 1e-3f);
							nearby[k] += inv;
							if (r.aretes)
								for (int32 q = 0; q < 3; ++q)
									pente[k * 3u + (usize)q] += dirs[(d + (usize)i) * 3u + (usize)q] * inv;
						}
						++faits[k];
						for (int32 q = 0; q < 3; ++q)
							ind[k * 3u + (usize)q] += s[q];
					}
				}
			}
			usize caches = 0u;
			for (usize k = 0; k < N; ++k) {
				const float32 nb = (float32)(n * math::NkMax(faits[k], 1));
				for (usize q = 0; q < 3u; ++q)
					ind[k * 3u + q] *= 3.14159265f / nb;
				if (r.aretes) { // la pente du plan : sans sa part le long de la normale
					float32 *pk = pente.Data() + k * 3u;
					const float32 pn = ClPoint(pk, nor + k * 3u), f = 1.f / math::NkMax(nearby[k], 1e-6f);
					for (int32 q = 0; q < 3; ++q)
						pk[q] = (pk[q] - pn * nor[k * 3u + (usize)q]) * f;
				}
				nearby[k] = nb / math::NkMax(nearby[k], 1e-6f);
				ok[k] = (float32)dosN[k] <= sondes.backThreshold * nb ? 1u : 0u;
				caches += ok[k] ? 0u : 1u;
			}
			// 3. LE LISSAGE entre points voisins, puis LES RECTANGLES : un point encore enferme (aucun voisin valide)
			// reprend ceux de son rectangle
			const NkElapsedTime t2 = NkChrono::Now();
			NkVector<uint8> closed; // les points enfermes a la cuisson (ok passe a 1 quand le lissage les remplit)
			closed.Resize(N, 0u);
			for (usize k = 0; k < N; ++k)
				closed[k] = ok[k] ? 0u : 1u;
			for (usize i = 0; i < diag.pts.Size(); ++i) { // le diagnostic : l'etape brute
				const usize k = (usize)diag.pts[i];
				diag.rawD[i] = ClLum(dir.Data() + k * 3u);
				diag.rawI[i] = ClLum(ind.Data() + k * 3u);
				diag.enferme[i] = closed[k];
			}
			if (r.lisse > 0.f)
				ClLisser(pool, a, r, nearby, pente, dir, ind, ok);
			for (usize i = 0; i < diag.pts.Size(); ++i) { // le diagnostic : apres le lissage
				const usize k = (usize)diag.pts[i];
				diag.lisseD[i] = ClLum(dir.Data() + k * 3u);
				diag.lisseI[i] = ClLum(ind.Data() + k * 3u);
			}
			v.texels.Resize(perSlice * (usize)(a.base + a.tranches), (uint16)0u);
			ClParalleler(
				pool, (nk_size)a.rects.Size(),
				[&](nk_size kr) {
					const NkClRect &R = a.rects[(usize)kr];
					const int32 nu = R.nu, nv = R.nv;
					const usize nt = (usize)nu * (usize)nv;
					NkVector<float32> D, I; // par fil : petits (un rectangle)
					NkVector<uint8> K, K2;
					D.Resize(nt * 3u);
					I.Resize(nt * 3u);
					K.Resize(nt);
					for (usize t = 0; t < nt; ++t) {
						const usize p = (usize)a.point[R.premier + t];
						K[t] = ok[p];
						for (usize q = 0; q < 3u; ++q) {
							D[t * 3u + q] = dir[p * 3u + q];
							I[t * 3u + q] = ind[p * 3u + q];
						}
					}
					if (r.murs) {
						// UN MUR PLUS MINCE QU'UN TEXEL : deux texels voisins, l'un dehors, l'autre dedans, que le
						// filtrage melangerait. Le plus clair prend la valeur du plus sombre (un liset sombre d'un
						// texel au pied du mur, au lieu d'une fuite).
						const NkVector<float32> D0 = D, I0 = I;
						for (int32 y = 0; y < nv; ++y)
							for (int32 x = 0; x < nu; ++x) {
								const usize t = (usize)y * (usize)nu + (usize)x;
								const usize pt = (usize)a.point[R.premier + t];
								float32 lt = ClLum(D0.Data() + t * 3u) + ClLum(I0.Data() + t * 3u);
								for (int32 c = 0; c < 4; ++c) {
									const int32 x2 = x + (c == 0 ? 1 : (c == 1 ? -1 : 0)),
												y2 = y + (c == 2 ? 1 : (c == 3 ? -1 : 0));
									if (!K[t] || x2 < 0 || y2 < 0 || x2 >= nu || y2 >= nv)
										continue;
									const usize o = (usize)y2 * (usize)nu + (usize)x2,
												po = (usize)a.point[R.premier + o];
									const float32 lo = ClLum(D0.Data() + o * 3u) + ClLum(I0.Data() + o * 3u);
									if (!K[o] || po == pt || !(lt > 3.f * lo + 1e-5f) || closed[pt] || closed[po] ||
										ClSeVoient(pos + pt * 3u, nor + pt * 3u, pos + po * 3u, nor + po * 3u,
												   math::NkMin(nearby[pt], nearby[po])))
										continue;
									lt = lo;
									for (usize q = 0; q < 3u; ++q) {
										D[t * 3u + q] = D0[o * 3u + q];
										I[t * 3u + q] = I0[o * 3u + q];
									}
								}
							}
					}
					for (int32 tour = 0; tour < 6; ++tour) {
						K2 = K;
						bool remaining = false;
						for (int32 y = 0; y < nv; ++y)
							for (int32 x = 0; x < nu; ++x) {
								const usize t = (usize)y * (usize)nu + (usize)x;
								if (K[t])
									continue;
								float32 s[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, w = 0.f;
								for (int32 b = -1; b <= 1; ++b)
									for (int32 c = -1; c <= 1; ++c) {
										if (x + c < 0 || y + b < 0 || x + c >= nu || y + b >= nv)
											continue;
										const usize o = (usize)(y + b) * (usize)nu + (usize)(x + c);
										if (!K[o])
											continue;
										float32 g = 1.f;
										if (r.murs) { // deux cotes d'un mur : le sombre l'emporte
											const float32 l =
												ClLum(D.Data() + o * 3u) + ClLum(I.Data() + o * 3u) + 1e-5f;
											g = 1.f / (l * l);
										}
										w += g;
										for (usize q = 0; q < 3u; ++q) {
											s[q] += D[o * 3u + q] * g;
											s[3u + q] += I[o * 3u + q] * g;
										}
									}
								remaining = true;
								if (w > 0.f) {
									K2[t] = 1u;
									for (usize q = 0; q < 3u; ++q) {
										D[t * 3u + q] = s[q] / w;
										I[t * 3u + q] = s[3u + q] / w;
									}
								}
							}
						K = K2;
						if (!remaining)
							break;
					}
					for (int32 y = 0; y < nv; ++y)
						for (int32 x = 0; x < nu; ++x) {
							const usize t = (usize)y * (usize)nu + (usize)x;
							uint16 *o = v.texels.Data() + perSlice * (usize)(a.base + R.slice) +
										((usize)(R.y + y) * (usize)a.W + (usize)(R.x + x)) * 4u;
							for (usize q = 0; q < 3u; ++q)
								o[q] = NkSdToHalf(D[t * 3u + q] + I[t * 3u + q]);
							o[3] = NkSdToHalf(1.f);
						}
				},
				(nk_size)16);
			v.D = a.base + a.tranches;
			if (!diag.pts.Empty() || (r.diag && r.nDiag > 0)) // le diagnostic : texels ecrits, rayons relances
				ClDiagRapport(a, r, sondes, tc, n, faits, map ? batchRays : nullptr, diag, v);
			if (st) {
				const NkElapsedTime t3 = NkChrono::Now();
				st->msDirect = (t1 - t0).ToMilliseconds();
				st->msIndirect = (t2 - t1).ToMilliseconds();
				st->msEnd = (t3 - t2).ToMilliseconds();
				st->directRays = rd;
				st->indirectRays = ri;
				st->points = N;
				st->texels = a.point.Size();
				st->caches = caches;
				st->partPics = lumAll > 0.0 ? lumPics / lumAll : 0.0;
			}
			return true;
		}

		// ── LE FICHIER DE LA CARTE ─────────────────────────────────────────────────────────────────────────────────
		namespace {
			constexpr uint32 kClMagie = 0x4C434B4Eu; // « NKCL »
			constexpr uint32 kClVersion = 1u; // a monter quand la CUISSON change (une carte d'avant serait resservie)

			struct ClHeader {
					uint32 magie = 0u, version = 0u;
					uint64 key = 0u;
					int32 W = 0, H = 0, base = 0, tranches = 0;
			};

			uint64 ClHacher(uint64 h, const void *data, usize bytes) {
				const uint8 *p = (const uint8 *)data;
				usize i = 0;
				for (; i + 8u <= bytes; i += 8u) {
					uint64 m = 0u;
					memory::NkCopy(&m, p + i, 8u);
					h = (h ^ m) * 0x9FB21C651E98DF25ULL;
					h ^= h >> 32;
				}
				uint64 end = 0u;
				for (; i < bytes; ++i)
					end = (end << 8) | (uint64)p[i];
				return ClBlend(h ^ end ^ (uint64)bytes);
			}

			template <typename T> uint64 ClHacherTableau(uint64 h, const NkVector<T> &v) {
				return v.Empty() ? ClBlend(h) : ClHacher(h, v.Data(), v.Size() * sizeof(T));
			}
		} // namespace

		uint64 NkClKey(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &sondes, const NkScArchviz &s) {
			uint64 h = 0xC1A5u;
			h = ClHacherTableau(h, a.pos);
			h = ClHacherTableau(h, a.nor);
			h = ClHacherTableau(h, a.tx);
			h = ClHacherTableau(h, a.point);
			const float32 reg[7] = {(float32)r.rays,	   r.threshold,			 r.lisse,
									r.lisseParDistance,	   sondes.backThreshold, (float32)sondes.tracer.rebonds,
									sondes.tracer.ecretage};
			h = ClHacher(h, reg, sizeof(reg));
			if (r.pic > 0.f || r.lampes > 0) { // sans eux : la cle d'avant, et la carte d'avant reste bonne
				const float32 pics[2] = {r.pic, (float32)r.lampes};
				h = ClHacher(h, pics, sizeof(pics));
			}
			if (r.murs) // NkClSettings::murs : sans lui, la cle d'avant
				h = ClBlend(h ^ 0x31u);
			if (r.aretes) // (21/12/2026) NkClSettings::aretes : sans lui, la cle d'avant
				h = ClBlend(h ^ 0x32u);
			h = ClHacherTableau(h, s.P);
			h = ClHacherTableau(h, s.N);
			h = ClHacherTableau(h, s.UV);
			h = ClHacherTableau(h, s.sorting);
			h = ClHacherTableau(h, s.triMat);
			// les matieres et les sources champ par champ : leurs octets de bourrage ne disent rien
			for (usize i = 0; i < s.mats.Size(); ++i) {
				const NkScMateriau &m = s.mats[i];
				const float32 f[20] = {m.color[0],		  m.color[1],	   m.color[2],		m.rugosite,
									   m.metal,			  m.transmission,  m.vitreMince,	m.emission,
									   (float32)m.classe, m.tile,		   m.lustre,		m.vernis,
									   m.vernisRug,		  m.mask,		   m.translucide,	m.scaleMap,
									   m.indice,		  m.absorption[0], m.absorption[1], m.absorption[2]};
				h = ClHacher(h, f, sizeof(f));
				usize n = 0;
				while (n < sizeof(m.map) && m.map[n])
					++n;
				h = ClHacher(h, m.map, n);
			}
			for (usize i = 0; i < s.sources.Size(); ++i) {
				const NkScSource &q = s.sources[i];
				const float32 f[13] = {(float32)q.type, q.p[0],		q.p[1],		q.p[2],	  q.dir[0],
									   q.dir[1],		q.dir[2],	q.cosExt,	q.radius, q.color[0],
									   q.color[1],		q.color[2], q.intensite};
				h = ClHacher(h, f, sizeof(f));
			}
			const float32 ciel[16] = {s.soleilDir[0],	s.soleilDir[1],	 s.soleilDir[2],	s.sunColor[0],
									  s.sunColor[1],	s.sunColor[2],	 s.soleilE,			s.cielZenith[0],
									  s.cielZenith[1],	s.cielZenith[2], s.cielHorizon[0],	s.cielHorizon[1],
									  s.cielHorizon[2], s.cielIntensite, s.sunCosHalfAngle, (float32)s.cielType};
			h = ClHacher(h, ciel, sizeof(ciel));
			return ClHacherTableau(h, s.cielTable);
		}

		bool NkClWrite(const char *path, uint64 key, const NkClAtlas &a, const NkSdVolume &v) {
			const usize perSlice = (usize)a.W * (usize)a.H * 4u;
			if (!path || !path[0] || !a.Pret() || v.D != a.base + a.tranches ||
				v.texels.Size() != perSlice * (usize)v.D)
				return false;
			ClHeader e;
			e.magie = kClMagie;
			e.version = kClVersion;
			e.key = key;
			e.W = a.W;
			e.H = a.H;
			e.base = a.base;
			e.tranches = a.tranches;
			const usize bytes = perSlice * (usize)a.tranches * sizeof(uint16);
			NkVector<nk_uint8> f;
			f.Resize(sizeof(ClHeader) + bytes);
			memory::NkCopy(f.Data(), &e, sizeof(ClHeader));
			memory::NkCopy(f.Data() + sizeof(ClHeader), v.texels.Data() + perSlice * (usize)a.base, bytes);
			return NkFile::WriteAllBytes(path, f);
		}

		bool NkClRelire(const char *path, uint64 key, const NkClAtlas &a, NkSdVolume &v) {
			const usize perSlice = (usize)a.W * (usize)a.H * 4u;
			if (!path || !path[0] || !a.Pret() || v.W != a.W || v.H != a.H || v.D != a.base ||
				v.texels.Size() != perSlice * (usize)a.base || !NkFile::Exists(path))
				return false;
			const NkVector<nk_uint8> f = NkFile::ReadAllBytes(path);
			const usize bytes = perSlice * (usize)a.tranches * sizeof(uint16);
			if (f.Size() != sizeof(ClHeader) + bytes)
				return false;
			ClHeader e;
			memory::NkCopy(&e, f.Data(), sizeof(ClHeader));
			if (e.magie != kClMagie || e.version != kClVersion || e.key != key || e.W != a.W || e.H != a.H ||
				e.base != a.base || e.tranches != a.tranches)
				return false;
			v.texels.Resize(perSlice * (usize)(a.base + a.tranches), (uint16)0u);
			memory::NkCopy(v.texels.Data() + perSlice * (usize)a.base, f.Data() + sizeof(ClHeader), bytes);
			v.D = a.base + a.tranches;
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
