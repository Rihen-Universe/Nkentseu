// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexShapeNodes.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « FORMES ET SEMIS » (16/12/2026). Rodolf : « aussi unreal est riche en noeud pour la creation de texture y
// pense a se rapprocher pareil pour substance painter ». Chacun : sa ligne de catalogue et son calcul, ici, au
// processeur. Regles du fichier : voir NkTexInternal.h.

#include "NKTexture/NkTexInternal.h"

namespace nkentseu {
	namespace textures {

		using namespace texcompute;

		namespace {
			using G = NkTexCategory;

			inline float32 Min(float32 a, float32 b) {
				return a < b ? a : b;
			}

			inline float32 Max(float32 a, float32 b) {
				return a > b ? a : b;
			}

			/// Un nombre de rangees en quinconce : pair, sinon la derniere ne retombe pas sur la premiere.
			inline int32 Pair(int32 n) {
				return n + (n & 1);
			}

			inline float32 Round(float32 d) { // la section d'un cylindre : 1 au milieu, 0 au bord
				return d >= 1.f || d <= -1.f ? 0.f : math::NkSqrt(1.f - d * d);
			}

			/// La case en quinconce la plus proche (hexagone : sy = 0,866 ; losange : sy = 0,5). `edge` : la distance a
			/// son bord, en largeurs de case ; `middle` : celle du centre au bord le plus proche.
			void Staggered(float32 x, float32 y, int32 C, int32 R, float32 sy, float32 &edge, float32 &middle,
						   int32 &ix, int32 &iy) {
				float32 d1 = 1e9f, cx = 0.f, cy = 0.f;
				const int32 j0 = Floor(y), i0 = Floor(x);
				for (int32 j = -1; j <= 2; ++j)
					for (int32 i = -1; i <= 2; ++i) {
						const float32 px = (float32)(i0 + i) + 0.5f * (float32)((j0 + j) & 1), py = (float32)(j0 + j);
						const float32 dx = px - x, dy = (py - y) * sy, d = dx * dx + dy * dy;
						if (d < d1) {
							d1 = d;
							cx = px;
							cy = py;
							ix = Mod(i0 + i, C);
							iy = Mod(j0 + j, R);
						}
					}
				edge = 1e9f;
				const float32 rx = x - cx, ry = (y - cy) * sy;
				const float32 V[6][2] = {{1.f, 0.f}, {-1.f, 0.f}, {0.5f, sy}, {-0.5f, sy}, {0.5f, -sy}, {-0.5f, -sy}};
				middle = 1e9f;
				for (const float32(&v)[2] : V) { // la mediatrice avec chaque voisine
					const float32 l = math::NkSqrt(v[0] * v[0] + v[1] * v[1]),
								  q = 0.5f * l - (rx * v[0] + ry * v[1]) / l;
					edge = Min(edge, q);
					middle = Min(middle, 0.5f * l);
				}
			}

			bool Tiling(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0), blade = e.Integer(5);
				int32 C = e.Integer(1), R = e.Integer(2);
				if (category < 3)
					R = Pair(R);
				else if (category ==
						 3) { // une case de la trame = la largeur d'une lame ; le motif revient apres deux longueurs
					C = ((C + 2 * blade - 1) / (2 * blade)) * 2 * blade;
					R = ((R + 2 * blade - 1) / (2 * blade)) * 2 * blade;
				}
				const float32 joint = e.r[3], soft = e.r[4], step = 1.f / (float32)(C > R ? C : R);
				const uint32 g = e.Seed(6);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, y = v * (float32)R, fx = Frac(x), fy = Frac(y);
					int32 ix = Floor(x), iy = Floor(y);
					float32 edge = 0.f, middle = 0.5f;
					if (category == 0)
						Staggered(x, y, C, R, 0.8660254f, edge, middle, ix, iy);
					else if (category == 1)
						Staggered(x, y, C, R, 0.5f, edge, middle, ix, iy);
					else if (category ==
							 2) { // une trame penchee d'une demi-case par rangee, chaque case coupee en deux
						const float32 q = x - 0.5f * y, a = Frac(q), c = 1.f - a - fy;
						const bool isTop = c < 0.f;
						edge = 0.8660254f * (isTop ? Min(Min(1.f - a, 1.f - fy), -c) : Min(Min(a, fy), c));
						middle = 0.2886751f;
						ix = 2 * Mod(Floor(q), C) + (isTop ? 1 : 0);
					} else if (category == 3) { // en batons rompus
						const int32 k = PositiveMod(ix - iy, 2 * blade);
						const bool layer = k < blade;
						const float32 a = layer ? (float32)k + fx : (float32)(2 * blade - 1 - k) + fy,
									  b = layer ? fy : fx;
						edge = Min(Min(a, (float32)blade - a), Min(b, 1.f - b));
						ix = layer ? Mod(ix - k, C) : Mod(ix, C) + C;
						iy = layer ? Mod(iy, R) : Mod(iy - (2 * blade - 1 - k), R);
					} else { // un octogone, et un petit carre sur la pointe a chaque coin
						const float32 dx = Min(fx, 1.f - fx), dy = Min(fy, 1.f - fy), c = 0.29f,
									  q = (dx + dy - c) * 0.7071068f;
						if (q < 0.f) {
							edge = -q;
							middle = c * 0.7071068f;
							ix = Mod(fx < 0.5f ? ix : ix + 1, C) + C;
							iy = Mod(fy < 0.5f ? iy : iy + 1, R);
						} else
							edge = Min(Min(dx, dy), q);
					}
					const float32 d = edge * step; // en fraction de tuile, comme le joint
					s[0] = joint > 0.f ? SmoothStep(0.5f * joint, 0.5f * joint + soft, d) : 1.f;
					s[1] = Random(ix, iy, g);
					s[2] = Clamp(edge / middle, 0.f, 1.f);
				});
				return true;
			}

			bool Scales(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Integer(0), R = Pair(e.Integer(1)), shape = e.Integer(2);
				const float32 rec = 1.f + e.r[3], random = e.r[4];
				const uint32 g = e.Seed(5);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, y = v * (float32)R;
					const int32 j0 = Floor(y);
					for (int32 j = j0 - 1; j <= j0; ++j) { // la rangee du dessus couvre celle du dessous
						const float32 xd = x - 0.5f * (float32)(j & 1), t = y - (float32)j, d = 2.f * Frac(xd) - 1.f,
									  a = Absolute(d);
						const float32 bas = rec - 0.5f * (shape == 0 ? 1.f - Round(a) : shape == 1 ? a : 0.f);
						if (t > bas)
							continue;
						const int32 ix = Mod(Floor(xd), C), iy = Mod(j, R);
						const float32 penche = random * (Random(ix, iy, g + 3u) - 0.5f);
						s[0] =
							Clamp((0.15f + 0.75f * t / rec) * (1.f - 0.2f * a * a) + 0.3f * penche * d + 0.2f * penche,
								  0.f, 1.f);
						s[1] = Random(ix, iy, g);
						s[2] = SmoothStep(0.f, 0.08f, bas - t) * (shape == 2 ? SmoothStep(0.f, 0.08f, 1.f - a) : 1.f);
						return;
					}
				});
				return true;
			}

			bool Badges(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Integer(0), profile = e.Integer(3);
				const bool staggered = e.Integer(4) == 0;
				const int32 R = staggered ? Pair(e.Integer(1)) : e.Integer(1);
				const float32 random = e.r[5];
				const uint32 g = e.Seed(6);
				const float32 cx = (float32)C, cy = (float32)R,
							  radius = 0.5f * e.r[2] * (C > R ? 1.f / cx : 1.f / cy); // en tuile
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * cx, y = v * cy;
					const int32 j0 = Floor(y), i0 = Floor(x);
					for (int32 j = j0 - 1; j <= j0 + 1; ++j)
						for (int32 i = i0 - 1; i <= i0 + 1; ++i) {
							const float32 dec = staggered && (j & 1) ? 1.f : 0.5f;
							const int32 a = Mod(i, C), b = Mod(j, R);
							const float32 r = radius * (1.f - random * Random(a, b, g + 1u));
							float32 dx = ((float32)i + dec - x) / cx, dy = ((float32)j + 0.5f - y) / cy;
							if (profile == 3) { // une larme : longue et etroite, en travers de sa voisine
								const float32 p = 0.7071068f * (dx + dy), q = 0.7071068f * (dx - dy);
								const bool sens = ((a + b) & 1) != 0;
								dx = sens ? p : q;
								dy = 2.8f * (sens ? q : p);
							}
							const float32 d = math::NkSqrt(dx * dx + dy * dy) / r;
							if (d >= 1.f)
								continue;
							const float32 h = profile == 1	 ? SmoothStep(1.f, 0.8f, d)
											  : profile == 2 ? 1.f - d
											  : profile == 4 ? Round((d - 0.7f) / 0.3f)
															 : Round(d);
							if (h > s[0]) {
								s[0] = h;
								s[2] = Random(a, b, g);
							}
							s[1] = Max(s[1], SmoothStep(1.f, 0.9f, d));
						}
				});
				return true;
			}

			bool Rosette(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0), N = e.Integer(1);
				const float32 branches = e.r[2], circles = e.r[3], torsion = e.r[4], size = e.r[5];
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 dx = 2.f * Frac(u * (float32)N) - 1.f, dy = 2.f * Frac(v * (float32)N) - 1.f;
					const float32 d = math::NkSqrt(dx * dx + dy * dy) / size;
					const float32 tour = math::NkAtan2(dx, -dy) / (2.f * kPi); // 0 vers le haut, -0,5 a 0,5
					s[1] = SmoothStep(1.f, 0.97f, d);
					if (d >= 1.f)
						return; // hors de la rosace, aucun angle : au bord de la tuile il ferait une couture
					s[2] = Frac(tour + 1.f);
					const float32 q = tour * branches + torsion * d, onde = 0.5f + 0.5f * math::NkCos(2.f * kPi * q);
					const float32 ring = circles > 0.f ? 0.5f - 0.5f * math::NkCos(2.f * kPi * d * circles) : 1.f;
					if (category == 0) // petales : leur longueur suit l'angle
						s[0] = Clamp((onde * 0.75f + 0.25f - d) * 4.f, 0.f, 1.f) * (0.55f + 0.45f * ring);
					else if (category == 1)
						s[0] = onde * (0.4f + 0.6f * ring);
					else if (category == 2)
						s[0] = ring;
					else // spirale : autant de bras que de branches, `circles` tours
						s[0] = 0.5f + 0.5f * math::NkCos(2.f * kPi * (tour * branches + d * Max(circles, 1.f)));
					s[0] *= s[1];
				});
				return true;
			}

			bool Rope(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Integer(0);
				const float32 turns = e.r[1], strands = e.r[2], hollow = e.r[3];
				const bool alternate = e.Integer(4) == 1;
				const uint32 g = e.Seed(5);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, d = 2.f * Frac(x) - 1.f, r = Round(d);
					const int32 i = Mod(Floor(x), C);
					const float32 angle = math::NkAtan2(d, r) / kPi; // -0,5 a 0,5 sur la face visible
					const float32 sens = alternate && (i & 1) ? -1.f : 1.f,
								  q = v * turns + sens * angle * strands * 0.5f;
					const float32 brin = Absolute(math::NkSin(kPi * q));
					s[0] = r * (1.f - hollow + hollow * math::NkSqrt(brin));
					s[1] = Random(i, Mod(Floor(q), (int32)turns), g);
					s[2] = SmoothStep(0.f, 0.3f, r) * SmoothStep(0.f, 0.35f, brin);
				});
				return true;
			}

			bool Mesh(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Integer(0), R = e.Integer(1);
				const float32 slope = e.r[2], hair = e.r[3];
				const uint32 g = e.Seed(4);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C,
								  a = Absolute(2.f * Frac(x) - 1.f); // 0 au creux du V, 1 entre deux colonnes
					const float32 q = v * (float32)R + slope * (1.f - a), f = Frac(q);
					const float32 fil = math::NkSin(kPi * f),
								  jambe = math::NkSqrt(Max(0.f, math::NkSin(kPi * Clamp(a * 0.92f + 0.04f, 0.f, 1.f))));
					const float32 torsade = 0.5f + 0.5f * math::NkSin(2.f * kPi * (3.f * f + 2.f * a));
					s[0] = fil * jambe * (1.f - hair * 0.35f * torsade);
					s[1] = Random(Mod(Floor(x), C), Mod(Floor(q), R), g);
					s[2] = SmoothStep(0.15f, 0.45f, fil * jambe);
				});
				return true;
			}

			bool Wiremesh(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0);
				const bool woven = e.Integer(4) == 0;
				const int32 C = category == 0 && woven ? Pair(e.Integer(1)) : e.Integer(1),
							R = category != 1 && (category == 2 || woven) ? Pair(e.Integer(2)) : e.Integer(2);
				const float32 thread = 0.5f * e.r[3];
				// le masque : la part du point que le fil couvre ; un fil fin garde sa grosseur quelle que soit l'image
				const float32 gx = category == 1 ? math::NkSqrt((float32)(C * C + R * R)) : (float32)C,
							  gy = category == 1 ? gx : (float32)R;
				auto Cover = [&](float32 d, float32 cases) {
					return Clamp((thread - Absolute(d)) * (float32)e.size / cases + 0.5f, 0.f, 1.f);
				};
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, y = v * (float32)R;
					if (category == 2) { // en nid d'abeille : le bord des cases
						float32 edge = 0.f, middle = 1.f;
						int32 a = 0, b = 0;
						Staggered(x, y, C, R, 0.8660254f, edge, middle, a, b);
						s[0] = Round(edge / thread);
						s[1] = Cover(edge, gx);
					} else {
						const float32 p = category == 1 ? x + y : x, q = category == 1 ? x - y + (float32)R : y;
						const int32 ip = Floor(p + 0.5f), iq = Floor(q + 0.5f);
						const float32 a = Round((p - (float32)ip) / thread), b = Round((q - (float32)iq) / thread);
						if (!woven)
							s[0] = Max(a, b);
						else { // l'un passe dessus, l'autre dessous, et l'inverse au croisement d'apres
							const float32 onde = math::NkCos(kPi * q) * ((ip & 1) ? -1.f : 1.f),
										  onde2 = math::NkCos(kPi * p) * ((iq & 1) ? 1.f : -1.f);
							s[0] = Max(a > 0.f ? 0.6f * a + 0.2f + 0.2f * onde : 0.f,
									   b > 0.f ? 0.6f * b + 0.2f + 0.2f * onde2 : 0.f);
						}
						s[1] = Max(Cover(p - (float32)ip, gx), Cover(q - (float32)iq, gy));
					}
				});
				return true;
			}

			bool Canes(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Integer(0), N = e.Integer(1);
				const float32 band = e.r[2], random = e.r[3];
				const uint32 g = e.Seed(4);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C;
					const int32 i = Mod(Floor(x), C);
					const float32 q =
						v * (float32)N + random * Random(i, 1, g); // chaque canne a ses noeuds a sa hauteur
					const float32 d = Frac(q + 0.5f) - 0.5f;	   // 0 sur le noeud
					const float32 large = 1.f - 0.18f * random * Random(i, 2, g);
					const float32 r = Round((2.f * Frac(x) - 1.f) / large);
					const float32 ring = SmoothStep(band, 0.f, Absolute(d)),
								  gorge = SmoothStep(0.25f * band, 0.f, Absolute(d - 0.6f * band));
					s[0] = r * (0.86f + 0.14f * ring - 0.22f * gorge) * (1.f - 0.15f * random * Random(i, 3, g));
					s[1] = Random(i, Mod(Floor(q), N), g);
					s[2] = r > 0.f ? ring : 0.f;
				});
				return true;
			}

			bool Pebbles(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Integer(0), sizes = e.Integer(1);
				const float32 presence = e.r[2], angles = e.r[3], flat = e.r[4];
				const uint32 g = e.Seed(5);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					for (int32 l = 0; l < sizes; ++l) {
						const int32 n = N << l;
						const float32 x = u * (float32)n, y = v * (float32)n,
									  isTop = 1.f / (float32)(1 + l); // les petits sont bas
						const uint32 gl = g + 131u * (uint32)l;
						const int32 i0 = Floor(x), j0 = Floor(y);
						for (int32 j = j0 - 1; j <= j0 + 1; ++j)
							for (int32 i = i0 - 1; i <= i0 + 1; ++i) {
								const int32 a = Mod(i, n), b = Mod(j, n);
								if (Random(a, b, gl + 4u) >= presence)
									continue;
								const float32 dx = (float32)i + 0.2f + 0.6f * Random(a, b, gl + 1u) - x,
											  dy = (float32)j + 0.2f + 0.6f * Random(a, b, gl + 2u) - y;
								const float32 radius = 0.34f + 0.28f * Random(a, b, gl + 3u), d2 = dx * dx + dy * dy;
								if (d2 >= radius * radius)
									continue;
								float32 d = math::NkSqrt(d2) / radius;
								if (angles > 0.f) { // cinq facettes au hasard rognent le rond
									float32 f = 0.f;
									const float32 t0 = 2.f * kPi * Random(a, b, gl + 5u);
									for (int32 k = 0; k < 5; ++k) {
										const float32 t =
											t0 + 2.f * kPi * ((float32)k + 0.6f * Random(a * 5 + k, b, gl + 6u)) / 5.f;
										f = Max(f, (dx * math::NkCos(t) + dy * math::NkSin(t)) / (radius * 0.78f));
									}
									d = Blend(d, f, angles);
								}
								if (d >= 1.f)
									continue;
								const float32 h = isTop * math::NkPow(Round(d), 1.f - 0.8f * flat) *
												  (0.8f + 0.2f * Random(a, b, gl + 7u));
								if (h > s[0]) {
									s[0] = h;
									s[1] = Random(a, b, gl);
									s[2] = SmoothStep(0.f, 0.2f, 1.f - d);
								}
							}
					}
				});
				return true;
			}

			bool Frieze(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 B = e.Integer(0), N = e.Integer(1), pattern = e.Integer(2);
				const float32 border = e.r[3];
				const uint32 g = e.Seed(4);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 y = v * (float32)B;
					const int32 b = Mod(Floor(y), B);
					const float32 fy = Frac(y), dl = Min(fy, 1.f - fy);
					s[1] = Random(b, 0, g);
					if (dl < 0.5f * border) { // le filet entre deux bandes
						s[0] = 1.f;
						s[2] = 0.f;
						return;
					}
					const int32 m = pattern ? pattern - 1 : (int32)(Hash(b, 1, g) % 7u);
					const int32 n = N << (int32)(pattern ? 0u : Hash(b, 2, g) % 2u);
					const float32 x = u * (float32)n, fx = Frac(x), a = Absolute(2.f * fx - 1.f);
					const float32 t = (dl - 0.5f * border) / Max(0.5f - 0.5f * border, 0.001f),
								  h = fy < 0.5f ? 0.5f * t : 1.f - 0.5f * t; // 0 en haut, 1 en bas
					const float32 c = 1.f - t;								 // 0 au milieu de la bande, 1 a son bord
					bool inside = false;
					switch (m) {
						case 0:
							inside = a < h;
							break; // triangles
						case 1:
							inside = a + c < 0.85f && a + c > 0.35f;
							break; // losanges creux
						case 2:
							inside = Absolute(h - 0.2f - 0.4f * a) < 0.12f || Absolute(h - 0.5f - 0.4f * a) < 0.06f;
							break; // zigzags
						case 3:
							inside = (a < 0.28f && c < 0.8f) || (c < 0.28f && a < 0.8f);
							break; // croix
						case 4:
							inside = a * a + c * c < 0.36f;
							break; // points
						case 5:
							inside = ((Floor(x * 2.f) + Floor(h * 3.999f)) & 1) != 0;
							break; // carres
						default:
							inside = a < 0.5f;
							break; // rayures
					}
					s[0] = inside ? 1.f : 0.f;
					s[2] = Random(Mod(Floor(x), n), b, g + 5u);
				});
				return true;
			}

#define NK_SEED {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
			const NkTexKind kShapes[] = {
				{"pavage",
				 "Pavage",
				 "Motif",
				 "Hexagones, losanges, triangles, bâtons rompus, octogones : tomettes, zelliges, parquet.",
				 "hexagone|hexagones|tomette|tomettes|chevron|zellige|nid_abeille|herringbone",
				 {},
				 0,
				 {{"masque"}, {"identite"}, {"profil"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "hexagone|losange|triangle|chevron|octogone",
				   "la forme d'un carreau ; chevron : des lames en bâtons rompus"},
				  {"colonnes", G::NK_TexCategory_Integer, 1.f, 128.f, 6.f, nullptr,
				   "carreaux sur la largeur (chevron : largeurs de lame)"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 128.f, 6.f, nullptr,
				   "rangées sur la hauteur (arrondies pour le raccord)"},
				  {"joint", G::NK_TexCategory_Real, 0.f, 0.1f, 0.01f, nullptr,
				   "largeur du joint, en fraction de la tuile"},
				  {"adouci", G::NK_TexCategory_Real, 0.0001f, 0.1f, 0.004f, nullptr, "douceur du bord d'un carreau"},
				  {"lame", G::NK_TexCategory_Integer, 2.f, 8.f, 3.f, nullptr,
				   "chevron : longueur d'une lame, en largeurs"},
				  NK_SEED},
				 0,
				 Tiling},
				{"ecailles",
				 "Écailles et tuiles",
				 "Motif",
				 "Des rangées qui se recouvrent : tuiles d'un toit, écailles, bardeaux, plumes.",
				 "tuiles|tuile|toit|ecaille|bardeaux|plumes|poisson|shingles",
				 {},
				 0,
				 {{"hauteur"}, {"identite"}, {"masque"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 128.f, 8.f, nullptr, "tuiles sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 2.f, 128.f, 10.f, nullptr, "rangées sur la hauteur (paires)"},
				  {"bout", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "rond|pointe|droit", "la forme du bas d'une tuile"},
				  {"recouvrement", G::NK_TexCategory_Real, 0.f, 1.f, 0.6f, nullptr,
				   "combien une rangée passe sur la suivante"},
				  {"hauteur_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.3f, nullptr,
				   "des tuiles plus ou moins soulevées"},
				  NK_SEED},
				 0,
				 Scales},
				{"pastilles",
				 "Pastilles et trous",
				 "Motif",
				 "Des ronds réguliers : rivets, clous, trous d'une tôle, picots, tôle larmée.",
				 "rivets|rivet|trous|perfore|points|picots|clous|larmee|bosses_regulieres",
				 {},
				 0,
				 {{"hauteur"}, {"masque"}, {"identite"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 128.f, 8.f, nullptr, "pastilles sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 128.f, 8.f, nullptr, "rangées sur la hauteur"},
				  {"taille", G::NK_TexCategory_Real, 0.02f, 2.f, 0.6f, nullptr,
				   "largeur d'une pastille ; 1 : elles se touchent"},
				  {"profil", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "dome|plat|pointe|larme|anneau",
				   "son relief ; larme : la tôle des marchepieds"},
				  {"quinconce", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "une rangée sur deux décalée"},
				  {"taille_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "variation de la taille"},
				  NK_SEED},
				 0,
				 Badges},
				{"rosace",
				 "Rosace",
				 "Motif",
				 "Un motif autour d'un centre : pétales, rayons, cercles, spirale ; ciment, broderie, métal embouti.",
				 "mandala|radial|rayons|petales|spirale|medaillon",
				 {},
				 0,
				 {{"valeur"}, {"masque"}, {"angle"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "petales|rayons|cercles|spirale", "le dessin"},
				  {"cases", G::NK_TexCategory_Integer, 1.f, 32.f, 1.f, nullptr, "rosaces sur la largeur et la hauteur"},
				  {"branches", G::NK_TexCategory_Integer, 1.f, 64.f, 8.f, nullptr, "pétales, rayons ou bras"},
				  {"cercles", G::NK_TexCategory_Integer, 0.f, 32.f, 3.f, nullptr, "anneaux du centre au bord"},
				  {"torsion", G::NK_TexCategory_Real, -4.f, 4.f, 0.f, nullptr, "les branches tournent en s'éloignant"},
				  {"taille", G::NK_TexCategory_Real, 0.1f, 1.f, 0.95f, nullptr, "largeur dans sa case"}},
				 0,
				 Rosette},
				{"cordage",
				 "Cordes et câbles",
				 "Motif",
				 "Des cordes côte à côte, torsadées : corde, câble, natte, ficelle.",
				 "corde|cordes|cable|cables|torsade|ficelle|rope",
				 {},
				 0,
				 {{"hauteur"}, {"identite"}, {"masque"}},
				 0,
				 {{"cordes", G::NK_TexCategory_Integer, 1.f, 128.f, 6.f, nullptr, "cordes sur la largeur"},
				  {"torsades", G::NK_TexCategory_Integer, 1.f, 256.f, 12.f, nullptr, "brins croisés sur la hauteur"},
				  {"brins", G::NK_TexCategory_Integer, 1.f, 8.f, 3.f, nullptr,
				   "brins d'une corde : plus il y en a, plus ils penchent"},
				  {"creux", G::NK_TexCategory_Real, 0.f, 1.f, 0.6f, nullptr, "profondeur entre deux brins"},
				  {"sens", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "pareil|alterne",
				   "alterné : deux cordes voisines tournent à l'envers, comme une natte"},
				  NK_SEED},
				 0,
				 Rope},
				{"maille",
				 "Tricot",
				 "Motif",
				 "Les mailles en V d'un tricot : laine, chandail, chaussette.",
				 "tricot|laine|jersey|knit|mailles|chandail",
				 {},
				 0,
				 {{"hauteur"}, {"identite"}, {"masque"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 256.f, 14.f, nullptr, "mailles sur la largeur"},
				  {"rangs", G::NK_TexCategory_Integer, 1.f, 256.f, 18.f, nullptr, "rangs sur la hauteur"},
				  {"pente", G::NK_TexCategory_Real, 0.f, 3.f, 0.9f, nullptr, "combien les V sont pointus"},
				  {"torsade", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr, "les brins visibles dans le fil"},
				  NK_SEED},
				 0,
				 Mesh},
				{"grillage",
				 "Grille et grillage",
				 "Motif",
				 "Des fils et des vides : grille, moustiquaire, grillage à poules, métal déployé.",
				 "grille|grid|moustiquaire|treillis|fils|wire|cloture",
				 {},
				 0,
				 {{"hauteur"}, {"masque"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "carre|losange|hexagone", "la forme des vides"},
				  {"colonnes", G::NK_TexCategory_Integer, 1.f, 256.f, 8.f, nullptr, "vides sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 256.f, 8.f, nullptr, "vides sur la hauteur"},
				  {"fil", G::NK_TexCategory_Real, 0.01f, 1.f, 0.2f, nullptr, "grosseur d'un fil, en part d'un vide"},
				  {"croisement", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "tisse|soude",
				   "tissé : un fil passe dessus puis dessous ; soudé : à plat"}},
				 0,
				 Wiremesh},
				{"cannes",
				 "Bambou et roseaux",
				 "Motif",
				 "Des tiges rondes côte à côte, avec leurs nœuds : bambou, roseau, canisse, rondins.",
				 "bambou|roseau|roseaux|canne|tiges|canisse|rondins|bamboo",
				 {},
				 0,
				 {{"hauteur"}, {"identite"}, {"noeuds"}},
				 0,
				 {{"cannes", G::NK_TexCategory_Integer, 1.f, 128.f, 8.f, nullptr, "tiges sur la largeur"},
				  {"noeuds", G::NK_TexCategory_Integer, 1.f, 32.f, 2.f, nullptr, "nœuds d'une tige sur la hauteur"},
				  {"bague", G::NK_TexCategory_Real, 0.005f, 0.5f, 0.07f, nullptr,
				   "hauteur d'un nœud, en part de l'intervalle"},
				  {"hauteur_alea", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr,
				   "des tiges toutes pareilles (0) ou chacune la sienne (1)"},
				  NK_SEED},
				 0,
				 Canes},
				{"cailloux",
				 "Cailloux et gravier",
				 "Motif",
				 "Des pierres de plusieurs tailles, les petites entre les grosses : gravier, galets, éboulis.",
				 "gravier|galets|galet|pierres_rondes|eboulis|pebbles|laterite",
				 {},
				 0,
				 {{"hauteur"}, {"identite"}, {"masque"}},
				 0,
				 {{"echelle", G::NK_TexCategory_Integer, 1.f, 128.f, 5.f, nullptr,
				   "les plus grosses pierres sur la largeur"},
				  {"tailles", G::NK_TexCategory_Integer, 1.f, 5.f, 3.f, nullptr,
				   "combien de tailles : chacune deux fois plus petite"},
				  {"presence", G::NK_TexCategory_Real, 0.f, 1.f, 0.85f, nullptr, "part des places garnies"},
				  {"angles", G::NK_TexCategory_Real, 0.f, 1.f, 0.6f, nullptr,
				   "0 des galets ronds, 1 des pierres cassées"},
				  {"aplati", G::NK_TexCategory_Real, 0.f, 1.f, 0.2f, nullptr, "le dessus plat"},
				  NK_SEED},
				 0,
				 Pebbles},
				{"frise",
				 "Frises et pagne",
				 "Motif",
				 "Des bandes de triangles, losanges, zigzags, croix, points : pagne, tissage, poterie, frise.",
				 "pagne|kente|wax|bandes_motifs|zigzag|geometrique|ndop|bogolan",
				 {},
				 0,
				 {{"masque"}, {"bande"}, {"identite"}},
				 0,
				 {{"bandes", G::NK_TexCategory_Integer, 1.f, 64.f, 6.f, nullptr, "bandes sur la hauteur"},
				  {"repeter", G::NK_TexCategory_Integer, 1.f, 128.f, 8.f, nullptr, "motifs sur la largeur"},
				  {"motif", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f,
				   "melange|triangles|losanges|zigzag|croix|points|carres|rayures",
				   "mélange : chaque bande tire le sien"},
				  {"lisere", G::NK_TexCategory_Real, 0.f, 0.5f, 0.12f, nullptr,
				   "le filet entre deux bandes, en part d'une bande"},
				  NK_SEED},
				 0,
				 Frieze},
			};
#undef NK_SEED
		} // namespace

		const NkTexKind *NkTexShapeNodes(uint32 &n) {
			n = (uint32)(sizeof(kShapes) / sizeof(kShapes[0]));
			return kShapes;
		}

	} // namespace textures
} // namespace nkentseu
