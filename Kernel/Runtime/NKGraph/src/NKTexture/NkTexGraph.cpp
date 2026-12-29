// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexGraph.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LE CALCUL du graphe de texture (voir NkTexGraph.h). Les bruits sont ceux de
// NkMatieresProcedurales.cpp (meme hachage, memes formules) : une matiere refaite en
// graphe retrouve la matiere d'origine. Aucune bibliotheque standard.

#include "NKTexture/NkTexGraph.h"
#include "NKTexture/NkTexInternal.h"
#include "NKTexture/NkTexSettings.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"
#include "NKThreading/NkThreadPool.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeId;

		namespace {
			thread_local const float32 *tWeight = nullptr;
		} // namespace

		namespace texcompute {
			bool gNotPeriodic = false;

			const float32 *CurrentWeights() {
				return tWeight;
			}

			void SetWeights(const float32 *p) {
				tWeight = p;
			}

			bool Equals(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}
		} // namespace texcompute

		using namespace texcompute;

		namespace {
			void Normal(const View &e, uint32 k, float32 reliefMm, float32 tileM, NkTexImage &o) {
				const int32 t = e.size;
				const float32 pixelM = tileM / (float32)t, heightM = 0.001f * reliefMm;
				ForEachPixel(o, t, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					// differences centrees, repliees : la normale se raccorde comme la hauteur
					const float32 dx =
						(e.Gray(k, (x + 1) % t, y) - e.Gray(k, (x + t - 1) % t, y)) * heightM / (2.f * pixelM);
					const float32 dy =
						(e.Gray(k, x, (y + 1) % t) - e.Gray(k, x, (y + t - 1) % t)) * heightM / (2.f * pixelM);
					const float32 l = math::NkSqrt(dx * dx + dy * dy + 1.f);
					p[0] = -dx / l * 0.5f + 0.5f;
					p[1] = -dy / l * 0.5f + 0.5f;
					p[2] = 1.f / l * 0.5f + 0.5f;
				});
			}

			void Blur(const View &e, NkTexImage &o) {
				const int32 t = e.size, c = e.Channels(0);
				const float32 sigma = e.r[0] * (float32)t;
				int32 R = (int32)(3.f * sigma + 0.999f);
				if (R > t / 2)
					R = t / 2;
				NkVector<float32> weight;
				weight.Resize((usize)(R + 1));
				float32 sum = 0.f;
				for (int32 i = 0; i <= R; ++i) {
					weight[(usize)i] = (sigma > 0.f) ? math::NkExp(-(float32)(i * i) / (2.f * sigma * sigma)) : 1.f;
					sum += (i ? 2.f : 1.f) * weight[(usize)i];
				}
				NkTexImage tmp;
				{
					const WithoutMask all;
					ForEachPixel(tmp, t, c, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 k = 0; k < c; ++k) {
							float32 s = weight[0] * e.Channel(0, x, y, k);
							for (int32 i = 1; i <= R; ++i)
								s += weight[(usize)i] *
									 (e.Channel(0, (x + i) % t, y, k) + e.Channel(0, (x + t - i) % t, y, k));
							p[k] = s / sum;
						}
					});
				}
				ForEachPixel(o, t, c, [&](int32 x, int32 y, float32, float32, float32 *p) {
					for (int32 k = 0; k < c; ++k) {
						float32 s = weight[0] * tmp.Channel(x, y, k);
						for (int32 i = 1; i <= R; ++i)
							s += weight[(usize)i] *
								 (tmp.Channel(x, (y + i) % t, k) + tmp.Channel(x, (y + t - i) % t, k));
						p[k] = s / sum;
					}
				});
			}

			float32 ProfileShape(const View &e, float32 x, float32 y) {
				// (x, y) centres, dans -1..1 a la taille de la forme ; rend 1 au centre, 0 au bord.
				const float32 a = e.r[4] * kPi / 180.f, ca = math::NkCos(a), sa = math::NkSin(a);
				const float32 rx = x * ca + y * sa, ry = -x * sa + y * ca;
				const float32 ax = rx < 0.f ? -rx : rx, ay = ry < 0.f ? -ry : ry;
				const float32 d = math::NkSqrt(rx * rx + ry * ry);
				switch ((int32)e.r[0]) {
					case 1:
						return 1.f - (ax > ay ? ax : ay);
					case 2:
					case 3: {
						const float32 step = 2.f * kPi / e.r[2];
						float32 ang = math::NkAtan2(rx, -ry);						// 0 vers le haut
						ang = ang - step * math::NkFloor(ang / step) - 0.5f * step; // -pas/2..pas/2
						if ((int32)e.r[0] == 2)
							return 1.f - d * math::NkCos(ang) / math::NkCos(0.5f * step);
						// l'etoile : le rayon du bord passe de 1 (pointe) a 1 - creux (entre deux)
						const float32 k = (ang < 0.f ? -ang : ang) / (0.5f * step); // 1 a la pointe
						const float32 edge = (1.f - e.r[3]) + e.r[3] * k;
						return edge > 0.0001f ? 1.f - d / edge : 1.f - d * 10000.f;
					}
					case 4:
						return 1.f - (ax + ay);
					case 5: {
						const float32 m = 0.5f * (1.f + e.r[3]), half = 0.5f * (1.f - e.r[3]);
						const float32 q = d - m;
						return half > 0.f ? 1.f - (q < 0.f ? -q : q) / half : -1.f;
					}
					case 6: { // feuille : un fuseau pointu, sa nervure en creux (« creux » : la minceur)
						const float32 w = (1.f - 0.9f * e.r[3]) * (1.f - ry * ry);
						if (w <= 0.001f)
							return -1.f;
						const float32 f = 1.f - ax / w;
						const float32 vein = ax < 0.04f ? 0.35f * (1.f - ax / 0.04f) : 0.f;
						return f > 0.f ? math::NkSqrt(f) * (1.f - vein) : f;
					}
					case 7: { // brin : une lame d'herbe, large au pied (en bas), fine a la pointe, un peu courbe
						const float32 top = 0.5f * (1.f - ry), w = 0.45f * (1.f - 0.9f * e.r[3]) * (1.f - top);
						const float32 x2 = rx - 0.35f * top * top;
						if (top < 0.f || top > 1.f || w <= 0.001f)
							return -1.f;
						return (1.f - (x2 < 0.f ? -x2 : x2) / w) * (0.35f + 0.65f * top);
					}
					default:
						return 1.f - d;
				}
			}

			void Tint(const float32 in[3], float32 rot, float32 sat, float32 light, float32 *p) {
				float32 mx = in[0], mn = in[0];
				for (int32 i = 1; i < 3; ++i) {
					mx = in[i] > mx ? in[i] : mx;
					mn = in[i] < mn ? in[i] : mn;
				}
				const float32 d = mx - mn;
				float32 h = 0.f;
				if (d > 0.f) {
					if (mx == in[0])
						h = (in[1] - in[2]) / d;
					else if (mx == in[1])
						h = 2.f + (in[2] - in[0]) / d;
					else
						h = 4.f + (in[0] - in[1]) / d;
				}
				h = 6.f * Frac((h + rot / 60.f) / 6.f);
				const float32 s = Clamp(mx > 0.f ? d / mx * sat : 0.f, 0.f, 1.f), v = Clamp(mx * light, 0.f, 1.f);
				const int32 i = (int32)h % 6;
				const float32 f = h - (float32)(int32)h;
				const float32 a = v * (1.f - s), b = v * (1.f - s * f), c = v * (1.f - s * (1.f - f));
				const float32 T[6][3] = {{v, c, a}, {b, v, a}, {a, v, c}, {a, b, v}, {c, a, v}, {v, a, b}};
				for (int32 k = 0; k < 3; ++k)
					p[k] = T[i][k];
			}

			inline float32 Melt(int32 mode, float32 f, float32 d) {
				switch (mode) {
					case 1:
						return f * d;
					case 2:
						return 1.f - (1.f - f) * (1.f - d);
					case 3:
						return Clamp(f + d, 0.f, 1.f);
					case 4:
						return Clamp(f - d, 0.f, 1.f);
					case 5:
						return f < 0.5f ? 2.f * f * d : 1.f - 2.f * (1.f - f) * (1.f - d);
					case 6:
						return f > d ? f : d;
					case 7:
						return f < d ? f : d;
					case 8:
						return f > d ? f - d : d - f;
					case 9:
						return f + (2.f * d - 1.f) *
									   (d < 0.5f ? f - f * f : math::NkSqrt(f < 0.f ? 0.f : f) - f); // lumiere douce
					default:
						return d;
				}
			}

			/// Calcule un noeud. false : type sans calcul, ou echec (image illisible).
			bool Execute(const View &e, float32 tileM, NkTexImage *o, NkString &err) {
				const int32 T = e.size;
				const char *c = e.nat->key;
				if (e.nat->calc) // les familles (NkTex*Nodes.cpp) : le noeud porte son calcul
					return e.nat->calc(e, tileM, o, err);
				if (Equals(c, "uniforme")) {
					float32 q[3] = {0.f, 0.f, 0.f};
					NkTexReadColor(e.t[0], q);
					ForEachPixel(o[0], T, 3, [&](int32, int32, float32, float32, float32 *p) {
						p[0] = q[0];
						p[1] = q[1];
						p[2] = q[2];
					});
				} else if (Equals(c, "valeur")) {
					ForEachPixel(o[0], T, 1, [&](int32, int32, float32, float32, float32 *p) {
						// Remplit l'image avec la première composante de l'entrée.
						p[0] = e.r[0];
					});
				} else if (Equals(c, "image")) {
					NkImage im;
					if (!e.t[0][0] || !im.Load(e.t[0], 4) || !im.IsValid()) {
						err = NkString("image illisible : « ");
						err.Append(e.t[0]);
						err.Append(" »");
						return false;
					}
					NkTexImage src;
					src.Create(im.Width(), im.Height(), 3);
					for (int32 y = 0; y < src.h; ++y)
						for (int32 x = 0; x < src.w; ++x)
							for (int32 k = 0; k < 3; ++k)
								src.px[(usize)(y * src.w + x) * 3u + (usize)k] = NkTexFromSRGB(
									(float32)im.RowPtr(y)[(usize)x * (usize)im.BytesPP() + (usize)k] / 255.f);
					View s = e;
					s.in[0] = &src;
					// une moyenne par pixel d'arrivee : une photo de 4000 px ne scintille pas a 256
					const int32 m = src.w > T ? (src.w / T < 8 ? src.w / T : 8) : 1;
					ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 k = 0; k < 3; ++k) {
							float32 a = 0.f;
							for (int32 j = 0; j < m * m; ++j)
								a += s.Read(0, ((float32)x + ((float32)(j % m) + 0.5f) / (float32)m) / (float32)T,
											((float32)y + ((float32)(j / m) + 0.5f) / (float32)m) / (float32)T, k);
							p[k] = a / (float32)(m * m);
						}
					});
				} else if (Equals(c, "bruit")) {
					ForEachPixel(o[0], T, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
						p[0] = Fbm(u, v, (int32)e.r[0], (int32)e.r[1], (int32)e.r[2], e.Seed(3));
					});
				} else if (Equals(c, "cellules")) {
					const int32 X = (int32)e.r[0], Y = (int32)e.r[1];
					const uint32 g = e.Seed(3);
					const float32 of = e.r[2], base = 0.5f - 0.5f * of;
					o[1].Create(T, T, 1);
					o[2].Create(T, T, 1);
					ForEachPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 x = u * (float32)X, y = v * (float32)Y;
						const int32 cx = Floor(x), cy = Floor(y);
						float32 f1 = 1e9f, f2 = 1e9f;
						int32 ix = 0, iy = 0;
						for (int32 j = -1; j <= 1; ++j)
							for (int32 i = -1; i <= 1; ++i) {
								const int32 wx = Mod(cx + i, X), wy = Mod(cy + j, Y);
								const float32 dx = (float32)(cx + i) + base + of * Random(wx, wy, g) - x;
								const float32 dy = (float32)(cy + j) + base + of * Random(wx, wy, g + 7u) - y;
								const float32 d = math::NkSqrt(dx * dx + dy * dy);
								if (d < f1) {
									f2 = f1;
									f1 = d;
									ix = wx;
									iy = wy;
								} else if (d < f2)
									f2 = d;
							}
						p[0] = Clamp(f1, 0.f, 1.f);
						o[1].px[(usize)(py * T + px)] = Clamp(f2 - f1, 0.f, 1.f);
						o[2].px[(usize)(py * T + px)] = Random(ix, iy, g + 6u);
					});
				} else if (Equals(c, "briques")) {
					const bool upright = (int32)e.r[7] == 1;
					const int32 C = (int32)(upright ? e.r[1] : e.r[0]), Rg = (int32)(upright ? e.r[0] : e.r[1]);
					const uint32 g = e.Seed(6);
					o[1].Create(T, T, 1);
					o[2].Create(T, T, 1);
					ForEachPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 a = upright ? v : u, b = upright ? u : v; // a : le long, b : en travers
						const float32 fb = b * (float32)Rg;
						const int32 ib = Floor(fb);
						const float32 dec = ((ib & 1) ? e.r[2] : 0.f) + e.r[3] * Random(Mod(ib, Rg), 0, g + 22u);
						const float32 fa = a * (float32)C + dec;
						const int32 ia = Floor(fa);
						const float32 ca = fa - (float32)ia, cb = fb - (float32)ib;
						const float32 da = (ca < 1.f - ca ? ca : 1.f - ca) / (float32)C,
									  db = (cb < 1.f - cb ? cb : 1.f - cb) / (float32)Rg;
						const float32 edge = da < db ? da : db;
						p[0] = e.r[4] > 0.f ? SmoothStep(0.5f * e.r[4], 0.5f * e.r[4] + e.r[5], edge)
											: 1.f; // joint=0 : plus de joint, plus de trait
						o[1].px[(usize)(py * T + px)] = Random(Mod(ia, C), Mod(ib, Rg), g);
						o[2].px[(usize)(py * T + px)] = Clamp(2.f * edge * (float32)(C > Rg ? C : Rg), 0.f, 1.f);
					});
				} else if (Equals(c, "damier")) {
					ForEachPixel(o[0], T, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
						p[0] = (float32)((Floor(u * e.r[0]) + Floor(v * e.r[1])) & 1);
					});
				} else if (Equals(c, "onde")) {
					const int32 pr = (int32)e.r[4];
					ForEachPixel(o[0], T, 1, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
						const float32 t = u * e.r[0] + v * e.r[1] + e.r[3] + e.r[2] * e.Gray(0, x, y);
						const float32 f = Frac(t);
						p[0] = pr == 1	 ? (f < 0.5f ? 2.f * f : 2.f - 2.f * f)
							   : pr == 2 ? f
							   : pr == 3 ? (f < 0.5f ? 1.f : 0.f)
										 : 0.5f + 0.5f * math::NkSin(2.f * kPi * f);
					});
				} else if (Equals(c, "degrade")) {
					const int32 fo = (int32)e.r[0];
					ForEachPixel(o[0], T, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
						const float32 mu = 1.f - (u < 0.5f ? 1.f - 2.f * u : 2.f * u - 1.f),
									  mv = 1.f - (v < 0.5f ? 1.f - 2.f * v : 2.f * v - 1.f);
						const float32 dx = 2.f * u - 1.f, dy = 2.f * v - 1.f;
						p[0] = fo == 0	 ? mu
							   : fo == 1 ? mv
							   : fo == 2 ? u
							   : fo == 3 ? v
										 : Clamp(1.f - math::NkSqrt(dx * dx + dy * dy), 0.f, 1.f);
					});
				} else if (Equals(c, "forme")) {
					o[1].Create(T, T, 1);
					ForEachPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 f = ProfileShape(e, (2.f * u - 1.f) / e.r[1], (2.f * v - 1.f) / e.r[1]);
						p[0] = SmoothStep(0.f, e.r[5], f);
						o[1].px[(usize)(py * T + px)] = Clamp(f, 0.f, 1.f);
					});
				} else if (Equals(c, "tissage")) {
					const int32 X = (int32)e.r[0], Y = (int32)e.r[1], arm = (int32)e.r[2];
					const uint32 g = e.Seed(4);
					const float32 irr = e.r[3];
					o[1].Create(T, T, 1);
					o[2].Create(T, T, 1);
					ForEachPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 x = u * (float32)X, y = v * (float32)Y;
						const int32 ix = Floor(x), iy = Floor(y), mx = Mod(ix, X), my = Mod(iy, Y);
						const float32 fx = x - (float32)ix, fy = y - (float32)iy;
						const bool isWarp = arm == 1   ? ((mx + my) & 3) < 2
											: arm == 2 ? (((mx >> 1) + (my >> 1)) & 1) == 0
													   : ((mx + my) & 1) == 0;
						const float32 eC = 1.f - 0.5f * irr + irr * ValueNoise((float32)mx / (float32)X, v, X, 6, g);
						const float32 eT =
							1.f - 0.5f * irr + irr * ValueNoise(u, (float32)my / (float32)Y, 6, Y, g + 2u);
						const float32 sC =
							math::NkSin(kPi * Clamp(0.5f + (fx - 0.5f) / Clamp(eC, 0.5f, 1.2f), 0.f, 1.f));
						const float32 sT =
							math::NkSin(kPi * Clamp(0.5f + (fy - 0.5f) / Clamp(eT, 0.5f, 1.2f), 0.f, 1.f));
						const float32 bombe = math::NkSin(kPi * (isWarp ? fy : fx));
						const float32 hC = math::NkSqrt(Clamp(sC, 0.f, 1.f)) * (isWarp ? 0.7f + 0.3f * bombe : 0.45f);
						const float32 hT = math::NkSqrt(Clamp(sT, 0.f, 1.f)) * (isWarp ? 0.45f : 0.7f + 0.3f * bombe);
						p[0] = hC >= hT ? hC : hT;
						o[1].px[(usize)(py * T + px)] = hC >= hT ? Random(mx, 0, g + 6u) : Random(0, my, g + 8u);
						o[2].px[(usize)(py * T + px)] = hC >= hT ? 1.f : 0.f;
					});
				} else if (Equals(c, "repartition")) {
					const int32 X = (int32)e.r[0], Y = (int32)e.r[1];
					const uint32 g = e.Seed(7);
					// la portee d'un motif, en cases : diagonale du plus grand, plus le desordre
					const int32 Rp = (int32)(0.7072f * e.r[2] * (1.f + e.r[3]) + 0.5f * e.r[5] + 0.5f) + 1;
					o[1].Create(T, T, 1);
					const bool random = (int32)e.r[8] == 1; // empiles : le motif du dessus cache les autres
					ForEachPixel(o[0], T, 1, [&](int32 px, int32 py, float32 u, float32 v, float32 *p) {
						const float32 x = u * (float32)X, y = v * (float32)Y;
						const int32 cx = Floor(x), cy = Floor(y);
						float32 isTop = 0.f, id = 0.f, rank = -1.f;
						for (int32 j = -Rp; j <= Rp; ++j)
							for (int32 i = -Rp; i <= Rp; ++i) {
								const int32 wx = Mod(cx + i, X), wy = Mod(cy + j, Y);
								const float32 gx = (float32)(cx + i) + 0.5f + e.r[5] * (Random(wx, wy, g) - 0.5f);
								const float32 gy = (float32)(cy + j) + 0.5f + e.r[5] * (Random(wx, wy, g + 1u) - 0.5f);
								const float32 ech = e.r[2] * (1.f + e.r[3] * (2.f * Random(wx, wy, g + 2u) - 1.f));
								const float32 dx = x - gx, dy = y - gy;
								if (ech <= 0.001f || dx * dx + dy * dy > 0.5001f * ech * ech)
									continue;
								if (Random(wx, wy, g + 3u) >= e.r[6] * e.Read(1, gx / (float32)X, gy / (float32)Y, 0))
									continue;
								const float32 a = e.r[4] * (2.f * Random(wx, wy, g + 4u) - 1.f) * kPi / 180.f;
								const float32 ca = math::NkCos(a), sa = math::NkSin(a);
								const float32 lu = (dx * ca + dy * sa) / ech + 0.5f,
											  lv = (-dx * sa + dy * ca) / ech + 0.5f;
								if (lu < 0.f || lu > 1.f || lv < 0.f || lv > 1.f)
									continue;
								const float32 m = e.Read(0, lu, lv, 0);
								if (random) {
									const float32 r = Random(wx, wy, g + 6u);
									if (m > 0.01f && r > rank) {
										rank = r;
										isTop = m;
										id = Random(wx, wy, g + 5u);
									}
								} else if (m > isTop) {
									isTop = m;
									id = Random(wx, wy, g + 5u);
								}
							}
						p[0] = isTop;
						o[1].px[(usize)(py * T + px)] = id;
					});
				} else if (Equals(c, "niveaux")) {
					const float32 extent = e.r[1] - e.r[0], inv = 1.f / e.r[2];
					ForEachPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						float32 t = extent != 0.f ? Clamp((e.Gray(0, x, y) - e.r[0]) / extent, 0.f, 1.f)
												  : (e.Gray(0, x, y) < e.r[0] ? 0.f : 1.f);
						if (inv != 1.f && t > 0.f)
							t = math::NkPow(t, inv);
						p[0] = Blend(e.r[3], e.r[4], t);
					});
				} else if (Equals(c, "seuil")) {
					ForEachPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						p[0] = SmoothStep(e.r[0], e.r[1], e.Gray(0, x, y));
					});
				} else if (Equals(c, "rampe")) {
					NkVector<NkTexRampStop> ar;
					if (!NkTexReadRamp(e.t[0], ar, &err))
						return false;
					const int32 li = (int32)e.r[1], n = (int32)ar.Size();
					ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 t = e.Gray(0, x, y);
						int32 k = 0;
						while (k + 1 < n && t >= ar[(usize)(k + 1)].t)
							++k;
						const NkTexRampStop &a = ar[(usize)k], &b = ar[(usize)(k + 1 < n ? k + 1 : k)];
						float32 f = b.t > a.t ? Clamp((t - a.t) / (b.t - a.t), 0.f, 1.f) : 0.f;
						f = li == 1 ? f * f * (3.f - 2.f * f) : (li == 2 ? 0.f : f);
						for (int32 q = 0; q < 3; ++q)
							p[q] = Blend(a.c[q], b.c[q], f);
					});
				} else if (Equals(c, "teinte")) {
					ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 q[3] = {e.Channel(0, x, y, 0), e.Channel(0, x, y, 1), e.Channel(0, x, y, 2)};
						Tint(q, e.r[0], e.r[1], e.r[2], p);
					});
				} else if (Equals(c, "flou")) {
					Blur(e, o[0]);
				} else if (Equals(c, "deformation")) {
					const int32 n = e.Channels(0);
					const float32 a = e.r[2] * kPi / 180.f, ca = math::NkCos(a), sa = math::NkSin(a);
					const bool slope = (int32)e.r[1] == 1;
					ForEachPixel(o[0], T, n, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
						float32 du, dv;
						if (slope) { // la pente du champ, par seizieme de tuile
							du = e.r[0] * (e.Gray(1, (x + 1) % T, y) - e.Gray(1, (x + T - 1) % T, y)) * (float32)T /
								 32.f;
							dv = e.r[0] * (e.Gray(1, x, (y + 1) % T) - e.Gray(1, x, (y + T - 1) % T)) * (float32)T /
								 32.f;
						} else {
							const float32 k = e.r[0] * (2.f * e.Gray(1, x, y) - 1.f);
							du = k * ca;
							dv = k * sa;
						}
						for (int32 q = 0; q < n; ++q)
							p[q] = e.Read(0, u + du, v + dv, q);
					});
				} else if (Equals(c, "transformer")) {
					const int32 n = e.Channels(0), rep = (int32)e.r[0], quarter = (int32)e.r[3], mir = (int32)e.r[4],
								repY = e.r[5] > 0.f ? (int32)e.r[5] : rep, more = rep > repY ? rep : repY,
								m = more < 4 ? more : 4;
					auto Book =
						[&](float32 u) { // « livre » : une repetition sur deux est le miroir de sa voisine (un placage)
							const float32 w = (u - e.r[1]) * (float32)rep;
							const float32 f = math::NkFloor(w);
							return mir == 3 && ((int32)f & 1) ? 2.f * f + 1.f - w : w;
						};
					ForEachPixel(o[0], T, n, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 q = 0; q < n; ++q)
							p[q] = 0.f;
						for (int32 j = 0; j < m * m; ++j) {
							float32 u = ((float32)x + ((float32)(j % m) + 0.5f) / (float32)m) / (float32)T;
							float32 v = ((float32)y + ((float32)(j / m) + 0.5f) / (float32)m) / (float32)T;
							if (mir == 1)
								u = 1.f - u;
							else if (mir == 2)
								v = 1.f - v;
							for (int32 k = 0; k < quarter; ++k) { // un quart de tour, sens horaire a l'ecran
								const float32 w = u;
								u = v;
								v = 1.f - w;
							}
							for (int32 q = 0; q < n; ++q)
								p[q] += e.Read(0, Book(u), (v - e.r[2]) * (float32)repY, q) / (float32)(m * m);
						}
					});
				} else if (Equals(c, "mosaique")) { // la moyenne de 3 x 3 points de la case
					const int32 n = e.Channels(0);
					ForEachPixel(o[0], T, n, [&](int32, int32, float32 u, float32 v, float32 *p) {
						const float32 cx = math::NkFloor(u * e.r[0]), cy = math::NkFloor(v * e.r[1]);
						for (int32 q = 0; q < n; ++q) {
							p[q] = 0.f;
							for (int32 k = 0; k < 9; ++k)
								p[q] += e.Read(0, (cx + ((float32)(k % 3) + 1.f) * 0.25f) / e.r[0],
											   (cy + ((float32)(k / 3) + 1.f) * 0.25f) / e.r[1], q) /
										9.f;
						}
					});
				} else if (Equals(c, "inverser")) {
					const int32 n = e.Channels(0);
					ForEachPixel(o[0], T, n, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 q = 0; q < n; ++q)
							p[q] = 1.f - e.Channel(0, x, y, q);
					});
				} else if (Equals(c, "separer")) {
					for (int32 k = 0; k < 3; ++k)
						ForEachPixel(o[k], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
							p[0] = e.Channel(0, x, y, k);
						});
				} else if (Equals(c, "combiner")) {
					ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (uint32 k = 0; k < 3; ++k)
							p[k] = Clamp(e.Gray(k, x, y), 0.f, 1.f);
					});
				} else if (Equals(c, "normale")) {
					Normal(e, 0, e.r[0], tileM, o[0]);
				} else if (Equals(c, "melange")) {
					const int32 a = e.Channels(0), b = e.Channels(1), n = a > b ? a : b, mode = (int32)e.r[0];
					// le calque : cache, coupe sur cette carte, attenue, et son dossier (1 partout hors d'une pile)
					const float32 force = e.r[2] > 0.f || e.r[3] > 0.f || e.r[7] > 0.f ? 0.f : e.r[1] * e.r[4] * e.r[8];
					ForEachPixel(o[0], T, n, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 k = force * Clamp(e.Gray(2, x, y), 0.f, 1.f);
						for (int32 q = 0; q < n; ++q) {
							const float32 f = e.Channel(0, x, y, q);
							p[q] = Blend(f, Melt(mode, f, e.Channel(1, x, y, q)), k);
						}
					});
				} else if (Equals(c, "math")) {
					const int32 op = (int32)e.r[0];
					const bool clamp = (int32)e.r[1] == 0;
					ForEachPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 a = e.Gray(0, x, y), b = e.Gray(1, x, y);
						float32 q = 0.f;
						switch (op) {
							case 1:
								q = a + b;
								break;
							case 2:
								q = a - b;
								break;
							case 3:
								q = b != 0.f ? a / b : 0.f;
								break;
							case 4:
								q = a < b ? a : b;
								break;
							case 5:
								q = a > b ? a : b;
								break;
							case 6:
								q = a > 0.f ? math::NkPow(a, b) : 0.f;
								break;
							case 7:
								q = a > b ? a - b : b - a;
								break;
							case 8:
								q = 0.5f * (a + b);
								break;
							default:
								q = a * b;
								break;
						}
						p[0] = clamp ? Clamp(q, 0.f, 1.f) : q;
					});
				} else if (Equals(c, "sortie")) {
					ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						for (int32 q = 0; q < 3; ++q)
							p[q] = Clamp(e.Channel(0, x, y, q), 0.f, 1.f);
					});
				} else {
					err = NkString("ce type de noeud n'a pas de calcul");
					return false;
				}
				return true;
			}

			/// UN REGLAGE LU DANS UNE IMAGE qui varie : ses valeurs, point par point.
			struct Driver {
					const NkTexImage *im = nullptr;
					uint32 k = 0;
					float32 black = 0.f, white = 1.f;
					bool integer = false;
					// les niveaux
					float32 bottom = 0.f, top = 0.f;
					int32 notches = 0; ///< crans + 1 niveaux
					NkTexImage pos;	   ///< la position de chaque pixel entre les niveaux
			};

			/// Le calcul du noeud a chaque niveau utile, et entre deux niveaux le passage de l'un a l'autre : tous les
			/// noeuds du catalogue savent donc lire une image sur chacun de leurs nombres, sans rien changer a leur
			/// calcul. Un nombre entier ne se melange pas : chaque pixel prend le sien.
			bool ExecuteDriver(const View &e, float32 tileM, NkTexImage *o, NkString &err, NkVector<Driver> &pil) {
				const int32 T = e.size;
				bool heavy = false; // une passe entiere par niveau
				for (const char *c : {"flou", "distance", "biseau", "remplir", "passe_haut", "accorder"})
					heavy = heavy || Equals(e.nat->key, c);
				const usize n = pil.Size();
				const int32 end = heavy ? (n == 1u ? 10 : 4) : n == 1u ? 48 : n == 2u ? 12 : 6;
				const float32 endInteger = n == 1u ? 255.f : n == 2u ? 31.f : 11.f;
				for (Driver &q : pil) {
					const NkTexSetting &r = e.nat->settings[q.k];
					q.bottom = 1e30f;
					q.top = -1e30f;
					ForEachPixel(q.pos, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						const float32 v =
							Clamp(Blend(q.black, q.white, Clamp(q.im->Gray(x, y), 0.f, 1.f)), r.minimum, r.maximum);
						p[0] = q.integer ? math::NkFloor(v + 0.5f) : v;
					});
					for (usize i = 0; i < q.pos.px.Size(); ++i) {
						q.bottom = q.pos.px[i] < q.bottom ? q.pos.px[i] : q.bottom;
						q.top = q.pos.px[i] > q.top ? q.pos.px[i] : q.top;
					}
					const float32 extent = q.top - q.bottom;
					q.notches = extent <= 0.f ? 0
								: q.integer	  ? (extent < endInteger ? (int32)extent : (int32)endInteger)
											  : end;
					for (usize i = 0; i < q.pos.px.Size(); ++i) {
						const float32 t = extent > 0.f ? (q.pos.px[i] - q.bottom) / extent * (float32)q.notches : 0.f;
						q.pos.px[i] = q.integer ? math::NkFloor(t + 0.5f) : t;
					}
				}
				NkTexImage weight, tmp[NK_TEX_OUTPUTS_MAX];
				View f = e;
				NkVector<int32> rank;
				rank.Resize(n, 0);
				for (bool still = true, first = true; still;) {
					for (usize i = 0; i < n; ++i) {
						const Driver &q = pil[i];
						const float32 v = q.notches
											  ? q.bottom + (q.top - q.bottom) * (float32)rank[i] / (float32)q.notches
											  : q.bottom;
						f.r[q.k] = q.integer ? math::NkFloor(v + 0.5f) : v;
					}
					ForEachPixel(weight, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						float32 w = 1.f;
						for (usize i = 0; i < n; ++i) {
							const float32 d = pil[i].pos.px[(usize)(y * T + x)] - (float32)rank[i],
										  a = d < 0.f ? -d : d;
							w *= a < 1.f ? 1.f - a : 0.f;
						}
						p[0] = w;
					});
					bool serves = false;
					for (usize i = 0; i < weight.px.Size() && !serves; ++i)
						serves = weight.px[i] > 0.f;
					if (serves) {
						SetWeights(weight.px.Data());
						const bool ok = Execute(f, tileM, tmp, err);
						SetWeights(nullptr);
						if (!ok)
							return false;
						for (uint32 s = 0; s < e.nat->nOutputs || s == 0u; ++s) {
							if (!tmp[s].Valid())
								continue;
							const int32 c = tmp[s].channels;
							if (first) {
								o[s].Create(T, T, c);
								for (float32 &v : o[s].px)
									v = 0.f;
							}
							ParallelRows(T, [&](int32 y) {
								for (usize i = (usize)(y * T); i < (usize)((y + 1) * T); ++i)
									if (weight.px[i] > 0.f)
										for (int32 k = 0; k < c; ++k)
											o[s].px[i * (usize)c + (usize)k] +=
												weight.px[i] * tmp[s].px[i * (usize)c + (usize)k];
							});
						}
						first = false;
					}
					still = false;
					for (usize i = 0; i < n && !still; ++i)
						if (++rank[i] <= pil[i].notches)
							still = true;
						else
							rank[i] = 0;
				}
				return true;
			}

			inline uint64 Mix(uint64 h, uint64 x) {
				return (h ^ x) * 1099511628211ull;
			}

			uint64 HashText(uint64 h, const char *s) {
				for (; s && *s; ++s)
					h = Mix(h, (uint64)(uint8)*s);
				return Mix(h, 0x1Full);
			}

			uint64 HashReal(uint64 h, float32 f) {
				union {
						float32 f;
						uint32 u;
				} b;

				b.f = f;
				return Mix(h, b.u);
			}

			/// Le rang de `word` dans « a|b|c » ; -1 : absent.
			int32 RankChoice(const char *list, const char *word) {
				int32 r = 0;
				const char *p = list;
				while (p && *p) {
					const char *m = word;
					while (*p && *p != '|' && *p == *m) {
						++p;
						++m;
					}
					if (!*m && (!*p || *p == '|'))
						return r;
					while (*p && *p != '|')
						++p;
					if (*p)
						++p;
					++r;
				}
				return -1;
			}
		} // namespace

		void NkTexMutationNonPeriodic(bool active) {
			gNotPeriodic = active;
		}

		void NkTexTint(const float32 in[3], float32 rotation, float32 saturation, float32 light, float32 *out) {
			Tint(in, rotation, saturation, light, out);
		}

		void NkTexImage::Create(int32 l, int32 ht, int32 c) {
			w = l;
			h = ht;
			channels = c;
			px.Resize((usize)l * (usize)ht * (usize)c);
		}

		float32 NkTexImage::Gray(int32 x, int32 y) const {
			const usize i = (usize)(y * w + x) * (usize)channels;
			return channels == 1 ? px[i] : 0.2126f * px[i] + 0.7152f * px[i + 1] + 0.0722f * px[i + 2];
		}

		float32 NkTexImage::Channel(int32 x, int32 y, int32 c) const {
			return px[(usize)(y * w + x) * (usize)channels + (usize)(channels == 1 ? 0 : c)];
		}

		float32 NkTexToSRGB(float32 c) {
			return c <= 0.0031308f ? 12.92f * c : 1.055f * (float32)math::NkPow((float64)c, 1.0 / 2.4) - 0.055f;
		}

		float32 NkTexFromSRGB(float32 c) {
			return c <= 0.04045f ? c / 12.92f : (float32)math::NkPow(((float64)c + 0.055) / 1.055, 2.4);
		}

		bool NkTexReadColor(const char *s, float32 out[3]) {
			if (!s)
				return false;
			while (*s == ' ' || *s == '"')
				++s;
			if (*s != '#') { // un nom : « brun », « bleu_nuit » (une IA et une personne l'ecrivent)

				static const struct {
						const char *name, *code;
				} kNames[] = {{"noir", "#141414"},			 {"black", "#141414"},		 {"blanc", "#f2f2f0"},
							  {"white", "#f2f2f0"},			 {"gris", "#808080"},		 {"gray", "#808080"},
							  {"grey", "#808080"},			 {"gris_clair", "#b4b4b2"},	 {"gris_fonce", "#454547"},
							  {"anthracite", "#2f3236"},	 {"argent", "#c4c6c8"},		 {"silver", "#c4c6c8"},
							  {"rouge", "#b02a22"},			 {"red", "#b02a22"},		 {"rouge_fonce", "#6e1a17"},
							  {"bordeaux", "#5c1a24"},		 {"brique", "#9a4630"},		 {"terre_cuite", "#b5603c"},
							  {"rose", "#d98a94"},			 {"pink", "#d98a94"},		 {"orange", "#d2762a"},
							  {"rouille", "#8a4520"},		 {"rust", "#8a4520"},		 {"cuivre", "#b87248"},
							  {"bronze", "#7d5f35"},		 {"or", "#d0a24a"},			 {"gold", "#d0a24a"},
							  {"dore", "#d0a24a"},			 {"jaune", "#dcb83c"},		 {"yellow", "#dcb83c"},
							  {"ocre", "#b98035"},			 {"moutarde", "#b8912e"},	 {"beige", "#cdbb9a"},
							  {"creme", "#e9dfc6"},			 {"ivoire", "#ece6d6"},		 {"sable", "#cbb488"},
							  {"sand", "#cbb488"},			 {"brun", "#6b4428"},		 {"brown", "#6b4428"},
							  {"marron", "#6b4428"},		 {"brun_fonce", "#3b2517"},	 {"brun_clair", "#a57a52"},
							  {"chocolat", "#42291c"},		 {"terre", "#6a4e35"},		 {"vert", "#4a7a3a"},
							  {"green", "#4a7a3a"},			 {"vert_fonce", "#274a26"},	 {"vert_clair", "#8fb56e"},
							  {"mousse", "#4f6630"},		 {"olive", "#6b6a32"},		 {"kaki", "#7d7550"},
							  {"turquoise", "#3f9c98"},		 {"bleu", "#2f5c9c"},		 {"blue", "#2f5c9c"},
							  {"bleu_clair", "#86aed2"},	 {"bleu_ciel", "#86aed2"},	 {"bleu_fonce", "#1c2f58"},
							  {"bleu_nuit", "#151f3d"},		 {"indigo", "#2b2d66"},		 {"violet", "#6a3f86"},
							  {"purple", "#6a3f86"},		 {"mauve", "#9c7fae"},		 {"marine", "#1c2b4b"},
							  {"navy", "#1c2b4b"},			 {"bleu_marine", "#1c2b4b"}, {"bleu_roi", "#2a49a5"},
							  {"bleu_canard", "#1f6f78"},	 {"teal", "#1f6f78"},		 {"bleu_petrole", "#1d4f5c"},
							  {"vert_bouteille", "#1f4030"}, {"vert_sauge", "#8a9a7b"},	 {"menthe", "#8fcfa8"},
							  {"vert_menthe", "#8fcfa8"},	 {"vert_amande", "#9bb58a"}, {"vert_sapin", "#1f3d2b"},
							  {"vert_emeraude", "#1f7a55"},	 {"vert_pomme", "#7fae3a"},	 {"emeraude", "#1f7a55"},
							  {"jaune_ocre", "#c08a35"},	 {"caramel", "#a8692f"},	 {"miel", "#c98f2f"},
							  {"cognac", "#8f4f25"},		 {"fauve", "#a8622f"},		 {"taupe", "#7a6c60"},
							  {"ecru", "#d9cdb4"},			 {"saumon", "#e39a80"},		 {"corail", "#e0705a"},
							  {"lavande", "#a99ccb"},		 {"lilas", "#b79ac8"},		 {"prune", "#5a2a4a"},
							  {"aubergine", "#3d2036"}};

				NkString word;
				for (; *s && *s != ' ' && *s != ';' && *s != ',' && *s != '"'; ++s)
					word.Append(*s);
				word = NkTexNormalize(word.CStr());
				// (16/12/2026) « bleu nuit », « vert bouteille » : les deux mots d'abord, sinon on lisait un simple
				// bleu
				if (*s == ' ' && s[1] && s[1] != '#' && s[1] != '"') {
					NkString two = word + NkString("_");
					for (const char *p = s + 1; *p && *p != ' ' && *p != ';' && *p != ',' && *p != '"'; ++p)
						two.Append(*p);
					two = NkTexNormalize(two.CStr());
					for (auto &k : kNames)
						if (two == NkString(k.name))
							return NkTexReadColor(k.code, out);
				}
				for (auto &k : kNames)
					if (word == NkString(k.name))
						return NkTexReadColor(k.code, out);
				return false;
			}
			++s;
			int32 v[6] = {}, n = 0;
			for (; n < 6; ++n) {
				const char c = s[n];
				const int32 d = (c >= '0' && c <= '9')	 ? c - '0'
								: (c >= 'a' && c <= 'f') ? c - 'a' + 10
								: (c >= 'A' && c <= 'F') ? c - 'A' + 10
														 : -1;
				if (d < 0)
					break;
				v[n] = d;
			}
			if (n == 3) { // #rgb : chaque chiffre double
				v[4] = v[5] = v[2];
				v[2] = v[3] = v[1];
				v[1] = v[0];
			} else if (n != 6)
				return false;
			for (int32 k = 0; k < 3; ++k)
				out[k] = NkTexFromSRGB((float32)(v[2 * k] * 16 + v[2 * k + 1]) / 255.f);
			return true;
		}

		NkString NkTexWriteColor(const float32 lin[3]) {
			static const char *const H = "0123456789abcdef";
			NkString s("#");
			for (int32 k = 0; k < 3; ++k) {
				const int32 o = (int32)(Clamp(NkTexToSRGB(Clamp(lin[k], 0.f, 1.f)), 0.f, 1.f) * 255.f + 0.5f);
				s.Append(H[o >> 4]);
				s.Append(H[o & 15]);
			}
			return s;
		}

		bool NkTexReadRamp(const char *s, NkVector<NkTexRampStop> &out, NkString *error) {
			out.Clear();
			const char *p = s ? s : "";
			while (*p) {
				while (*p == ' ' || *p == ';' || *p == ',' || *p == '"')
					++p;
				if (!*p)
					break;
				NkTexRampStop a;
				float32 ech = 1.f;
				bool digit = false, point = false;
				for (; (*p >= '0' && *p <= '9') || *p == '.'; ++p) {
					if (*p == '.') {
						point = true;
						continue;
					}
					digit = true;
					if (point) {
						ech *= 0.1f;
						a.t += ech * (float32)(*p - '0');
					} else
						a.t = a.t * 10.f + (float32)(*p - '0');
				}
				while (*p == ' ' || *p == ':')
					++p;
				if (!digit || !NkTexReadColor(p, a.c)) {
					if (error)
						*error = NkString("rampe illisible ; attendu : « 0 #101010; 0.5 #804020; 1 #ffffff »");
					return false;
				}
				++p;
				while (*p && *p != ' ' && *p != ';' && *p != ',' && *p != '"')
					++p;
				if (a.t > 1.0001f || (out.Size() && a.t < out[out.Size() - 1].t)) {
					if (error)
						*error = NkString("les positions d'une rampe vont de 0 a 1, dans l'ordre croissant");
					return false;
				}
				out.PushBack(a);
			}
			if (out.Size() < 1 || out.Size() > 32) {
				if (error)
					*error = NkString("une rampe a de 1 a 32 arrets ; exemple : « 0 #101010; 1 #ffffff »");
				return false;
			}
			return true;
		}

		const NkTexImage *NkTexEvaluator::ImageOf(NkNodeId n, uint32 output) const {
			for (usize i = 0; i < mCells.Size(); ++i)
				if (mCells[i].id == n && output < NK_TEX_OUTPUTS_MAX && mCells[i].img[output].Valid())
					return &mCells[i].img[output];
			return nullptr;
		}

		bool NkTexEvaluator::Compute(const graph::NkNodeGraph &g, int32 size, NkTexMaps &out, NkString *error,
									 bool all) {
			mComputed = mReused = 0;
			auto Refusal = [&](const char *a, const char *b) {
				if (error) {
					*error = NkString(a);
					error->Append(b);
				}
				return false;
			};
			if (size < 16 || size > 4096)
				return Refusal("taille hors bornes : de 16 a 4096 pixels", "");
			NkVector<NkNodeId> order;
			if (!g.TopoSort(order))
				return Refusal("le graphe a un cycle", "");

			// Ce que la sortie LIT (en remontant les fils) : le reste ne coute rien.
			NkVector<NkNodeId> usefulNodes;
			for (usize i = 0; i < order.Size(); ++i)
				if (const NkNode *n = g.Find(order[i]))
					if (Equals(n->type.CStr(), "sortie"))
						usefulNodes.PushBack(n->id);
			const bool aOutput = usefulNodes.Size() > 0;
			for (usize i = 0; i < usefulNodes.Size(); ++i) {
				const NkNode *n = g.Find(usefulNodes[i]);
				for (usize k = 0; n && k < n->sockets.Size(); ++k)
					if (const graph::NkLink *l = g.IncomingOf(n->id, (int32)k)) {
						bool already = false;
						for (usize j = 0; j < usefulNodes.Size() && !already; ++j)
							already = usefulNodes[j] == l->fromNode;
						if (!already)
							usefulNodes.PushBack(l->fromNode);
					}
			}

			for (usize i = 0; i < mCells.Size(); ++i)
				mCells[i].seen = false;
			mCells.Reserve(mCells.Size() + order.Size()); // les cases ne bougent plus pendant la boucle

			for (usize o = 0; o < order.Size(); ++o) {
				const NkNode *n = g.Find(order[o]);
				if (!n)
					continue;
				bool useful = all;
				for (usize j = 0; j < usefulNodes.Size() && !useful; ++j)
					useful = usefulNodes[j] == n->id;
				if (!useful)
					continue;
				const NkTexKind *nat = NkTexFindKind(n->type.CStr());
				if (!nat)
					return Refusal("type de noeud inconnu : ", n->type.CStr());

				View e;
				e.n = n;
				e.nat = nat;
				e.size = size;
				e.instant = instant;
				uint64 key = HashText(Mix(1469598103934665603ull, (uint64)size), nat->key);
				key = HashReal(key, tileM);
				if (nat->time) // les autres gardent leur image d'un instant a l'autre
					key = HashReal(key, instant);
				key = Mix(key, gNotPeriodic ? 3u : 5u);
				for (uint32 k = 0; k < nat->nSettings; ++k) {
					const NkTexSetting &r = nat->settings[k];
					const NkGraphValue *v = g.FindProp(n->id, r.name);
					e.t[k] = r.text ? r.text : "";
					if (r.category == NkTexCategory::NK_TexCategory_Real ||
						r.category == NkTexCategory::NK_TexCategory_Integer) {
						e.r[k] = Clamp(v && v->numbers.Size() ? v->numbers[0] : r.fallback, r.minimum, r.maximum);
						if (!r.layer ||
							r.category ==
								NkTexCategory::NK_TexCategory_Real) // le rang d'un calque ne change pas son image
							key = HashReal(key, e.r[k]);
					} else {
						if (v && v->IsSet())
							e.t[k] = v->text.CStr();
						if (r.category == NkTexCategory::NK_TexCategory_Choice) {
							const int32 rank = (v && v->IsSet()) ? RankChoice(r.text, e.t[k]) : 0;
							e.r[k] = (float32)(rank < 0 ? 0 : rank);
						}
						if (!r.layer || r.category == NkTexCategory::NK_TexCategory_Choice) // ni le nom de son dossier
							key = HashText(key, e.t[k]);
					}
				}
				for (uint32 k = 0; k < nat->nInputs; ++k) {
					const int32 s = n->FindSocket(nat->inputs[k].name, graph::NkSocketDir::NK_SocketDir_Input);
					const graph::NkLink *l = s >= 0 ? g.IncomingOf(n->id, s) : nullptr;
					e.def[k][0] = e.def[k][1] = e.def[k][2] = nat->inputs[k].fallback;
					if (l) {
						const NkNode *src = g.Find(l->fromNode);
						const NkTexKind *ns = src ? NkTexFindKind(src->type.CStr()) : nullptr;
						const int32 so = ns ? ns->FindOutput(src->sockets[(usize)l->fromSocket].name.CStr()) : -1;
						for (usize i = 0; i < mCells.Size() && so >= 0; ++i)
							if (mCells[i].id == l->fromNode) {
								e.in[k] = &mCells[i].img[so];
								key = Mix(Mix(key, mCells[i].key), (uint64)(so + 1));
							}
						if (!e.in[k])
							return Refusal("entree sans image sur le noeud ", n->label.CStr());
					} else {
						if (s >= 0) {
							const NkGraphValue &d = n->sockets[(usize)s].defaultValue;
							if (d.IsSet() && d.numbers.Size() >= 3) {
								e.defColor[k] = true;
								for (int32 q = 0; q < 3; ++q)
									e.def[k][q] = d.numbers[(usize)q];
							} else if (d.IsSet() && d.numbers.Size())
								e.def[k][0] = d.numbers[0];
						}
						key = Mix(key, 0xFFull + k);
						for (int32 q = 0; q < 3; ++q)
							key = HashReal(key, e.def[k][q]);
					}
				}

				// les reglages qui viennent d'une image (NkTexSettings.h)
				NkVector<Driver> drivers;
				if (g.FindProp(n->id, NK_TP_SOCKETS) && !NkTexDeafSockets()) {
					NkVector<NkTexSocketImage> sockets;
					NkTexReadSockets(g, n->id, sockets);
					for (const NkTexSocketImage &p : sockets) {
						const int32 k = nat->FindSetting(p.setting.CStr()),
									s = n->FindSocket(p.setting.CStr(), graph::NkSocketDir::NK_SocketDir_Input);
						const graph::NkLink *l = k >= 0 && s >= 0 ? g.IncomingOf(n->id, s) : nullptr;
						const NkNode *src = l ? g.Find(l->fromNode) : nullptr;
						const NkTexKind *ns = src ? NkTexFindKind(src->type.CStr()) : nullptr;
						const int32 so = ns ? ns->FindOutput(src->sockets[(usize)l->fromSocket].name.CStr()) : -1;
						Driver q;
						for (usize i = 0; i < mCells.Size() && so >= 0; ++i)
							if (mCells[i].id == l->fromNode) {
								q.im = &mCells[i].img[so];
								key = Mix(Mix(Mix(key, mCells[i].key), (uint64)(so + 1)), 0xA0ull + (uint64)k);
							}
						if (!q.im)
							continue; // une prise libre : le reglage garde son nombre
						key = HashReal(HashReal(key, p.black), p.white);
						q.k = (uint32)k;
						q.black = p.black;
						q.white = p.white;
						q.integer = nat->settings[k].category == NkTexCategory::NK_TexCategory_Integer;
						if (nat->byElement && !q.integer) { // un semeur la lit lui-meme, au centre de chaque element
							e.pim[k] = q.im;
							e.pblack[k] = q.black;
							e.pwhite[k] = q.white;
							continue;
						}
						drivers.PushBack(q);
					}
					if (drivers.Size() > 3u)
						return Refusal("trois reglages au plus lisent une image sur un meme noeud : ", n->label.CStr());
				}

				int32 place = -1;
				for (usize i = 0; i < mCells.Size(); ++i)
					if (mCells[i].id == n->id)
						place = (int32)i;
				if (place >= 0 && mCells[(usize)place].key == key) {
					mCells[(usize)place].seen = true;
					++mReused;
				} else {
					// Le calcul s'ecrit DANS sa case (aucune copie d'image). Les pointeurs `e.in` visent
					// d'autres cases : la reserve prise avant la boucle leur evite de bouger.
					if (place < 0) {
						place = (int32)mCells.Size();
						mCells.PushBack(Cell());
					}
					Cell &c = mCells[(usize)place];
					c.id = n->id;
					c.key = key;
					c.seen = true;
					NkString err;
					if (!(drivers.Size() ? ExecuteDriver(e, tileM, c.img, err, drivers)
										 : Execute(e, tileM, c.img, err))) {
						c.key = 0; // rien de bon dedans : a refaire au prochain calcul
						NkString m = n->label;
						m.Append(" : ");
						m.Append(err);
						return Refusal(m.CStr(), "");
					}
					++mComputed;
				}

				if (Equals(nat->key, "sortie")) {
					out.color = mCells[(usize)place].img[0];
					ForEachPixel(out.height, size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
						p[0] = Clamp(e.Gray(3, x, y), 0.f, 1.f);
					});
					ForEachPixel(out.orm, size, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
						p[0] = Clamp(e.Gray(4, x, y), 0.f, 1.f);
						p[1] = Clamp(e.Gray(1, x, y), 0.02f, 1.f);
						p[2] = Clamp(e.Gray(2, x, y), 0.f, 1.f);
					});
					if (e.in[5])
						ForEachPixel(out.normal, size, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
							for (int32 q = 0; q < 3; ++q)
								p[q] = Clamp(e.Channel(5, x, y, q), 0.f, 1.f);
						});
					else
						Normal(e, 3, e.r[0], tileM, out.normal);
					if (e.in[6] || e.def[6][0] < 1.f)
						ForEachPixel(out.opacity, size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
							p[0] = Clamp(e.Gray(6, x, y), 0.f, 1.f);
						});
					else
						out.opacity = NkTexImage();
				}
			}
			// les noeuds retires rendent leur memoire
			NkVector<Cell> keep;
			for (usize i = 0; i < mCells.Size(); ++i)
				if (mCells[i].seen)
					keep.PushBack(mCells[i]);
			if (keep.Size() != mCells.Size())
				mCells = keep;
			return aOutput ? true : Refusal("il manque un noeud sortie : « ajouter sortie »", "");
		}

		float32 NkTexSeam(const NkTexImage &im) {
			if (!im.Valid() || im.w < 8 || im.h < 8)
				return 0.f;
			float64 edge = 0.0, inside = 0.0;
			const int32 w = im.w, h = im.h;
			for (int32 c = 0; c < im.channels; ++c) {
				for (int32 y = 0; y < h; ++y) {
					const float64 b = im.Channel(w - 1, y, c) - im.Channel(0, y, c),
								  a = im.Channel(w - 2, y, c) - im.Channel(w - 1, y, c),
								  d = im.Channel(0, y, c) - im.Channel(1, y, c);
					edge += b < 0 ? -b : b;
					inside += 0.5 * ((a < 0 ? -a : a) + (d < 0 ? -d : d));
				}
				for (int32 x = 0; x < w; ++x) {
					const float64 b = im.Channel(x, h - 1, c) - im.Channel(x, 0, c),
								  a = im.Channel(x, h - 2, c) - im.Channel(x, h - 1, c),
								  d = im.Channel(x, 0, c) - im.Channel(x, 1, c);
					edge += b < 0 ? -b : b;
					inside += 0.5 * ((a < 0 ? -a : a) + (d < 0 ? -d : d));
				}
			}
			// un plancher d'un demi-octet par voisin : un aplat n'a pas de couture
			const float64 floor = 0.002 * (float64)((w + h) * im.channels);
			return (float32)((edge + floor) / (inside + floor));
		}

	} // namespace textures
} // namespace nkentseu
