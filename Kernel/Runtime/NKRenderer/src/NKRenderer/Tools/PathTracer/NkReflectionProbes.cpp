/**
 * @file NkReflectionProbes.cpp
 * @brief LES SONDES DE REFLET CUITES PAR LE TRACEUR (09/12/2026) : voir NkReflectionProbes.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/PathTracer/NkReflectionProbes.h"
#include "NKRenderer/Tools/PathTracer/NkLightMap.h" // NkClClampPeaks
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"
#include "NKThreading/NkThreadPool.h"
#include "NKMemory/NkUtils.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace renderer {
		namespace {

			constexpr float32 kSrPi = 3.14159265f;
			constexpr float32 kSrSigma =
				0.7f; // l'ecart-type du flou d'un niveau, en texels DE CE NIVEAU (le nuanceur le sait)

			inline uint64 SrBlend(uint64 z) {
				z += 0x9E3779B97F4A7C15ULL;
				z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
				z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
				return z ^ (z >> 31);
			}

			inline float32 SrUnite(uint64 z) { // [0, 1)
				return (float32)(uint32)(z >> 40) * (1.f / 16777216.f);
			}

			inline float32 SrLuminance(const float32 *c) {
				return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			}

			inline float32 SrSpread(const float32 *a, const float32 *b) {
				const float32 x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
				return math::NkSqrt(x * x + y * y + z * z);
			}

			// ParallelFor depose les taches et revient aussitot : attendre leur fin (la lecon de NkLightMap.cpp)
			template <typename F>
			void SrParalleler(threading::NkThreadPool &pool, nk_size n, const F &f, nk_size grain) {
				pool.ParallelFor(n, f, grain);
				pool.Join();
			}

			// a voit b : la lumiere passe (une vitre comprise)
			bool SrVoit(const float32 *a, const float32 *b) {
				const float32 l = SrSpread(a, b);
				if (l < 0.02f)
					return true;
				const float32 d[3] = {(b[0] - a[0]) / l, (b[1] - a[1]) / l, (b[2] - a[2]) / l};
				float32 tr[3] = {0.f, 0.f, 0.f};
				return NkTcRayTransmission(a, d, l - 2e-3f, tr) && SrLuminance(tr) > 0.05f;
			}

			// UN NIVEAU en memoire : T x T texels interieurs, la direction et l'angle solide de chacun
			struct NkSrLevel {
					int32 T = 0;
					NkVector<float32> c;	 // r, v, b, 1 / distance
					NkVector<float32> d;	 // la direction du centre
					NkVector<float32> omega; // l'angle solide
			};

			void SrPrepare(NkSrLevel &n, int32 T) {
				n.T = T;
				const usize nt = (usize)T * (usize)T;
				n.c.Resize(nt * 4u, 0.f);
				n.d.Resize(nt * 3u);
				n.omega.Resize(nt);
				auto dir = [T](float32 x, float32 y, float32 *o) {
					const float32 p[2] = {x / (float32)T * 2.f - 1.f, y / (float32)T * 2.f - 1.f};
					NkSdOctDecoder(p, o);
				};
				for (int32 y = 0; y < T; ++y)
					for (int32 x = 0; x < T; ++x) {
						const usize k = (usize)y * (usize)T + (usize)x;
						dir((float32)x + 0.5f, (float32)y + 0.5f, n.d.Data() + k * 3u);
						float32 q[4][3]; // les quatre coins : l'aire du quadrilatere, par ses diagonales
						dir((float32)x, (float32)y, q[0]);
						dir((float32)x + 1.f, (float32)y, q[1]);
						dir((float32)x, (float32)y + 1.f, q[2]);
						dir((float32)x + 1.f, (float32)y + 1.f, q[3]);
						const float32 a[3] = {q[3][0] - q[0][0], q[3][1] - q[0][1], q[3][2] - q[0][2]};
						const float32 b[3] = {q[2][0] - q[1][0], q[2][1] - q[1][1], q[2][2] - q[1][2]};
						const float32 v[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
											  a[0] * b[1] - a[1] * b[0]};
						n.omega[k] = math::NkMax(0.5f * math::NkSqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), 1e-9f);
					}
			}

			// `o` : `s` flou d'une gaussienne d'ecart-type `sigma` (rad), sur la sphere
			void SrFlouter(threading::NkThreadPool &pool, const NkSrLevel &s, float32 sigma, NkSrLevel &o) {
				const float32 cut = math::NkCos(math::NkMin(3.f * sigma, 3.1f)), k2 = 1.f / (sigma * sigma);
				const usize ns = s.omega.Size();
				SrParalleler(
					pool, (nk_size)o.omega.Size(),
					[&](nk_size kk) {
						const float32 *d = o.d.Data() + (usize)kk * 3u;
						float64 a[4] = {0.0, 0.0, 0.0, 0.0}, w = 0.0;
						const float32 *e = s.d.Data();
						for (usize i = 0; i < ns; ++i, e += 3) {
							const float32 c = d[0] * e[0] + d[1] * e[1] + d[2] * e[2];
							if (c < cut)
								continue;
							const float32 p =
								math::NkExp((c - 1.f) * k2) * s.omega[i]; // l'angle au carre ~ 2 (1 - cos)
							w += (float64)p;
							for (usize q = 0; q < 4u; ++q)
								a[q] += (float64)(p * s.c[i * 4u + q]);
						}
						for (usize q = 0; q < 4u; ++q)
							o.c[(usize)kk * 4u + q] = w > 0.0 ? (float32)(a[q] / w) : 0.f;
					},
					(nk_size)16);
			}

			// (22/12/2026) LE FLOU PAR SEAUX (NkSrSettings::blurBuckets) : les memes poids et la meme coupe que
			// SrFlouter, mais chaque texel ne lit que les texels de la source ranges dans les 27 cases voisines de sa
			// direction (une grille sur le cube [-1, 1]^3, de cases au moins aussi larges que la corde de la coupe) :
			// aucun texel retenu par la coupe n'est oublie. SrFlouter lisait toute la source pour chaque texel (niveau
			// 1 d'un cote 192 : 9 025 x 36 100 produits par sonde) : 2,2 s pour 16 sondes de la lumiere vive. Seul
			// l'ordre des sommes change (au dernier bit des flottants).
			struct NkSrBuckets {
					int32 n = 1;
					float32 h = 2.f;
					NkVector<uint32> begin; // n^3 + 1 : ou commence chaque case dans `index`
					NkVector<uint32> index; // les texels de la source, case par case
			};

			int32 SrAxisCell(const NkSrBuckets &g, float32 x) {
				const int32 k = (int32)math::NkFloor((x + 1.f) / g.h);
				return k < 0 ? 0 : (k >= g.n ? g.n - 1 : k);
			}

			usize SrCase(const NkSrBuckets &g, const float32 *d) {
				return ((usize)SrAxisCell(g, d[2]) * (usize)g.n + (usize)SrAxisCell(g, d[1])) * (usize)g.n +
					   (usize)SrAxisCell(g, d[0]);
			}

			void SrStore(const NkSrLevel &s, float32 sigma, NkSrBuckets &g) {
				const float32 cut = math::NkCos(math::NkMin(3.f * sigma, 3.1f));
				const float32 chord = math::NkSqrt(math::NkMax(0.f, 2.f - 2.f * cut)) * 1.01f + 1e-4f;
				g.n = math::NkMax(1, math::NkMin(64, (int32)(2.f / chord)));
				g.h = 2.f / (float32)g.n;
				const usize ns = s.omega.Size(), nc = (usize)g.n * (usize)g.n * (usize)g.n;
				g.begin.Resize(nc + 1u);
				for (usize k = 0; k <= nc; ++k)
					g.begin[k] = 0u;
				for (usize i = 0; i < ns; ++i)
					++g.begin[SrCase(g, s.d.Data() + i * 3u) + 1u];
				for (usize k = 0; k < nc; ++k)
					g.begin[k + 1u] += g.begin[k];
				NkVector<uint32> pos;
				pos.Resize(nc);
				for (usize k = 0; k < nc; ++k)
					pos[k] = g.begin[k];
				g.index.Resize(ns);
				for (usize i = 0; i < ns; ++i)
					g.index[pos[SrCase(g, s.d.Data() + i * 3u)]++] = (uint32)i;
			}

			void SrFlouterSeaux(threading::NkThreadPool &pool, const NkSrLevel &s, float32 sigma, const NkSrBuckets &g,
								NkSrLevel &o) {
				const float32 cut = math::NkCos(math::NkMin(3.f * sigma, 3.1f)), k2 = 1.f / (sigma * sigma);
				SrParalleler(
					pool, (nk_size)o.omega.Size(),
					[&](nk_size kk) {
						const float32 *d = o.d.Data() + (usize)kk * 3u;
						float64 a[4] = {0.0, 0.0, 0.0, 0.0}, w = 0.0;
						const int32 cx = SrAxisCell(g, d[0]), cy = SrAxisCell(g, d[1]), cz = SrAxisCell(g, d[2]);
						for (int32 z = math::NkMax(cz - 1, 0); z <= math::NkMin(cz + 1, g.n - 1); ++z)
							for (int32 y = math::NkMax(cy - 1, 0); y <= math::NkMin(cy + 1, g.n - 1); ++y)
								for (int32 x = math::NkMax(cx - 1, 0); x <= math::NkMin(cx + 1, g.n - 1); ++x) {
									const usize c = ((usize)z * (usize)g.n + (usize)y) * (usize)g.n + (usize)x;
									for (uint32 j = g.begin[c]; j < g.begin[c + 1u]; ++j) {
										const usize i = (usize)g.index[j];
										const float32 *e = s.d.Data() + i * 3u;
										const float32 cs = d[0] * e[0] + d[1] * e[1] + d[2] * e[2];
										if (cs < cut)
											continue;
										const float32 p = math::NkExp((cs - 1.f) * k2) * s.omega[i];
										w += (float64)p;
										for (usize q = 0; q < 4u; ++q)
											a[q] += (float64)(p * s.c[i * 4u + q]);
									}
								}
						for (usize q = 0; q < 4u; ++q)
							o.c[(usize)kk * 4u + q] = w > 0.0 ? (float32)(a[q] / w) : 0.f;
					},
					(nk_size)16);
			}

			// la tuile d'un niveau dans sa tranche (T + 2 texels de cote, le bord replie comme celui des sondes
			// d'irradiance)
			void SrWriteTile(NkSdVolume &v, int32 z, int32 x0, int32 y0, const NkSrLevel &n) {
				const int32 T = n.T;
				for (int32 y = 0; y < T + 2; ++y)
					for (int32 x = 0; x < T + 2; ++x) {
						int32 ix = x - 1, iy = y - 1;
						if (iy < 0 || iy >= T) { // l'arete se replie sur elle-meme
							ix = T - 1 - ix;
							iy = iy < 0 ? 0 : T - 1;
						}
						if (ix < 0 || ix >= T) {
							iy = T - 1 - iy;
							ix = ix < 0 ? 0 : T - 1;
						}
						const float32 *c = n.c.Data() + ((usize)iy * (usize)T + (usize)ix) * 4u;
						uint16 *o = v.texels.Data() +
									(((usize)z * (usize)v.H + (usize)(y0 + y)) * (usize)v.W + (usize)(x0 + x)) * 4u;
						for (usize q = 0; q < 4u; ++q)
							o[q] = NkSdToHalf(c[q]);
					}
			}

			constexpr uint32 kSrMagie = 0x52534B4Eu; // « NKSR »
			constexpr uint32 kSrVersion = 1u;		 // a monter quand la CUISSON change

			struct NkSrHeader {
					uint32 magie = 0u, version = 0u;
					uint64 key = 0u;
					int32 W = 0, H = 0, n = 0, reserve = 0;
			};

			uint64 SrKey(uint64 key, const NkSrSettings &r) {
				uint64 h = SrBlend(key ^ 0x5EF1E7u);
				auto set = [&h](float32 f) {
					uint32 u = 0u;
					memory::NkCopy(&u, &f, 4u);
					h = SrBlend(h ^ (uint64)u);
				};
				set((float32)r.number);
				set((float32)r.rays);
				set(r.cielMax);
				set(r.degage);
				for (usize k = 0; k < r.yeux.Size(); ++k)
					set(r.yeux[k]);
				if (r.lampNear > 0.f) // (01/01/2027) a 0, la cle des fichiers d'avant
					set(r.lampNear);
				return h;
			}

		} // namespace

		int32 NkSrSide(int32 W, int32 H) {
			const int32 m = math::NkMin(math::NkMin(W, H), 256);
			return m < 64 ? 0 : (m / 32) * 32;
		}

		int32 NkSrPlace(const NkSdVolume &v, const NkSrSettings &r, NkVector<float32> &pos, int32 *candidates) {
			pos.Clear();
			const NkSdGrid &g = v.grid;
			const usize ny = r.yeux.Size() / 3u;
			NkVector<float32> c;
			for (int32 z = 0; z < g.nz; ++z)
				for (int32 y = 0; y < g.ny; ++y)
					for (int32 x = 0; x < g.nx; ++x) {
						float32 t[4];
						NkSdTexel(v, x, y, z, 0, 4, 4, t);
						if (t[3] < -0.5f) // eteinte
							continue;
						NkSdTexel(v, x, y, z, 1, 4, 4, t);
						if (t[2] > r.cielMax) // dehors
							continue;
						bool free = true;
						for (int32 b = 1; b <= kSdTexels && free; ++b)
							for (int32 a = 1; a <= kSdTexels && free; ++a) {
								NkSdTexel(v, x, y, z, 1, a, b, t);
								free = t[0] >= r.degage;
							}
						if (!free)
							continue;
						c.PushBack(g.origin[0] + g.pas * (float32)x);
						c.PushBack(g.origin[1] + g.pas * (float32)y);
						c.PushBack(g.origin[2] + g.pas * (float32)z);
					}
			const usize n = c.Size() / 3u;
			// les pieces que les yeux voient : directement, ou par une place qu'ils voient
			NkVector<uint8> vu;
			vu.Resize(n, ny == 0u ? (uint8)1u : (uint8)0u);
			NkVector<usize> relay;
			for (usize k = 0; k < n && ny > 0u; ++k)
				for (usize e = 0; e < ny && !vu[k]; ++e)
					if (SrVoit(c.Data() + k * 3u, r.yeux.Data() + e * 3u)) {
						vu[k] = 1u;
						relay.PushBack(k);
					}
			const usize pas = math::NkMax((usize)1u, relay.Size() / 48u);
			for (usize k = 0; k < n && ny > 0u; ++k)
				for (usize e = 0; e < relay.Size() && !vu[k]; e += pas)
					if (SrVoit(c.Data() + k * 3u, c.Data() + relay[e] * 3u))
						vu[k] = 2u;
			NkVector<float32> loin, eye;
			loin.Resize(n, 1e9f);
			eye.Resize(n, 0.f);
			int32 total = 0;
			for (usize k = 0; k < n; ++k) {
				total += vu[k] ? 1 : 0;
				float32 d = ny > 0u ? 1e9f : 0.f;
				for (usize e = 0; e < ny; ++e)
					d = math::NkMin(d, SrSpread(c.Data() + k * 3u, r.yeux.Data() + e * 3u));
				eye[k] = d;
			}
			if (candidates)
				*candidates = total;
			const int32 wanted = math::NkMin(r.number, kSrMax);
			while ((int32)(pos.Size() / 3u) < wanted) {
				usize mieux = n;
				float32 note = 0.f;
				for (usize k = 0; k < n; ++k) {
					if (!vu[k])
						continue;
					const float32 q = pos.Empty() ? 1.f / (1.f + eye[k]) : loin[k] / (1.f + 0.08f * eye[k]);
					if (q > note) {
						note = q;
						mieux = k;
					}
				}
				if (mieux >= n || (!pos.Empty() && loin[mieux] < 0.9f * g.pas))
					break;
				for (usize q = 0; q < 3u; ++q)
					pos.PushBack(c[mieux * 3u + q]);
				for (usize k = 0; k < n; ++k)
					loin[k] = math::NkMin(loin[k], SrSpread(c.Data() + k * 3u, c.Data() + mieux * 3u));
			}
			return (int32)(pos.Size() / 3u);
		}

		bool NkSrBake(const NkSrSettings &r, const NkSdSettings &sondes,
					  bool (*batchRays)(const float32 *, int32, const float32 *, int32, const uint64 *, float32,
										const NkTcSettings &, float32 *, float32 *, uint8 *, uint64 *),
					  NkSdVolume &v, NkSrStats *st, threading::NkThreadPool *group) {
			const int32 N = NkSrSide(v.W, v.H);
			const usize perSlice = (usize)v.W * (usize)v.H * 4u;
			if (N == 0 || r.number < 1 || r.rays < 1 || v.reflets != 0 || v.texels.Size() != perSlice * (usize)v.D)
				return false;
			threading::NkThreadPool &pool = group ? *group : threading::NkThreadPool::GetGlobal();
			const NkElapsedTime t0 = NkChrono::Now();
			NkVector<float32> pos;
			int32 cand = 0;
			const int32 ns = NkSrPlace(v, r, pos, &cand);
			// if (ns == 0 || v.D + 2 * ns > 2048)
			// (22/12/2026) NkSrSettings::completer : nv sondes en tout, celles de trop loin et vides
			const int32 nv = r.complete > 0 ? math::NkMax(ns, math::NkMin(r.complete, kSrMax)) : ns;
			if (ns == 0 || v.D + 2 * nv > 2048)
				return false;
			const int32 base = v.D, T = N - 2, n = math::NkMin(64, r.rays), tours = (r.rays + n - 1) / n;
			NkSrLevel niv[kSrLevels];
			for (int32 k = 0; k < kSrLevels; ++k)
				SrPrepare(niv[k], (N >> k) - 2);
			// (22/12/2026) les cases du flou par seaux : les directions ne changent pas d'une sonde a l'autre
			NkSrBuckets seaux[kSrLevels];
			if (r.blurBuckets) {
				const float32 tau0 = math::NkSqrt(4.f * kSrPi) / (float32)(N - 2);
				for (int32 k = 1; k < kSrLevels; ++k) {
					const int32 de = k < 3 ? 0 : k - 2;
					const float32 aimed = kSrSigma * tau0 * (float32)(1 << k),
								  already = de == 0 ? 0.f : kSrSigma * tau0 * (float32)(1 << de);
					SrStore(niv[de], math::NkSqrt(aimed * aimed - already * already), seaux[k]);
				}
			}
			const usize nt = (usize)T * (usize)T;
			const int32 lot = math::NkMax(1, 196608 / n);
			NkVector<float32> orig, dirs, rad, dist;
			NkVector<uint8> dos, failure;
			NkVector<uint64> graines;
			orig.Resize((usize)lot * 3u);
			dirs.Resize((usize)lot * (usize)n * 3u);
			rad.Resize((usize)lot * (usize)n * 3u);
			dist.Resize((usize)lot * (usize)n);
			dos.Resize((usize)lot * (usize)n);
			graines.Resize((usize)lot);
			failure.Resize((usize)lot);
			NkSdVolume w; // les tranches neuves : posees dans le volume a la fin seulement (un refus ne laisse rien)
			w.W = v.W;
			w.H = v.H;
			// w.D = 2 * ns;
			w.D = 2 * nv; // les sondes vides comprises (nv = ns sans NkSrSettings::completer)
			w.texels.Resize(perSlice * (usize)w.D, (uint16)0u);
			bool map = batchRays != nullptr;
			uint64 ry = 0;
			int32 lampes = 0;
			usize nSources = 0u;
			// const NkScSource *sources = NkTcSources(nSources);
			// (22/12/2026) sans lampes (NkSrSettings::lampes) : la scene du traceur n'est pas lue
			const NkScSource *sources = r.lampes ? NkTcSources(nSources) : nullptr;
			const float32 ecretage = math::NkMax(sondes.tracer.ecretage, 1.f);
			// (15/12/2026) NkSrSettings::energie : ce que la borne des pics retire, par pave (kPaves x kPaves)
			const int32 kPaves = 16;
			const int32 pave = math::NkMax(T / kPaves, 1);
			NkVector<float32> exces;
			if (r.energie)
				exces.Resize((usize)(kPaves * kPaves) * 3u, 0.f);
			for (int32 s = 0; s < ns; ++s) {
				const float32 *C = pos.Data() + (usize)s * 3u;
				NkSrLevel &z = niv[0];
				for (usize k = 0; k < z.c.Size(); ++k)
					z.c[k] = 0.f;
				for (usize k = 0; k < exces.Size(); ++k)
					exces[k] = 0.f;
				for (int32 tour = 0; tour < tours; ++tour)
					for (usize begin = 0; begin < nt; begin += (usize)lot) {
						const int32 m = (int32)math::NkMin((usize)lot, nt - begin);
						SrParalleler(
							pool, (nk_size)m,
							[&](nk_size j) {
								const usize k = begin + (usize)j;
								const uint64 gr =
									SrBlend((uint64)k * 131u + (uint64)tour * 7919u + (uint64)s * 0x1000003u + 0x5Eu);
								graines[(usize)j] = gr;
								const float32 r1 = SrUnite(SrBlend(gr ^ 0x51u)), r2 = SrUnite(SrBlend(gr ^ 0xA7u));
								const float32 x = (float32)(k % (usize)T), y = (float32)(k / (usize)T);
								for (usize q = 0; q < 3u; ++q)
									orig[(usize)j * 3u + q] = C[q];
								for (int32 i = 0; i < n; ++i) {
									// le premier rayon au centre du texel : sa distance ; les autres dans le texel
									// (suite R2)
									float32 a = r1 + (float32)i * 0.7548776662f, b = r2 + (float32)i * 0.5698402910f;
									a -= math::NkFloor(a);
									b -= math::NkFloor(b);
									if (i == 0)
										a = b = 0.5f;
									const float32 p[2] = {(x + a) / (float32)T * 2.f - 1.f,
														  (y + b) / (float32)T * 2.f - 1.f};
									NkSdOctDecoder(p, dirs.Data() + ((usize)j * (usize)n + (usize)i) * 3u);
								}
							},
							(nk_size)256);
						if (map)
							map = batchRays(orig.Data(), m, dirs.Data(), n, graines.Data(), 1e4f, sondes.tracer,
											rad.Data(), dist.Data(), dos.Data(), &ry);
						if (!map) {
							for (int32 j = 0; j < m; ++j)
								failure[(usize)j] = 0u;
							SrParalleler(
								pool, (nk_size)m,
								[&](nk_size j) {
									uint64 r0 = 0;
									const usize d = (usize)j * (usize)n;
									if (!NkTcProbeRays(orig.Data() + j * 3u, dirs.Data() + d * 3u, n, graines[(usize)j],
													   1e4f, sondes.tracer, rad.Data() + d * 3u, dist.Data() + d,
													   dos.Data() + d, &r0))
										failure[(usize)j] = 1u;
								},
								(nk_size)16);
							for (int32 j = 0; j < m; ++j)
								if (failure[(usize)j])
									return false;
						}
						for (int32 j = 0; j < m; ++j) {
							const usize k = begin + (usize)j, d = (usize)j * (usize)n;
							float32 *o = z.c.Data() + k * 4u;
							const float32 plafond = math::NkMin(ecretage, NkClClampPeaks(rad.Data() + d * 3u, n, 6.f));
							for (int32 i = 0; i < n; ++i) {
								const float32 *L = rad.Data() + (d + (usize)i) * 3u;
								const float32 l = SrLuminance(L);
								if (!(l >= 0.f) || l > 1e6f)
									continue;
								const float32 e = (l > plafond ? plafond / l : 1.f) /
												  (float32)(n * tours); // un pic seul ne fait pas un texel
								for (usize q = 0; q < 3u; ++q)
									o[q] += L[q] * e;
								if (r.energie &&
									l > plafond) { // la part retiree, jusqu'a l'ecretage du traceur (lui aussi la perd)
									const float32 x =
										(math::NkMin(l, ecretage) - plafond) / l / (float32)(n * tours * pave * pave);
									const int32 bx = math::NkMin((int32)(k % (usize)T) / pave, kPaves - 1),
												by = math::NkMin((int32)(k / (usize)T) / pave, kPaves - 1);
									if (x > 0.f)
										for (usize q = 0; q < 3u; ++q)
											exces[(usize)(by * kPaves + bx) * 3u + q] += L[q] * x;
								}
							}
							if (tour == 0)
								o[3] = 1.f / math::NkMax(dist[d], 1e-2f);
						}
					}
				// (15/12/2026) l'exces rendu, en bilineaire entre les centres des paves
				if (r.energie)
					for (usize k = 0; k < nt; ++k) {
						const float32 fx = ((float32)(k % (usize)T) + 0.5f) / (float32)pave - 0.5f,
									  fy = ((float32)(k / (usize)T) + 0.5f) / (float32)pave - 0.5f;
						const int32 x0 = (int32)math::NkFloor(fx), y0 = (int32)math::NkFloor(fy);
						const float32 ax = fx - (float32)x0, ay = fy - (float32)y0;
						for (int32 b = 0; b < 2; ++b)
							for (int32 a = 0; a < 2; ++a) {
								const int32 x = math::NkMax(0, math::NkMin(kPaves - 1, x0 + a)),
											y = math::NkMax(0, math::NkMin(kPaves - 1, y0 + b));
								const float32 e = (a ? ax : 1.f - ax) * (b ? ay : 1.f - ay);
								for (usize q = 0; q < 3u; ++q)
									z.c[k * 4u + q] += exces[(usize)(y * kPaves + x) * 3u + q] * e;
							}
					}
				// LES LAMPES que la sonde voit : leur eclairement (intensite x cone / distance^2) sur les quatre texels
				// voisins
				for (usize i = 0; i < nSources; ++i) {
					const NkScSource &q = sources[i];
					const float32 d = SrSpread(q.p, C);
					if (!(q.intensite > 0.f) || d < 0.05f)
						continue;
					const float32 wi[3] = {(q.p[0] - C[0]) / d, (q.p[1] - C[1]) / d, (q.p[2] - C[2]) / d};
					// float32 I = q.intensite / (d * d); (01/01/2027) avant NkSrSettings::lampNear
					const float32 dCounted = math::NkMax(d, r.lampNear);
					float32 I = q.intensite / (dCounted * dCounted);
					if (q.type == 1) { // le cone du traceur (Directe)
						const float32 ca = -(wi[0] * q.dir[0] + wi[1] * q.dir[1] + wi[2] * q.dir[2]);
						I *= math::NkMax(
							0.f, math::NkMin(1.f, (ca - q.cosExt) / math::NkMax(1e-3f, (1.f - q.cosExt) * 0.15f)));
					}
					float32 tr[3] = {0.f, 0.f, 0.f};
					if (!(I > 0.f) || !NkTcRayTransmission(C, wi, d - 2e-3f, tr) || !(SrLuminance(tr) > 0.f))
						continue;
					++lampes;
					float32 p[2];
					NkSdOctEncoder(wi, p);
					const float32 fx = (p[0] * 0.5f + 0.5f) * (float32)T - 0.5f,
								  fy = (p[1] * 0.5f + 0.5f) * (float32)T - 0.5f;
					const int32 x0 = (int32)math::NkFloor(fx), y0 = (int32)math::NkFloor(fy);
					const float32 ax = fx - (float32)x0, ay = fy - (float32)y0;
					for (int32 b = 0; b < 2; ++b)
						for (int32 a = 0; a < 2; ++a) {
							const int32 x = math::NkMax(0, math::NkMin(T - 1, x0 + a)),
										y = math::NkMax(0, math::NkMin(T - 1, y0 + b));
							const usize k = (usize)y * (usize)T + (usize)x;
							const float32 e = I * (a ? ax : 1.f - ax) * (b ? ay : 1.f - ay) / z.omega[k];
							for (usize u = 0; u < 3u; ++u)
								z.c[k * 4u + u] += q.color[u] * tr[u] * e;
						}
				}
				// LES NIVEAUX FLOUS : l'ecart-type vise de chacun, moins celui que sa source a deja (en carre)
				const float32 tau = math::NkSqrt(4.f * kSrPi) / (float32)T;
				for (int32 k = 1; k < kSrLevels; ++k) {
					const int32 de = k < 3 ? 0 : k - 2;
					const float32 aimed = kSrSigma * tau * (float32)(1 << k),
								  already = de == 0 ? 0.f : kSrSigma * tau * (float32)(1 << de);
					// SrFlouter(pool, niv[de], math::NkSqrt(vise * vise - deja * deja), niv[k]);
					// (22/12/2026) par seaux si demande (les cases sont rangees une fois, avant les sondes)
					if (r.blurBuckets)
						SrFlouterSeaux(pool, niv[de], math::NkSqrt(aimed * aimed - already * already), seaux[k], niv[k]);
					else
						SrFlouter(pool, niv[de], math::NkSqrt(aimed * aimed - already * already), niv[k]);
				}
				SrWriteTile(w, 2 * s, 0, 0, niv[0]);
				SrWriteTile(w, 2 * s + 1, 0, 0, niv[1]);
				for (int32 k = 2; k < kSrLevels; ++k)
					SrWriteTile(w, 2 * s + 1, N / 2, N / 2 - (N >> (k - 1)), niv[k]);
				// la place de la sonde, sur 4 x 4 texels (le filtrage la rend exacte au milieu)
				for (int32 y = 0; y < 4; ++y)
					for (int32 x = 0; x < 4; ++x) {
						uint16 *o = w.texels.Data() + (((usize)(2 * s + 1) * (usize)w.H + (usize)y) * (usize)w.W +
													   (usize)(N / 2 + N / 4 + 4 + x)) *
														  4u;
						for (usize q = 0; q < 3u; ++q)
							o[q] = NkSdToHalf(C[q]);
						o[3] = NkSdToHalf(1.f);
					}
			}
			// (22/12/2026) LES SONDES VIDES (NkSrSettings::completer) : loin (6e4 m, sous la borne des demi-flottants)
			// et aveugles (1 / distance = 1e4 partout : le nuanceur juge qu'elles ne voient pas le point, srCa = 1 ;
			// leur distance les tient hors des trois plus proches). Leur nombre ne change pas d'une cuisson a l'autre :
			// la texture des sondes non plus (la lumiere vive la cree au chargement, NkRrLiveLight::Armer ; la recreer
			// en jeu arretait l'image 5,9 ms).
			for (int32 s = ns; s < nv; ++s) {
				uint16 *t = w.texels.Data() + (usize)(2 * s) * perSlice;
				const uint16 aveugle = NkSdToHalf(1e4f);
				for (usize k = 0; k < 2u * perSlice; k += 4u) {
					t[k] = t[k + 1u] = t[k + 2u] = (uint16)0u;
					t[k + 3u] = aveugle;
				}
				for (int32 y = 0; y < 4; ++y)
					for (int32 x = 0; x < 4; ++x) {
						uint16 *o = w.texels.Data() + (((usize)(2 * s + 1) * (usize)w.H + (usize)y) * (usize)w.W +
													   (usize)(N / 2 + N / 4 + 4 + x)) *
														  4u;
						for (usize q = 0; q < 3u; ++q)
							o[q] = NkSdToHalf(6e4f);
						o[3] = NkSdToHalf(1.f);
					}
			}
			// v.texels.Resize(perSlice * (usize)(base + 2 * ns), (uint16)0u);
			// memory::NkCopy(v.texels.Data() + perSlice * (usize)base, w.texels.Data(), perSlice * (usize)(2 * ns) *
			// sizeof(uint16)); v.D = base + 2 * ns; v.reflets = ns;
			v.texels.Resize(perSlice * (usize)(base + 2 * nv), (uint16)0u);
			memory::NkCopy(v.texels.Data() + perSlice * (usize)base, w.texels.Data(),
						   perSlice * (usize)(2 * nv) * sizeof(uint16));
			v.D = base + 2 * nv;
			v.reflets = nv;
			if (st) {
				st->ms = (NkChrono::Now() - t0).ToMilliseconds();
				st->rays = (uint64)ns * (uint64)nt * (uint64)(n * tours);
				st->candidates = cand;
				st->sondes = ns;
				st->side = N;
				st->seenLamps = lampes;
			}
			return true;
		}

		bool NkSrWrite(const char *path, uint64 key, const NkSrSettings &r, const NkSdVolume &v) {
			const usize perSlice = (usize)v.W * (usize)v.H * 4u;
			if (!path || !path[0] || v.reflets < 1 || v.texels.Size() != perSlice * (usize)v.D)
				return false;
			NkSrHeader e;
			e.magie = kSrMagie;
			e.version = kSrVersion;
			e.key = SrKey(key, r);
			e.W = v.W;
			e.H = v.H;
			e.n = v.reflets;
			const usize bytes = perSlice * (usize)(2 * v.reflets) * sizeof(uint16);
			NkVector<nk_uint8> f;
			f.Resize(sizeof(NkSrHeader) + bytes);
			memory::NkCopy(f.Data(), &e, sizeof(NkSrHeader));
			memory::NkCopy(f.Data() + sizeof(NkSrHeader), v.texels.Data() + perSlice * (usize)(v.D - 2 * v.reflets),
						   bytes);
			return NkFile::WriteAllBytes(path, f);
		}

		bool NkSrReadBack(const char *path, uint64 key, const NkSrSettings &r, NkSdVolume &v) {
			const usize perSlice = (usize)v.W * (usize)v.H * 4u;
			if (!path || !path[0] || v.reflets != 0 || v.texels.Size() != perSlice * (usize)v.D ||
				!NkFile::Exists(path))
				return false;
			const NkVector<nk_uint8> f = NkFile::ReadAllBytes(path);
			if (f.Size() < sizeof(NkSrHeader))
				return false;
			NkSrHeader e;
			memory::NkCopy(&e, f.Data(), sizeof(NkSrHeader));
			if (e.magie != kSrMagie || e.version != kSrVersion || e.key != SrKey(key, r) || e.W != v.W || e.H != v.H ||
				e.n < 1 || e.n > kSrMax)
				return false;
			const usize bytes = perSlice * (usize)(2 * e.n) * sizeof(uint16);
			if (f.Size() != sizeof(NkSrHeader) + bytes)
				return false;
			const int32 base = v.D;
			v.texels.Resize(perSlice * (usize)(base + 2 * e.n), (uint16)0u);
			memory::NkCopy(v.texels.Data() + perSlice * (usize)base, f.Data() + sizeof(NkSrHeader), bytes);
			v.D = base + 2 * e.n;
			v.reflets = e.n;
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
