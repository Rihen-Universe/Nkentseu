// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NKRenderer/Tools/PathTracer/NkSondesIrradiance.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les sondes d'irradiance cuites par le traceur : voir NkSondesIrradiance.h.

#include "NKRenderer/Tools/PathTracer/NkSondesIrradiance.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NKThreading.h"
#include "NKMemory/NkUtils.h"
#include "NKContainers/Utilities/NkSort.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKPlatform/NkEnv.h"
#include "NKFileSystem/NkFile.h"	// (03/12/2026) NK_SONDES_VIDAGE : le volume cuit, vide tel quel
#include "NKCore/Text/NkSnprintf.h" // le suffixe de rang du vidage

namespace nkentseu {
	namespace renderer {

		namespace {
			constexpr float32 kPiSd = 3.14159265358979f;
			constexpr int32 kSdTextureLimit = 2048; // bord d'une texture 3D (D3D11 : 2048)

			// le lobe de la visibilite : max(0, n.w)^32, par cinq carres
			inline float32 Lobe32(float32 c) {
				if (c <= 0.80f) // 0,8^32 = 8e-4 : negligeable
					return 0.f;
				const float32 c2 = c * c, c4 = c2 * c2, c8 = c4 * c4, c16 = c8 * c8;
				return c16 * c16;
			}

			struct Random {
					uint64 s;

					uint32 Next() {
						const uint64 old = s;
						s = old * 6364136223846793005ULL + 1442695040888963407ULL;
						const uint32 x = (uint32)(((old >> 18u) ^ old) >> 27u);
						const uint32 r = (uint32)(old >> 59u);
						return (x >> r) | (x << ((0u - r) & 31u));
					}

					float32 F() {
						return (float32)(Next() >> 8) * (1.f / 16777216.f);
					}
			};

			inline uint64 Blend(uint64 z) {
				z += 0x9E3779B97F4A7C15ULL;
				z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
				z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
				return z ^ (z >> 31);
			}

			// Les directions d'une sonde : la spirale de Fibonacci sur la sphere (repartition
			// reguliere), tournee au hasard pour chaque sonde (rotation uniforme de Shoemake) : les
			// sondes voisines ne partagent pas les memes trous.
			void Directions(int32 n, uint64 seed, float32 *dirs) {
				Random h{Blend(seed)};
				const float32 u1 = h.F(), u2 = h.F(), u3 = h.F();
				const float32 a = math::NkSqrt(1.f - u1), b = math::NkSqrt(u1);
				const float32 qx = a * math::NkSin(2.f * kPiSd * u2), qy = a * math::NkCos(2.f * kPiSd * u2);
				const float32 qz = b * math::NkSin(2.f * kPiSd * u3), qw = b * math::NkCos(2.f * kPiSd * u3);
				const float32 orAngle = 2.39996322972865f; // pi (3 - racine de 5)
				for (int32 k = 0; k < n; ++k) {
					const float32 y = 1.f - (2.f * (float32)k + 1.f) / (float32)n;
					const float32 r = math::NkSqrt(y > 1.f || y < -1.f ? 0.f : 1.f - y * y);
					const float32 ph = orAngle * (float32)k;
					const float32 vx = r * math::NkCos(ph), vy = y, vz = r * math::NkSin(ph);
					// v' = v + 2w (q x v) + 2 q x (q x v)
					const float32 cx = qy * vz - qz * vy, cy = qz * vx - qx * vz, cz = qx * vy - qy * vx;
					const float32 ccx = qy * cz - qz * cy, ccy = qz * cx - qx * cz, ccz = qx * cy - qy * cx;
					dirs[k * 3] = vx + 2.f * (qw * cx + ccx);
					dirs[k * 3 + 1] = vy + 2.f * (qw * cy + ccy);
					dirs[k * 3 + 2] = vz + 2.f * (qw * cz + ccz);
				}
			}

			// (19/11/2026) la rotation de Directions seule (les memes trois tirages) : la carte tire
			// les directions elle-meme (NkSdSettings::cardBatch). Directions reste telle quelle (le processeur, au
			// bit).
			void QuaternionSonde(uint64 seed, float32 q[4]) {
				Random h{Blend(seed)};
				const float32 u1 = h.F(), u2 = h.F(), u3 = h.F();
				const float32 a = math::NkSqrt(1.f - u1), b = math::NkSqrt(u1);
				q[0] = a * math::NkSin(2.f * kPiSd * u2);
				q[1] = a * math::NkCos(2.f * kPiSd * u2);
				q[2] = b * math::NkSin(2.f * kPiSd * u3);
				q[3] = b * math::NkCos(2.f * kPiSd * u3);
			}

			inline usize Index(const NkSdVolume &v, int32 x, int32 y, int32 z) {
				return (((usize)z * (usize)v.H + (usize)y) * (usize)v.W + (usize)x) * 4u;
			}

			// Le bord d'une carte (repli octaedrique) : chaque texel de bord recopie le texel interieur
			// qui lui est voisin SUR LA SPHERE, pour que le filtrage bilineaire raccorde les aretes.
			void Bords(NkSdVolume &v, int32 x0, int32 y0, int32 z) {
				const int32 T = kSdTexels;
				auto copy = [&](int32 bx, int32 by, int32 ix, int32 iy) {
					const usize d = Index(v, x0 + bx, y0 + by, z), s = Index(v, x0 + ix, y0 + iy, z);
					for (int32 q = 0; q < 4; ++q)
						v.texels[d + (usize)q] = v.texels[s + (usize)q];
				};
				for (int32 i = 1; i <= T; ++i) {
					copy(i, 0, T + 1 - i, 1);
					copy(i, T + 1, T + 1 - i, T);
					copy(0, i, 1, T + 1 - i);
					copy(T + 1, i, T, T + 1 - i);
				}
				copy(0, 0, T, T);
				copy(T + 1, 0, 1, T);
				copy(0, T + 1, T, 1);
				copy(T + 1, T + 1, 1, 1);
			}
		} // namespace

		// ── l'octaedre ─────────────────────────────────────────────────────────────────
		void NkSdOctEncoder(const float32 d[3], float32 p[2]) {
			const float32 ax = d[0] < 0.f ? -d[0] : d[0], ay = d[1] < 0.f ? -d[1] : d[1],
						  az = d[2] < 0.f ? -d[2] : d[2];
			const float32 s = ax + ay + az > 1e-20f ? ax + ay + az : 1.f;
			float32 px = d[0] / s, pz = d[2] / s;
			if (d[1] < 0.f) {
				const float32 sx = px >= 0.f ? 1.f : -1.f, sz = pz >= 0.f ? 1.f : -1.f;
				const float32 apx = px < 0.f ? -px : px, apz = pz < 0.f ? -pz : pz;
				px = (1.f - apz) * sx;
				pz = (1.f - apx) * sz;
			}
			p[0] = px;
			p[1] = pz;
		}

		void NkSdOctDecoder(const float32 p[2], float32 d[3]) {
			const float32 apx = p[0] < 0.f ? -p[0] : p[0], apz = p[1] < 0.f ? -p[1] : p[1];
			float32 x = p[0], y = 1.f - apx - apz, z = p[1];
			if (y < 0.f) {
				const float32 sx = x >= 0.f ? 1.f : -1.f, sz = z >= 0.f ? 1.f : -1.f;
				x = (1.f - apz) * sx;
				z = (1.f - apx) * sz;
			}
			const float32 l = math::NkSqrt(x * x + y * y + z * z);
			d[0] = x / l;
			d[1] = y / l;
			d[2] = z / l;
		}

		// ── les demi-flottants ─────────────────────────────────────────────────────────
		uint16 NkSdToHalf(float32 f) {
			union {
					float32 f;
					uint32 u;
			} c;

			c.f = f;
			const uint32 u = c.u;
			const uint32 signe = (u >> 16) & 0x8000u;
			const uint32 ef = (u >> 23) & 0xFFu;
			uint32 m = u & 0x7FFFFFu;
			if (ef == 0xFFu) // infini, ou NaN
				return (uint16)(signe | 0x7C00u | (m ? 0x200u : 0u));
			const int32 e = (int32)ef - 127 + 15;
			if (e >= 31)
				return (uint16)(signe | 0x7BFFu); // borne a 65 504
			if (e <= 0) {						  // sous-normal
				if (e < -10)
					return (uint16)signe;
				m |= 0x800000u;
				const uint32 dec = (uint32)(14 - e);
				uint32 hm = m >> dec;
				const uint32 remaining = m & ((1u << dec) - 1u), moitie = 1u << (dec - 1u);
				if (remaining > moitie || (remaining == moitie && (hm & 1u)))
					++hm;
				return (uint16)(signe | hm);
			}
			uint32 h = signe | ((uint32)e << 10) | (m >> 13);
			const uint32 remaining = m & 0x1FFFu;
			if (remaining > 0x1000u || (remaining == 0x1000u && (h & 1u)))
				++h; // la retenue passe dans l'exposant : c'est voulu
			if ((h & 0x7FFFu) >= 0x7C00u)
				h = signe | 0x7BFFu;
			return (uint16)h;
		}

		float32 NkSdFromHalf(uint16 h) {
			const uint32 s = (uint32)(h & 0x8000u) << 16;
			const uint32 e = ((uint32)h >> 10) & 0x1Fu, m = (uint32)h & 0x3FFu;
			if (e == 0) {
				const float32 v = (float32)m * (1.f / 16777216.f);
				return s ? -v : v;
			}

			union {
					float32 f;
					uint32 u;
			} c;

			c.u = e == 31 ? (s | 0x7F800000u | (m << 13)) : (s | ((e - 15u + 127u) << 23) | (m << 13));
			return c.f;
		}

		// ── la grille ──────────────────────────────────────────────────────────────────
		bool NkSdPlacer(const float32 mn[3], const float32 mx[3], float32 pasMin, int32 budget, NkSdGrid &g) {
			if (pasMin <= 0.f || budget < 8)
				return false;
			float32 e[3];
			for (int32 a = 0; a < 3; ++a) {
				e[a] = mx[a] - mn[a];
				if (!(e[a] >= 0.f))
					return false;
			}
			float32 pas = pasMin;
			for (int32 attempt = 0; attempt < 200; ++attempt) {
				int32 n[3];
				for (int32 a = 0; a < 3; ++a) {
					n[a] = (int32)(e[a] / pas) + 2; // une sonde de plus : la grille couvre la boite
					if (n[a] < 2)
						n[a] = 2;
				}
				const int64 total = (int64)n[0] * (int64)n[1] * (int64)n[2];
				if (total <= (int64)budget && n[0] * kSdTile <= kSdTextureLimit && n[2] * kSdTile <= kSdTextureLimit &&
					n[1] * 2 <= kSdTextureLimit) {
					g.pas = pas;
					g.nx = n[0];
					g.ny = n[1];
					g.nz = n[2];
					// centree sur la boite
					for (int32 a = 0; a < 3; ++a)
						g.origine[a] = 0.5f * (mn[a] + mx[a]) - 0.5f * pas * (float32)(n[a] - 1);
					return true;
				}
				pas *= 1.08f;
			}
			return false;
		}

		void NkSdTexel(const NkSdVolume &v, int32 ix, int32 iy, int32 iz, int32 slice, int32 tx, int32 ty,
					   float32 out[4]) {
			const usize i = Index(v, ix * kSdTile + tx, iz * kSdTile + ty, iy * 2 + slice);
			for (int32 q = 0; q < 4; ++q)
				out[q] = NkSdFromHalf(v.texels[i + (usize)q]);
		}

		// ── la cuisson ─────────────────────────────────────────────────────────────────
		void NkSdDimensions(const NkSdGrid &g, NkSdVolume &v) {
			v.W = g.nx * kSdTile;
			v.H = g.nz * kSdTile;
			v.D = g.ny * 2;
		}

		bool NkSdBake(const NkSdGrid &g, const NkSdSettings &r, NkSdVolume &v, NkSdStats *st,
					  threading::NkThreadPool *group) {
			const NkElapsedTime t0 = NkChrono::Now();
			if (g.nx < 2 || g.ny < 2 || g.nz < 2 || r.rays < 16)
				return false;
			v.grille = g;
			NkSdDimensions(g, v);
			v.reflets = 0; // (09/12/2026) une cuisson neuve repart sans sondes de reflet (NkSrBake les ajoute)
			v.texels.Resize((usize)v.W * (usize)v.H * (usize)v.D * 4u);
			// (18/11/2026) la cuisson progressive part du volume d'avant : une sonde pas encore recuite le garde
			// (sans depart de la meme taille, pas de publication : des sondes pas encore cuites seraient a zero)
			const bool progressif = r.start && r.start->Size() == v.texels.Size();
			if (progressif)
				memory::NkMemCopy(v.texels.Data(), r.start->Data(), v.texels.Size() * sizeof(uint16));
			// les directions des texels (centres), une fois
			const int32 T = kSdTexels;
			float32 dirTexel[kSdTexels * kSdTexels * 3];
			for (int32 ty = 0; ty < T; ++ty)
				for (int32 tx = 0; tx < T; ++tx) {
					const float32 p[2] = {((float32)tx + 0.5f) / (float32)T * 2.f - 1.f,
										  ((float32)ty + 0.5f) / (float32)T * 2.f - 1.f};
					NkSdOctDecoder(p, dirTexel + (ty * T + tx) * 3);
				}
			const float32 dmax = 2.f * g.pas * 1.7320508f;
			const int32 n = r.rays;
			// CONTRE-EPREUVE du banc : NK_SONDES_MUTATION=1 oublie le cosinus de l'irradiance (le four
			// blanc rend alors 2 pi au lieu de pi : le banc doit rougir)
			const char *mu = env::GetEnvVar("NK_SONDES_MUTATION");
			const bool mutation = mu && mu[0] == '1';
			const int32 total = g.nx * g.ny * g.nz;
			NkVector<uint64> probeRays;
			NkVector<uint8> eteinte;
			probeRays.Resize((usize)total);
			eteinte.Resize((usize)total);
			// les tampons de travail : alloues ICI, une fois, par lots de sondes (aucune allocation
			// dans les fils)
			const int32 lot = 256;
			NkVector<float32> tDirs, tRad, tDist;
			NkVector<uint8> tDos, tEchec;
			tDirs.Resize((usize)lot * (usize)n * 3u);
			tRad.Resize((usize)lot * (usize)n * 3u);
			tDist.Resize((usize)lot * (usize)n);
			tDos.Resize((usize)lot * (usize)n);
			tEchec.Resize((usize)lot);
			// (18/11/2026) L'ORDRE : par distance croissante a `prio` (l'oeil), sinon l'ordre d'avant. La graine
			// d'une sonde depend de son INDEX, pas de son rang : le volume fini est le meme au bit, seul l'ordre
			// change.
			NkVector<int32> order;
			order.Resize((usize)total);
			for (int32 k = 0; k < total; ++k)
				order[(usize)k] = k;
			if (r.prio) {
				NkVector<float32> d2;
				d2.Resize((usize)total);
				for (int32 k = 0; k < total; ++k) {
					const float32 dx = g.origine[0] + g.pas * (float32)(k % g.nx) - r.prio[0];
					const float32 dy = g.origine[1] + g.pas * (float32)((k / g.nx) % g.ny) - r.prio[1];
					const float32 dz = g.origine[2] + g.pas * (float32)(k / (g.nx * g.ny)) - r.prio[2];
					d2[(usize)k] = dx * dx + dy * dy + dz * dz;
				}
				const float32 *pd = d2.Data();
				NkSort(order.Data(), order.Data() + total, [pd](int32 a, int32 b) {
					// Tri par distance, puis par indice.
					return pd[a] < pd[b] || (pd[a] == pd[b] && a < b);
				});
			}
			int32 begin = 0;
			// (19/11/2026) BRIQUE 3 : LA CARTE TRACE LES RAYONS DU LOT (NkSdSettings::batchRays). Phase 1 :
			// les directions, l'origine et la graine de chaque sonde du lot ; puis la carte ; phase 2 : la reduction en
			// texels d'avant, inchangee, sur ce que la carte a rendu. Sans batchRays : la phase 0, le chemin d'avant au
			// bit.
			int32 phaseLot = 0;
			bool perMap = r.batchRays != nullptr;
			NkVector<float32> origLot;
			NkVector<uint64> batchSeed;
			if (perMap) {
				origLot.Resize((usize)lot * 3u);
				batchSeed.Resize((usize)lot);
			}
			float64 msCard = 0.0;
			int32 cardBatches = 0;
			// (19/11/2026) BRIQUE 3, SUITE : LE LOT ENTIER PAR LA CARTE (NkSdSettings::cardBatch) --
			// par sonde (origine, dmax, quaternion de Directions, graine) ; la carte rend les texels ; ici, les
			// demi-flottants et les bords seulement. Sans cardBatch : rien de ce qui suit ne s'execute (au bit).
			bool parLot = r.cardBatch != nullptr;
			static const int32 sControlMutation =
				[] { // les contre-epreuves du temoin de la carte (plus bas) : 1, 2
					const char *v = env::GetEnvVar("NK_SONDES_CARTE_TEMOIN_MUTATION");
					return v && (v[0] == '1' || v[0] == '2') ? (int32)(v[0] - '0') : 0;
				}();
			NkVector<float32> sondeLot, texLot;
			NkVector<uint64> batchSeed2;
			if (parLot) {
				sondeLot.Resize((usize)lot * 8u);
				batchSeed2.Resize((usize)lot);
				texLot.Resize((usize)lot * (usize)(T * T) * 8u);
			}
			float64 msLot = 0.0;
			int32 lotsLot = 0;
			auto sonde = [&](nk_size jj) {
				const int32 j = (int32)jj;
				if (begin + j >= total)
					return;
				const int32 k = order[(usize)(begin + j)];
				const int32 ix = k % g.nx, iy = (k / g.nx) % g.ny, iz = k / (g.nx * g.ny);
				const float32 o[3] = {g.origine[0] + g.pas * (float32)ix, g.origine[1] + g.pas * (float32)iy,
									  g.origine[2] + g.pas * (float32)iz};
				float32 *dirs = tDirs.Data() + (usize)j * (usize)n * 3u;
				float32 *rad = tRad.Data() + (usize)j * (usize)n * 3u;
				float32 *dist = tDist.Data() + (usize)j * (usize)n;
				uint8 *dos = tDos.Data() + (usize)j * (usize)n;
				Directions(n, (uint64)k * 0x9E3779B97F4A7C15ULL + 7u, dirs);
				uint64 ry = 0;
				if (phaseLot == 1) { // brique 3 : ce que la carte doit savoir de cette sonde
					for (int32 q = 0; q < 3; ++q)
						origLot[(usize)j * 3u + (usize)q] = o[q];
					batchSeed[(usize)j] = Blend((uint64)k + 0xA5A5ULL);
					return;
				}
				if (phaseLot == 2) // brique 3 : la carte a trace les rayons de cette sonde
					ry = (uint64)n;
				if (phaseLot != 2 &&
					!NkTcProbeRays(o, dirs, n, Blend((uint64)k + 0xA5A5ULL), dmax, r.tracer, rad, dist, dos, &ry)) {
					tEchec[(usize)j] = 1u;
					return;
				}
				probeRays[(usize)k] = ry;
				int32 nDos = 0, nCiel = 0;
				for (int32 i = 0; i < n; ++i) {
					nDos += dos[(usize)i] == 1u ? 1 : 0;
					nCiel += dos[(usize)i] == 2u ? 1 : 0;
				}
				// la part du ciel de TOUTE la sphere : ~0,5 dehors pres d'un mur, < 0,1 dans une piece meme
				// pres d'une grande baie -- c'est elle qui dit « dedans / dehors » au temps reel
				const float32 cielTotal = (float32)nCiel / (float32)n;
				const bool active = (float32)nDos < r.backThreshold * (float32)n;
				eteinte[(usize)k] = active ? 0u : 1u;
				const float32 kE = 4.f * kPiSd / (float32)n;
				for (int32 t = 0; t < T * T; ++t) {
					const float32 *nt = dirTexel + t * 3;
					float32 E[3] = {0.f, 0.f, 0.f}, sw = 0.f, sd = 0.f, sd2 = 0.f, sc = 0.f, sct = 0.f;
					for (int32 i = 0; i < n; ++i) {
						const float32 *w = dirs + i * 3;
						const float32 c = nt[0] * w[0] + nt[1] * w[1] + nt[2] * w[2];
						if (c <= 0.f)
							continue;
						// la part du ciel (ponderee en cosinus) : 1 dehors a decouvert, ~0 dans une piece
						sct += c;
						if (dos[(usize)i] == 2u)
							sc += c;
						const float32 ce = mutation ? 1.f : c;
						E[0] += rad[(usize)i * 3] * ce;
						E[1] += rad[(usize)i * 3 + 1] * ce;
						E[2] += rad[(usize)i * 3 + 2] * ce;
						const float32 lw = Lobe32(c);
						if (lw > 0.f) {
							const float32 d = dist[(usize)i];
							sw += lw;
							sd += lw * d;
							sd2 += lw * d * d;
						}
					}
					const float32 mu = sw > 0.f ? sd / sw : dmax, mu2 = sw > 0.f ? sd2 / sw : dmax * dmax;
					const int32 tx = t % T, ty = t / T;
					const usize ii = Index(v, ix * kSdTile + 1 + tx, iz * kSdTile + 1 + ty, iy * 2);
					v.texels[ii] = NkSdToHalf(E[0] * kE);
					v.texels[ii + 1] = NkSdToHalf(E[1] * kE);
					v.texels[ii + 2] = NkSdToHalf(E[2] * kE);
					// a : la part du ciel S(n) dans [0, 1] ; -1 : sonde eteinte (enfermee dans un mur)
					v.texels[ii + 3] = NkSdToHalf(active ? (sct > 0.f ? sc / sct : 0.f) : -1.f);
					const usize iv = Index(v, ix * kSdTile + 1 + tx, iz * kSdTile + 1 + ty, iy * 2 + 1);
					v.texels[iv] = NkSdToHalf(mu);
					v.texels[iv + 1] = NkSdToHalf(mu2);
					v.texels[iv + 2] = NkSdToHalf(cielTotal);
					v.texels[iv + 3] = NkSdToHalf(1.f);
				}
				Bords(v, ix * kSdTile, iz * kSdTile, iy * 2);
				Bords(v, ix * kSdTile, iz * kSdTile, iy * 2 + 1);
			};
			auto write = [&](nk_size jj) { // les texels rendus par la carte -> le volume
				const int32 j = (int32)jj;
				if (begin + j >= total)
					return;
				const int32 k = order[(usize)(begin + j)];
				const int32 ix = k % g.nx, iy = (k / g.nx) % g.ny, iz = k / (g.nx * g.ny);
				const float32 *s = texLot.Data() + (usize)j * (usize)(T * T) * 8u;
				for (int32 t = 0; t < T * T; ++t) {
					const float32 *e = s + (usize)t * 8u;
					const int32 tx = t % T, ty = t / T;
					const usize ii = Index(v, ix * kSdTile + 1 + tx, iz * kSdTile + 1 + ty, iy * 2);
					const usize iv = Index(v, ix * kSdTile + 1 + tx, iz * kSdTile + 1 + ty, iy * 2 + 1);
					for (int32 q = 0; q < 4; ++q) {
						v.texels[ii + (usize)q] = NkSdToHalf(e[q]);
						v.texels[iv + (usize)q] = NkSdToHalf(e[4 + q]);
					}
				}
				eteinte[(usize)k] = s[3] < -0.5f ? 1u : 0u; // a = -1 sur toute la carte d'une sonde eteinte
				probeRays[(usize)k] = (uint64)n;
				Bords(v, ix * kSdTile, iz * kSdTile, iy * 2);
				Bords(v, ix * kSdTile, iz * kSdTile, iy * 2 + 1);
			};
			threading::NkThreadPool &pool = group ? *group : threading::NkThreadPool::GetGlobal();
			for (begin = 0; begin < total; begin += lot) {
				bool batchDone = false; // le lot entier par la carte
				if (parLot) {
					const NkElapsedTime tc = NkChrono::Now();
					const int32 m = total - begin < lot ? total - begin : lot;
					for (int32 j = 0; j < m; ++j) {
						const int32 k = order[(usize)(begin + j)];
						const int32 ix = k % g.nx, iy = (k / g.nx) % g.ny, iz = k / (g.nx * g.ny);
						float32 *s = sondeLot.Data() + (usize)j * 8u;
						s[0] = g.origine[0] + g.pas * (float32)ix;
						s[1] = g.origine[1] + g.pas * (float32)iy;
						s[2] = g.origine[2] + g.pas * (float32)iz;
						s[3] = dmax;
						QuaternionSonde((uint64)k * 0x9E3779B97F4A7C15ULL + 7u, s + 4);
						batchSeed2[(usize)j] = Blend((uint64)k + 0xA5A5ULL);
					}
					// contre-epreuve du temoin : NK_SONDES_CARTE_TEMOIN_MUTATION=1 envoie a la carte des
					// origines deplacees de 1000 m vers le haut (la carte « ne voit pas la scene ») : le temoin doit
					// refuser
					if (begin == 0 && sControlMutation == 1)
						for (int32 j = 0; j < m; ++j)
							sondeLot[(usize)j * 8u + 1u] += 1000.f;
					uint64 ryc = 0;
					batchDone = r.cardBatch(sondeLot.Data(), batchSeed2.Data(), m, n, r.backThreshold, mutation,
											r.tracer, texLot.Data(), &ryc);
					// =2 : l'irradiance rendue par la carte x 0,3 (un eclairage indirect faux, la part du ciel juste)
					if (begin == 0 && sControlMutation == 2 && batchDone)
						for (usize q = 0; q < (usize)m * (usize)(T * T); ++q)
							for (int32 c = 0; c < 3; ++c)
								texLot[q * 8u + (usize)c] *= 0.3f;
					// (19/11/2026) LE TEMOIN DE LA CARTE, au premier lot de chaque cuisson : 8 sondes etalees
					// sur le lot, retracees par le PROCESSEUR (memes directions, NkTcProbeRays). La part du ciel de
					// toute la sphere et l'extinction ne dependent que de la premiere intersection (seuls les arrondis
					// different) ; l'irradiance (la meme somme, le tirage seul differe) doit s'accorder a 20 % sur les
					// 8 sondes. En desaccord, la carte ne voit pas la scene du processeur (serie f1_n32 : 5 sondes
					// eteintes au lieu de 6837, l'image jaune) : refus, le processeur fait toute la cuisson. Toujours
					// la ; son cout est ecrit.
					if (batchDone && begin == 0) {
						const NkElapsedTime tt = NkChrono::Now();
						const int32 kT = m < 8 ? m : 8;
						float32 skyDeviation = 0.f;
						int32 desaccords = 0;
						bool traces = true;
						float64 eCpu = 0.0, eMap = 0.0;
						const float32 kEt = 4.f * kPiSd / (float32)n;
						for (int32 it = 0; it < kT && traces; ++it) {
							const int32 j = (it * m) / kT;
							const int32 k = order[(usize)j];
							const float32 *so = sondeLot.Data() + (usize)j * 8u;
							const float32 o[3] = {so[0], sControlMutation == 1 ? so[1] - 1000.f : so[1], so[2]};
							float32 *dirs = tDirs.Data();
							Directions(n, (uint64)k * 0x9E3779B97F4A7C15ULL + 7u, dirs);
							uint64 ryt = 0;
							traces = NkTcProbeRays(o, dirs, n, Blend((uint64)k + 0xA5A5ULL), dmax, r.tracer,
												   tRad.Data(), tDist.Data(), tDos.Data(), &ryt);
							int32 nDos = 0, nCiel = 0;
							for (int32 i = 0; i < n; ++i) {
								nDos += tDos[(usize)i] == 1u ? 1 : 0;
								nCiel += tDos[(usize)i] == 2u ? 1 : 0;
							}
							const float32 *s = texLot.Data() + (usize)j * (usize)(T * T) * 8u;
							const float32 d = s[6] - (float32)nCiel / (float32)n;
							skyDeviation += d < 0.f ? -d : d;
							const bool eteinteCpu = !((float32)nDos < r.backThreshold * (float32)n);
							desaccords += ((s[3] < -0.5f) != eteinteCpu) ? 1 : 0;
							// l'irradiance des 64 texels (luminance), la somme de la reduction, des deux cotes
							for (int32 t = 0; t < T * T; ++t) {
								const float32 *nt = dirTexel + t * 3;
								float32 E[3] = {0.f, 0.f, 0.f};
								for (int32 i = 0; i < n; ++i) {
									const float32 *w = dirs + i * 3;
									const float32 c = nt[0] * w[0] + nt[1] * w[1] + nt[2] * w[2];
									if (c <= 0.f)
										continue;
									const float32 ce = mutation ? 1.f : c;
									for (int32 q = 0; q < 3; ++q)
										E[q] += tRad[(usize)i * 3u + (usize)q] * ce;
								}
								eCpu += (float64)(0.2126f * E[0] + 0.7152f * E[1] + 0.0722f * E[2]) * (float64)kEt;
								const float32 *e = s + (usize)t * 8u;
								eMap += (float64)(0.2126f * e[0] + 0.7152f * e[1] + 0.0722f * e[2]);
							}
						}
						skyDeviation /= (float32)(kT > 0 ? kT : 1);
						const float64 rapportE = eCpu > 1e-6 ? eMap / eCpu : (eMap > 1e-6 ? 99.0 : 1.0);
						const bool accord =
							traces && skyDeviation <= 0.05f && desaccords <= 1 && rapportE >= 0.8 && rapportE <= 1.25;
						NkPrintfOutput(
							"[sondes] TEMOIN DE LA CARTE : %d sonde(s) retracee(s) par le processeur en %.0f ms ; part "
							"du ciel a %.3f "
							"pres, %d extinction(s) en desaccord, irradiance carte / processeur %.3f : %s%s\n",
							(int)kT, (NkChrono::Now() - tt).ToMilliseconds(), (double)skyDeviation, (int)desaccords,
							rapportE, accord ? "D'ACCORD" : "REFUS, le processeur fait la cuisson",
							sControlMutation ? " (MUTATION du banc)" : "");
						if (!accord)
							batchDone = false;
					}
					parLot = batchDone;
					if (batchDone) {
						pool.ParallelFor((nk_size)lot, write, (nk_size)4);
						pool.Join();
					} else
						NkPrintfOutput("[sondes] la carte refuse le lot entier des sondes %d a %d : %s fait la suite\n",
									   (int)begin, (int)(begin + m - 1),
									   r.batchRays ? "la carte (rayons seuls)" : "le processeur");
					msLot += (NkChrono::Now() - tc).ToMilliseconds();
					lotsLot += batchDone ? 1 : 0;
				}
				if (perMap && !batchDone) { // brique 3 : phase 1, la carte, puis la reduction (phase 2) par la
											// boucle d'avant
					const NkElapsedTime tc = NkChrono::Now();
					const int32 m = total - begin < lot ? total - begin : lot;
					phaseLot = 1;
					pool.ParallelFor((nk_size)lot, sonde, (nk_size)4);
					pool.Join();
					uint64 ryc = 0;
					perMap = r.batchRays(origLot.Data(), m, tDirs.Data(), n, batchSeed.Data(), dmax, r.tracer,
										 tRad.Data(), tDist.Data(), tDos.Data(), &ryc);
					phaseLot = perMap ? 2 : 0;
					if (!perMap)
						NkPrintfOutput(
							"[sondes] la carte refuse le lot des sondes %d a %d : le processeur fait la suite\n",
							(int)begin, (int)(begin + m - 1));
					msCard += (NkChrono::Now() - tc).ToMilliseconds();
					cardBatches += perMap ? 1 : 0;
				}
				if (!batchDone) { // sinon la carte a tout fait
					pool.ParallelFor((nk_size)lot, sonde, (nk_size)4);
					pool.Join();
				}
				for (int32 j = 0; j < lot; ++j)
					if (tEchec[(usize)j])
						return false;
				// (18/11/2026) la PUBLICATION : le lot est fini, le volume est coherent ; le fil de l'image le
				// monte 1 demande -> 2 pret ; le fil de l'image prend 2 -> 3 (il monte) puis pose 0. Sans reponse en
				// 0,5 s (fil de l'image arrete, fermeture), la cuisson reprend 2 -> 0 : celui des deux qui change 2
				// gagne, jamais les deux.
				if (progressif && r.publication && r.publication->Load() == 1) {
					if (r.faites)
						*r.faites = begin + lot < total ? begin + lot : total; // lu apres le 2 (ordre de l'atomique)
					r.publication->Store(2);
					const NkElapsedTime tw = NkChrono::Now();
					for (;;) {
						const int32 s = r.publication->Load();
						if (s != 2 && s != 3)
							break;
						if (s == 2 && (NkChrono::Now() - tw).ToMilliseconds() > 500.0) {
							int32 expected = 2;
							if (r.publication->CompareExchangeStrong(expected, 0))
								break;
						}
						threading::Yield();
					}
				}
			}
			uint64 ry = 0;
			int32 nEteintes = 0;
			for (int32 k = 0; k < total; ++k) {
				ry += probeRays[(usize)k];
				nEteintes += eteinte[(usize)k] ? 1 : 0;
			}
			const float64 ms = (NkChrono::Now() - t0).ToMilliseconds();
			if (st) {
				st->ms = ms;
				st->rays = ry;
				st->sondes = total;
				st->eteintes = nEteintes;
			}
			NkPrintfOutput("[sondes] CUISSON : %dx%dx%d sondes (pas %.2f m, origine %.2f %.2f %.2f), %d rayons/sonde, "
						   "%d eteinte(s) ; "
						   "%.0f ms, %.1f Mrayons ; volume %dx%dx%d RGBA16F (%.1f Mo)\n",
						   (int)g.nx, (int)g.ny, (int)g.nz, (double)g.pas, (double)g.origine[0], (double)g.origine[1],
						   (double)g.origine[2], (int)n, (int)nEteintes, ms, (double)ry * 1e-6, (int)v.W, (int)v.H,
						   (int)v.D, (double)v.texels.Size() * 2.0 / (1024.0 * 1024.0));
			// (03/12/2026) LE VIDAGE, pour prouver les sondes au md5 : l'image temps reel varie d'une course
			// a l'autre (le bruit de course), le volume cuit doit, lui, se reproduire. NK_SONDES_VIDAGE=<fichier> ecrit
			// le volume fini TEL QUEL (les texels RGBA16F : W x H x D x 4 demi-flottants, sans en-tete) ; la premiere
			// cuisson de la course dans <fichier>, les suivantes dans <fichier>.1, .2, ... Coupe par defaut : rien
			// n'est ecrit et le rendu ne change pas.
			{
				const char *vidage = env::GetEnvVar("NK_SONDES_VIDAGE");
				if (vidage && vidage[0]) {
					static NkAtomic<int32> sFlushRank(0);
					const int32 rank = sFlushRank.FetchAdd(1);
					char path[1024];
					if (rank == 0)
						NkSnprintf(path, sizeof(path), "%s", vidage);
					else
						NkSnprintf(path, sizeof(path), "%s.%d", vidage, (int)rank);
					NkVector<nk_uint8> o;
					o.Resize(v.texels.Size() * sizeof(uint16));
					memory::NkMemCopy(o.Data(), v.texels.Data(), o.Size());
					const bool ok = NkFile::WriteAllBytes(path, o);
					NkPrintfOutput("[sondes] VIDAGE : volume %dx%dx%d (%llu octets) %s : %s\n", (int)v.W, (int)v.H,
								   (int)v.D, (unsigned long long)o.Size(), ok ? "ecrit" : "NON ecrit", path);
				}
			}
			if (r.batchRays) // brique 3 : la part de la carte (les rayons comptes : un par direction, sans les
							 // rebonds)
				NkPrintfOutput(
					"[sondes] PAR LA CARTE : %d lot(s) sur %d, %.0f ms (directions, carte, sans la reduction)%s\n",
					(int)cardBatches, (int)((total + lot - 1) / lot), msCard,
					perMap ? "" : " ; REPLI sur le processeur");
			if (r.cardBatch) // le lot entier : sondes, carte (rayons + reduction), texels ecrits
				NkPrintfOutput(
					"[sondes] LOT ENTIER PAR LA CARTE : %d lot(s) sur %d, %.0f ms (sondes, carte, texels)%s\n",
					(int)lotsLot, (int)((total + lot - 1) / lot), msLot, parLot ? "" : " ; REPLI");
			return true;
		}

		// ── le banc ────────────────────────────────────────────────────────────────────
		int32 NkSdBanc() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[sondes-banc] %-44s mesure %.5f attendu %.5f : %s\n", what, mesure, expected,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			// 1. l'octaedre : aller-retour sur des directions au hasard, et centres de texels
			{
				Random h{12345u};
				float32 worst = 0.f;
				for (int32 i = 0; i < 2000; ++i) {
					const float32 z = 1.f - 2.f * h.F(), ph = 2.f * kPiSd * h.F(), r = math::NkSqrt(1.f - z * z);
					const float32 d[3] = {r * math::NkCos(ph), z, r * math::NkSin(ph)};
					float32 p[2], d2[3];
					NkSdOctEncoder(d, p);
					NkSdOctDecoder(p, d2);
					const float32 e = (d[0] - d2[0]) * (d[0] - d2[0]) + (d[1] - d2[1]) * (d[1] - d2[1]) +
									  (d[2] - d2[2]) * (d[2] - d2[2]);
					if (e > worst)
						worst = e;
				}
				verdict(worst < 1e-10f, "octaedre : aller-retour (ecart^2 max)", (float64)worst, 0.0);
				// les bords : (1, v) et (1, -v) designent la meme direction
				const float32 a[2] = {1.f, 0.4f}, b[2] = {1.f, -0.4f};
				float32 da[3], db[3];
				NkSdOctDecoder(a, da);
				NkSdOctDecoder(b, db);
				const float32 e = (da[0] - db[0]) * (da[0] - db[0]) + (da[1] - db[1]) * (da[1] - db[1]) +
								  (da[2] - db[2]) * (da[2] - db[2]);
				verdict(e < 1e-10f, "octaedre : arete repliee (miroir)", (float64)e, 0.0);
			}
			// 2. les demi-flottants
			{
				const float32 vals[7] = {0.f, 1.f, -2.5f, 3.14159265f, 65504.f, 1e-5f, 0.333333f};
				float32 worst = 0.f;
				for (int32 i = 0; i < 7; ++i) {
					const float32 r = NkSdFromHalf(NkSdToHalf(vals[i]));
					const float32 ref = vals[i] < 0.f ? -vals[i] : vals[i];
					const float32 e = (r - vals[i] < 0.f ? vals[i] - r : r - vals[i]) / (ref > 1e-3f ? ref : 1e-3f);
					if (e > worst)
						worst = e;
				}
				verdict(worst < 1e-3f, "demi-flottants : erreur relative max", (float64)worst, 0.0);
				verdict(NkSdFromHalf(NkSdToHalf(1e9f)) == 65504.f, "demi-flottants : borne a 65504",
						(float64)NkSdFromHalf(NkSdToHalf(1e9f)), 65504.0);
			}
			// une scene : un ciel uniforme de radiance 1, sans soleil ni source, et un mur facultatif
			auto preparer = [&](bool mur) -> bool {
				NkScArchviz s;
				auto sommet = [&](float32 x, float32 y, float32 z, float32 nx, float32 ny, float32 nz) {
					s.P.PushBack(x);
					s.P.PushBack(y);
					s.P.PushBack(z);
					s.N.PushBack(nx);
					s.N.PushBack(ny);
					s.N.PushBack(nz);
					s.UV.PushBack(0.f);
					s.UV.PushBack(0.f);
				};
				NkScMateriau m;
				m.color[0] = m.color[1] = m.color[2] = 0.5f;
				m.rugosite = 1.f;
				s.mats.PushBack(m);
				if (mur) {
					// le plan x = 0,3, normale +x (la sonde de l'origine en voit l'ARRIERE)
					sommet(0.3f, -50.f, -50.f, 1.f, 0.f, 0.f);
					sommet(0.3f, 50.f, -50.f, 1.f, 0.f, 0.f);
					sommet(0.3f, 50.f, 50.f, 1.f, 0.f, 0.f);
					sommet(0.3f, -50.f, 50.f, 1.f, 0.f, 0.f);
				} else {
					// un grain de geometrie tres loin (le traceur veut au moins un triangle)
					sommet(5000.f, 5000.f, 5000.f, 0.f, 1.f, 0.f);
					sommet(5000.01f, 5000.f, 5000.f, 0.f, 1.f, 0.f);
					sommet(5000.f, 5000.f, 5000.01f, 0.f, 1.f, 0.f);
					sommet(5000.01f, 5000.f, 5000.01f, 0.f, 1.f, 0.f);
				}
				const uint32 q[6] = {0, 1, 2, 0, 2, 3};
				for (int32 i = 0; i < 6; ++i)
					s.sorting.PushBack(q[i]);
				s.triMat.PushBack(0);
				s.triMat.PushBack(0);
				s.soleilE = 0.f;
				for (int32 a = 0; a < 3; ++a) {
					s.cielZenith[a] = 1.f;
					s.cielHorizon[a] = 1.f;
					s.mn[a] = -50.f;
					s.mx[a] = 50.f;
				}
				s.cielIntensite = 1.f;
				NkTcStats st;
				return NkTcPreparer(s, nullptr, &st);
			};
			NkSdSettings r;
			r.rays = 1024;
			// 3. le four blanc : E(n) = pi partout ; la visibilite vaut la borne (aucun impact)
			if (preparer(false)) {
				NkSdGrid g;
				g.pas = 1.f;
				NkSdVolume v;
				NkSdStats st;
				if (NkSdBake(g, r, v, &st)) {
					float32 worst = 0.f, worstVis = 0.f, actives = 1.f;
					const float32 dmax = 2.f * 1.7320508f;
					for (int32 k = 0; k < 8; ++k)
						for (int32 t = 0; t < kSdTexels * kSdTexels; ++t) {
							float32 a[4], b[4];
							NkSdTexel(v, k & 1, (k >> 1) & 1, (k >> 2) & 1, 0, 1 + t % kSdTexels, 1 + t / kSdTexels, a);
							NkSdTexel(v, k & 1, (k >> 1) & 1, (k >> 2) & 1, 1, 1 + t % kSdTexels, 1 + t / kSdTexels, b);
							for (int32 c = 0; c < 3; ++c) {
								const float32 e = a[c] / kPiSd - 1.f;
								const float32 ae = e < 0.f ? -e : e;
								if (ae > worst)
									worst = ae;
							}
							const float32 ev = b[0] / dmax - 1.f;
							const float32 aev = ev < 0.f ? -ev : ev;
							if (aev > worstVis)
								worstVis = aev;
							if (a[3] < 0.99f || b[2] < 0.99f) // active ET part du ciel 1 (tous les rayons s'echappent)
								actives = 0.f;
						}
					verdict(worst < 0.03f, "four blanc : |E/pi - 1| max (8 sondes x 64)", (float64)worst, 0.0);
					verdict(worstVis < 0.01f, "four blanc : visibilite = borne (ecart relatif)", (float64)worstVis,
							0.0);
					verdict(actives > 0.5f, "four blanc : actives, part du ciel = 1", (float64)actives, 1.0);
				} else
					verdict(false, "four blanc : cuisson", 0.0, 1.0);
			} else
				verdict(false, "four blanc : preparation", 0.0, 1.0);
			// 4. le mur x = 0,3 (albedo 0,5) : la sonde (0,0,0) en voit l'arriere (eteinte), la sonde
			// (1,0,0) l'avant : vers -x, un mur de radiance 0,5 (E = 0,5 pi) a 0,7 m ; vers +x le ciel
			if (preparer(true)) {
				NkSdGrid g;
				g.pas = 1.f;
				NkSdVolume v;
				NkSdStats st;
				if (NkSdBake(g, r, v, &st)) {
					// le texel dont la direction est la plus proche de -x, et de +x
					int32 tm = 0, tp = 0;
					float32 bm = -2.f, bp = -2.f;
					for (int32 t = 0; t < kSdTexels * kSdTexels; ++t) {
						const float32 p[2] = {((float32)(t % kSdTexels) + 0.5f) / (float32)kSdTexels * 2.f - 1.f,
											  ((float32)(t / kSdTexels) + 0.5f) / (float32)kSdTexels * 2.f - 1.f};
						float32 d[3];
						NkSdOctDecoder(p, d);
						if (-d[0] > bm) {
							bm = -d[0];
							tm = t;
						}
						if (d[0] > bp) {
							bp = d[0];
							tp = t;
						}
					}
					float32 a0[4], am[4], ap[4], vm[4];
					NkSdTexel(v, 0, 0, 0, 0, 1, 1, a0);
					NkSdTexel(v, 1, 0, 0, 0, 1 + tm % kSdTexels, 1 + tm / kSdTexels, am);
					NkSdTexel(v, 1, 0, 0, 0, 1 + tp % kSdTexels, 1 + tp / kSdTexels, ap);
					NkSdTexel(v, 1, 0, 0, 1, 1 + tm % kSdTexels, 1 + tm / kSdTexels, vm);
					verdict(a0[3] < -0.5f, "mur : la sonde de dos est eteinte (a = -1)", (float64)a0[3], -1.0);
					verdict(am[3] > -0.5f, "mur : la sonde de face est active", (float64)am[3], 0.0);
					verdict(am[3] < 0.10f, "mur : part du ciel vers -x (le mur)", (float64)am[3], 0.0);
					verdict(ap[3] > 0.85f, "mur : part du ciel vers +x (le ciel)", (float64)ap[3], 1.0);
					const float32 em = am[1] / kPiSd;
					verdict(em > 0.45f && em < 0.56f, "mur : E(-x)/pi (mur de radiance 0,5)", (float64)em, 0.5);
					const float32 ep = ap[1] / kPiSd;
					verdict(ep > 0.90f && ep < 1.10f, "mur : E(+x)/pi (le ciel, un peu de mur)", (float64)ep, 1.0);
					verdict(vm[0] > 0.66f && vm[0] < 0.80f, "mur : distance moyenne vers -x (0,7 m)", (float64)vm[0],
							0.7);
					verdict(vm[2] > 0.45f && vm[2] < 0.55f, "mur : part du ciel de la sphere (moitie)", (float64)vm[2],
							0.5);
				} else
					verdict(false, "mur : cuisson", 0.0, 1.0);
			} else
				verdict(false, "mur : preparation", 0.0, 1.0);
			NkPrintfOutput("[sondes-banc] %s : %d echec(s)\n", failures ? "ROUGE" : "VERT", (int)failures);
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
