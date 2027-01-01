/**
 * @file NkCloudNoise.cpp
 * @brief Le calcul des bruits des nuages en volume (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Environment/NkCloudNoise.h"
#include "NKMath/NkFunctions.h"
#include "NKThreading/NkThreadPool.h"

namespace nkentseu {
	namespace renderer {

		namespace {

			/// Un hachage entier de trois coordonnées et d'une graine (multiplications impaires et décalages).
			uint32 HashCell(uint32 x, uint32 y, uint32 z, uint32 seed) {
				uint32 h = seed * 0x9E3779B1u;
				h = (h ^ x) * 0x85EBCA77u;
				h ^= h >> 15;
				h = (h ^ y) * 0xC2B2AE3Du;
				h ^= h >> 13;
				h = (h ^ z) * 0x27D4EB2Fu;
				h ^= h >> 16;
				return h;
			}

			float32 Unit(uint32 h) {
				return static_cast<float32>(h & 0xFFFFu) / 65535.f;
			}

			float32 Clamp01(float32 v) {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}

			float32 Mix(float32 a, float32 b, float32 t) {
				return a + (b - a) * t;
			}

			float32 Fade(float32 t) {
				return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
			}

			/// Le produit d'un gradient (une des douze arêtes du cube) et de l'écart au sommet.
			float32 EdgeGradient(uint32 h, float32 x, float32 y, float32 z) {
				const uint32 k = h % 12u;
				const float32 u = k < 8u ? x : y;
				const float32 v = k < 4u ? y : z;
				return ((h & 0x10000u) ? -u : u) + ((h & 0x20000u) ? -v : v);
			}

			/// Bruit de gradient qui se répète tous les `period` ; environ -1 à 1.
			float32 GradientNoise(float32 x, float32 y, float32 z, uint32 period, uint32 seed) {
				const uint32 xi = static_cast<uint32>(x);
				const uint32 yi = static_cast<uint32>(y);
				const uint32 zi = static_cast<uint32>(z);
				const float32 fx = x - static_cast<float32>(xi);
				const float32 fy = y - static_cast<float32>(yi);
				const float32 fz = z - static_cast<float32>(zi);
				float32 corner[8];
				for (uint32 c = 0; c < 8u; ++c) {
					const uint32 dx = c & 1u;
					const uint32 dy = (c >> 1u) & 1u;
					const uint32 dz = (c >> 2u) & 1u;
					const uint32 h = HashCell((xi + dx) % period, (yi + dy) % period, (zi + dz) % period, seed);
					corner[c] = EdgeGradient(h, fx - static_cast<float32>(dx), fy - static_cast<float32>(dy),
											 fz - static_cast<float32>(dz));
				}
				const float32 u = Fade(fx);
				const float32 v = Fade(fy);
				const float32 w = Fade(fz);
				const float32 low = Mix(Mix(corner[0], corner[1], u), Mix(corner[2], corner[3], u), v);
				const float32 high = Mix(Mix(corner[4], corner[5], u), Mix(corner[6], corner[7], u), v);
				return Mix(low, high, w);
			}

			/// Les points d'une grille de cellules répétable, tirés une fois : la recherche du plus proche ne hache
			/// plus.
			struct CellPoints {
					uint32 period = 1;
					NkVector<float32> xyz;

					void Build(uint32 cells, uint32 seed) {
						period = cells;
						xyz.Resize(cells * cells * cells * 3u);
						uint32 at = 0;
						for (uint32 z = 0; z < cells; ++z)
							for (uint32 y = 0; y < cells; ++y)
								for (uint32 x = 0; x < cells; ++x) {
									const uint32 h = HashCell(x, y, z, seed);
									xyz[at++] = Unit(h);
									xyz[at++] = Unit(h * 0x9E3779B1u >> 8u);
									xyz[at++] = Unit(h * 0xC2B2AE3Du >> 12u);
								}
					}

					/// 1 au centre d'une cellule, 0 loin de tout point : des boules, pas des veines.
					float32 Puff(float32 x, float32 y, float32 z) const {
						const int32 xi = static_cast<int32>(x);
						const int32 yi = static_cast<int32>(y);
						const int32 zi = static_cast<int32>(z);
						const int32 n = static_cast<int32>(period);
						float32 best = 4.f;
						for (int32 dz = -1; dz <= 1; ++dz)
							for (int32 dy = -1; dy <= 1; ++dy)
								for (int32 dx = -1; dx <= 1; ++dx) {
									const int32 cx = xi + dx;
									const int32 cy = yi + dy;
									const int32 cz = zi + dz;
									const uint32 at = static_cast<uint32>(((cz + n) % n) * n * n + ((cy + n) % n) * n +
																		  ((cx + n) % n)) *
													  3u;
									const float32 ex = static_cast<float32>(cx) + xyz[at] - x;
									const float32 ey = static_cast<float32>(cy) + xyz[at + 1u] - y;
									const float32 ez = static_cast<float32>(cz) + xyz[at + 2u] - z;
									const float32 d2 = ex * ex + ey * ey + ez * ez;
									best = d2 < best ? d2 : best;
								}
						return Clamp01(1.f - math::NkSqrt(best));
					}
			};

			/// Remplace chaque valeur par son rang dans [0, 1] : la répartition devient uniforme.
			void Equalize(NkVector<float32> &values) {
				const uint32 kBins = 4096u;
				float32 lo = 1e30f;
				float32 hi = -1e30f;
				for (uint32 i = 0; i < values.Size(); ++i) {
					lo = values[i] < lo ? values[i] : lo;
					hi = values[i] > hi ? values[i] : hi;
				}
				const float32 scale = static_cast<float32>(kBins - 1u) / (hi > lo ? hi - lo : 1.f);
				NkVector<uint32> count;
				count.Resize(kBins + 1u);
				for (uint32 b = 0; b <= kBins; ++b)
					count[b] = 0u;
				for (uint32 i = 0; i < values.Size(); ++i)
					count[static_cast<uint32>((values[i] - lo) * scale) + 1u]++;
				for (uint32 b = 1; b <= kBins; ++b)
					count[b] += count[b - 1u];
				const float32 total = static_cast<float32>(values.Size());
				for (uint32 i = 0; i < values.Size(); ++i) {
					const float32 p = (values[i] - lo) * scale;
					const uint32 b = static_cast<uint32>(p);
					const float32 r0 = static_cast<float32>(count[b]);
					const float32 r1 = static_cast<float32>(count[b + 1u]);
					values[i] = Mix(r0, r1, p - static_cast<float32>(b)) / total;
				}
			}

			uint8 ToByte(float32 v) {
				return static_cast<uint8>(Clamp01(v) * 255.f + 0.5f);
			}

			/// Place le niveau 0 puis calcule les niveaux réduits par moyenne de huit texels.
			void BuildLevels(uint32 size, const NkVector<float32> &red, const NkVector<float32> &green,
							 NkCloudNoiseVolume &output) {
				output.size = size;
				output.levels = 1u;
				output.offset.Clear();
				uint32 bytes = 0;
				for (uint32 s = size;; s >>= 1u) {
					output.offset.PushBack(bytes);
					bytes += s * s * s * 4u;
					if (s == 1u)
						break;
					output.levels++;
				}
				output.texels.Resize(bytes);
				for (uint32 i = 0; i < size * size * size; ++i) {
					output.texels[i * 4u] = ToByte(red[i]);
					output.texels[i * 4u + 1u] = ToByte(green[i]);
					output.texels[i * 4u + 2u] = 0u;
					output.texels[i * 4u + 3u] = 255u;
				}
				uint32 s = size;
				for (uint32 level = 1; level < output.levels; ++level) {
					const uint8 *src = output.texels.Data() + output.offset[level - 1u];
					uint8 *dst = output.texels.Data() + output.offset[level];
					const uint32 half = s >> 1u;
					for (uint32 z = 0; z < half; ++z)
						for (uint32 y = 0; y < half; ++y)
							for (uint32 x = 0; x < half; ++x)
								for (uint32 c = 0; c < 4u; ++c) {
									uint32 sum = 4u;
									for (uint32 k = 0; k < 8u; ++k) {
										const uint32 sx = x * 2u + (k & 1u);
										const uint32 sy = y * 2u + ((k >> 1u) & 1u);
										const uint32 sz = z * 2u + (k >> 2u);
										sum += src[((sz * s + sy) * s + sx) * 4u + c];
									}
									dst[((z * half + y) * half + x) * 4u + c] = static_cast<uint8>(sum >> 3u);
								}
					s = half;
				}
			}

		} // namespace

		void NkCloudBakeShape(uint32 size, NkCloudNoiseVolume &output) {
			NkVector<float32> shape;
			NkVector<float32> cells;
			shape.Resize(size * size * size);
			cells.Resize(size * size * size);
			CellPoints puff[4];
			puff[0].Build(5u, 11u);
			puff[1].Build(10u, 23u);
			puff[2].Build(20u, 37u);
			puff[3].Build(40u, 51u);
			threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
			pool.ParallelFor(
				size,
				[&](nk_size zi) {
					const uint32 z = static_cast<uint32>(zi);
					const float32 inv = 1.f / static_cast<float32>(size);
					const float32 w = (static_cast<float32>(z) + 0.5f) * inv;
					for (uint32 y = 0; y < size; ++y) {
						const float32 v = (static_cast<float32>(y) + 0.5f) * inv;
						for (uint32 x = 0; x < size; ++x) {
							const float32 u = (static_cast<float32>(x) + 0.5f) * inv;
							float32 soft = 0.f;
							float32 gain = 0.5f;
							uint32 period = 4u;
							for (uint32 o = 0; o < 4u; ++o) {
								const float32 p = static_cast<float32>(period);
								soft += gain * GradientNoise(u * p, v * p, w * p, period, 5u + o);
								gain *= 0.5f;
								period *= 2u;
							}
							float32 octave[4];
							for (uint32 o = 0; o < 4u; ++o) {
								const float32 p = static_cast<float32>(puff[o].period);
								octave[o] = puff[o].Puff(u * p, v * p, w * p);
							}
							// Les boules portent la silhouette en chou-fleur, le gradient les relie en masses.
							const float32 mass = Clamp01(0.5f + soft * 0.9f);
							const float32 balls = octave[0] * 0.60f + octave[1] * 0.27f + octave[2] * 0.13f;
							const uint32 at = (z * size + y) * size + x;
							shape[at] = mass * 0.62f + balls * 0.62f;
							cells[at] = octave[1] * 0.55f + octave[2] * 0.30f + octave[3] * 0.15f;
						}
					}
				},
				/*grainSize=*/2);
			pool.Join();
			Equalize(shape);
			BuildLevels(size, shape, cells, output);
		}

		void NkCloudBakeDetail(uint32 size, NkCloudNoiseVolume &output) {
			NkVector<float32> detail;
			detail.Resize(size * size * size);
			CellPoints puff[3];
			puff[0].Build(4u, 71u);
			puff[1].Build(8u, 83u);
			puff[2].Build(16u, 97u);
			threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
			pool.ParallelFor(
				size,
				[&](nk_size zi) {
					const uint32 z = static_cast<uint32>(zi);
					const float32 inv = 1.f / static_cast<float32>(size);
					for (uint32 y = 0; y < size; ++y)
						for (uint32 x = 0; x < size; ++x) {
							float32 sum = 0.f;
							const float32 gain[3] = {0.55f, 0.30f, 0.15f};
							for (uint32 o = 0; o < 3u; ++o) {
								const float32 p = static_cast<float32>(puff[o].period) * inv;
								sum += gain[o] * puff[o].Puff((static_cast<float32>(x) + 0.5f) * p,
															  (static_cast<float32>(y) + 0.5f) * p,
															  (static_cast<float32>(z) + 0.5f) * p);
							}
							detail[(z * size + y) * size + x] = sum;
						}
				},
				/*grainSize=*/2);
			pool.Join();
			Equalize(detail);
			BuildLevels(size, detail, detail, output);
		}

		void NkCloudBakeWeather(uint32 size, NkVector<uint8> &rgba) {
			NkVector<float32> presence;
			NkVector<float32> height;
			presence.Resize(size * size);
			height.Resize(size * size);
			CellPoints puff;
			puff.Build(18u, 131u);
			for (uint32 y = 0; y < size; ++y)
				for (uint32 x = 0; x < size; ++x) {
					const float32 u = (static_cast<float32>(x) + 0.5f) / static_cast<float32>(size);
					const float32 v = (static_cast<float32>(y) + 0.5f) / static_cast<float32>(size);
					float32 sum = 0.f;
					float32 gain = 0.5f;
					uint32 period = 7u;
					for (uint32 o = 0; o < 4u; ++o) {
						const float32 p = static_cast<float32>(period);
						sum += gain * GradientNoise(u * p, v * p, 0.37f, period, 151u + o);
						gain *= 0.55f;
						period *= 2u;
					}
					const float32 cells = puff.Puff(u * 18.f, v * 18.f, 0.5f);
					presence[y * size + x] = sum + cells * 0.45f;
					height[y * size + x] = 0.5f + 0.8f * GradientNoise(u * 9.f, v * 9.f, 0.61f, 9u, 173u);
				}
			Equalize(presence);
			rgba.Resize(size * size * 4u);
			for (uint32 i = 0; i < size * size; ++i) {
				rgba[i * 4u] = ToByte(presence[i]);
				rgba[i * 4u + 1u] = ToByte(height[i]);
				rgba[i * 4u + 2u] = 0u;
				rgba[i * 4u + 3u] = 255u;
			}
		}

	} // namespace renderer
} // namespace nkentseu
