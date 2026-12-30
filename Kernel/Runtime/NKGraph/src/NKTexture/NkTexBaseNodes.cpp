/**
 * @file NkTexBaseNodes.cpp
 * @brief LES ELEMENTS DE BASE (16/12/2026, Rodolf : « des element de tel sorte que en modifant les paramettre on aboutis a ca
 *        ») : peu de noeuds, tres reglables, qui menent a presque tous les motifs. Les motifs prets restent a cote. Un SEMEUR
 *        pose des elements ; pour chacun il tire une place, une taille, un angle, et il lit les images branchees sur ses
 *        reglages au CENTRE de l'element (View::At). Ses sorties : le masque, la hauteur, un gris par element, et la position
 *        DANS l'element (en largeur, en hauteur), avec quoi un autre noeud peut dessiner a l'interieur.
 * @details Regles du fichier : voir NkTexInternal.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKTexture/NkTexInternal.h"

namespace nkentseu {
	namespace textures {

		using namespace texcompute;

		namespace {
			using G = NkTexCategory;
			constexpr float32 kTurn = 2.f * kPi;

			// ── CE QUE LES SEMEURS PARTAGENT ───────────────────────────────────────────
			enum Shape { NK_Shape_Bomb = 0, NK_Shape_Disk, NK_Shape_Square, NK_Shape_Paving, NK_Shape_Spindle };

			/// Les formes qu'un semeur sait poser sans rien recevoir. (x, y) de -1 a 1.
			float32 AnyShape(int32 shape, float32 x, float32 y) {
				const float32 ax = Absolute(x), ay = Absolute(y), d = x * x + y * y;
				switch (shape) {
					case NK_Shape_Disk:
						return d < 1.f ? 1.f : 0.f;
					case NK_Shape_Square:
						return 1.f;
					case NK_Shape_Paving: { // un coussin : le dessus plat, les bords arrondis
						const float32 q = Clamp((1.f - (ax > ay ? ax : ay)) * 4.f, 0.f, 1.f);
						return math::NkSqrt(q * (2.f - q));
					}
					case NK_Shape_Spindle: {
						const float32 w = 1.f - y * y, q = w > 0.001f ? x / w : 2.f;
						return q * q < 1.f ? math::NkSqrt((1.f - q * q) * w) : 0.f;
					}
					default:
						return d < 1.f ? math::NkSqrt(1.f - d) : 0.f;
				}
			}

			struct Element {
					float32 cx = 0.f, cy = 0.f; ///< son centre, en tuiles (non replie)
					float32 w = 0.f, h = 0.f;	///< sa largeur et sa hauteur, en tuiles
					float32 angle = 0.f;		///< en radians
					float32 identity = 0.f, top = 1.f, order = 0.f;
					int32 input = -1; ///< l'image a poser, ou -1 : la forme du noeud
			};

			enum Push { NK_Push_Top = 0, NK_Push_Random, NK_Push_Row, NK_Push_Add };

			/// Pose un element en (u, v) et garde celui du dessus. `s` : hauteur (la vignette du noeud), masque,
			/// identite, position x, position y.
			void Place(const View &e, const Element &m, float32 u, float32 v, int32 shape, int32 push, float32 tilt,
					   float32 *s, float32 &order) {
				if (m.w <= 1e-5f || m.h <= 1e-5f)
					return;
				const float32 dx = u - m.cx, dy = v - m.cy, c = math::NkCos(m.angle), z = math::NkSin(m.angle);
				const float32 x = 2.f * (dx * c + dy * z) / m.w, y = 2.f * (dy * c - dx * z) / m.h;
				if (x <= -1.f || x >= 1.f || y <= -1.f || y >= 1.f)
					return;
				const float32 q = m.input < 0
									  ? AnyShape(shape, x, y)
									  : Clamp(e.ReadGray((uint32)m.input, 0.5f + 0.5f * x, 0.5f + 0.5f * y), 0.f, 1.f);
				if (q <= 0.004f)
					return;
				const float32 h = q * m.top * (1.f + tilt * y) / (1.f + Absolute(tilt)),
							  o = push == NK_Push_Random || push == NK_Push_Row ? m.order : h;
				const float32 full = SmoothStep(0.f, 0.1f, q);
				if (push == NK_Push_Add)
					s[0] = Clamp(s[0] + h, 0.f, 1.f);
				s[1] = full > s[1] ? full : s[1];
				if (o <= order)
					return;
				order = o;
				if (push != NK_Push_Add)
					s[0] = h;
				s[2] = m.identity;
				s[3] = 0.5f + 0.5f * x;
				s[4] = 0.5f + 0.5f * y;
			}

			/// Les images branchees parmi les trois premieres entrees.
			int32 Connected(const View &e, int32 *rank) {
				int32 n = 0;
				for (int32 k = 0; k < 3; ++k)
					if (e.in[k])
						rank[n++] = k;
				return n;
			}

			bool Seeder(const View &e, float32, NkTexImage *o, NkString &) {
				enum {
					COLS,
					ROWS,
					OFFSET,
					OFFSET_RND,
					SPACING,
					SPACING_RND,
					SIZE,
					SIZE_RND,
					WIDTH,
					HEIGHT,
					RATIO_RND,
					ROT,
					ROT_RND,
					ALTERNATING,
					DISORDER,
					PRESENCE,
					RELIEF_RND,
					TILT,
					SHAPE,
					CHOICE,
					STACK,
					SEED
				};

				const int32 C = e.Integer(COLS), R = e.Integer(ROWS), shape = e.Integer(SHAPE),
							choice = e.Integer(CHOICE), emp = e.Integer(STACK);
				const uint32 g = e.Seed(SEED);
				int32 rank[3] = {};
				const int32 count = Connected(e, rank);
				// jusqu'ou un element deborde de sa case : on ne cherche que la
				const float32 wm = e.MaxAt(SIZE) * e.MaxAt(WIDTH) * (1.f + 0.5f * e.MaxAt(RATIO_RND)) / (float32)C,
							  hm = e.MaxAt(SIZE) * e.MaxAt(HEIGHT) * (1.f + 0.5f * e.MaxAt(RATIO_RND)) / (float32)R;
				const float32 move = 0.5f * e.MaxAt(DISORDER), distant = 0.5f * math::NkSqrt(wm * wm + hm * hm);
				const bool straight = e.MaxAt(ROT) == 0.f && !e.pim[ROT] && e.MaxAt(ROT_RND) == 0.f &&
									  e.r[ALTERNATING] == 0.f && !e.pim[ALTERNATING];
				const int32 kx = (int32)Clamp((straight ? 0.5f * wm : distant) * (float32)C + move + 0.5f, 0.f, 6.f),
							ky = (int32)Clamp((straight ? 0.5f * hm : distant) * (float32)R + move + 0.5f, 0.f, 6.f);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 order = -1e30f;
					const int32 j0 = Floor(v * (float32)R);
					for (int32 j = j0 - ky; j <= j0 + ky; ++j) {
						const int32 b = Mod(j, R);
						const float32 rowV = ((float32)j + 0.5f) / (float32)R,
									  dec = e.At(OFFSET, 0.5f, rowV) * (float32)(b & 1) +
											e.At(OFFSET_RND, 0.5f, rowV) * Random(b, 3, g + 1u);
						const int32 i0 = Floor(u * (float32)C - dec);
						for (int32 i = i0 - kx; i <= i0 + kx; ++i) {
							const int32 a = Mod(i, C);
							Element m;
							m.cx = ((float32)i + 0.5f + dec) / (float32)C;
							m.cy = rowV;
							if (Random(a, b, g + 2u) >= e.At(PRESENCE, m.cx, m.cy))
								continue;
							const float32 px = m.cx, py = m.cy; // les images se lisent a sa place sur la grille
							const float32 t =
								e.At(SIZE, px, py) * (1.f - e.At(SIZE_RND, px, py) * Random(a, b, g + 3u));
							const float32 q = e.At(RATIO_RND, px, py) * (Random(a, b, g + 4u) - 0.5f),
										  clearance =
											  e.At(SPACING, px, py) *
											  (1.f + e.At(SPACING_RND, px, py) * (2.f * Random(a, b, g + 5u) - 1.f));
							m.w = t * e.At(WIDTH, px, py) * (1.f + q) / (float32)C - clearance;
							m.h = t * e.At(HEIGHT, px, py) * (1.f - q) / (float32)R - clearance;
							m.angle = kPi / 180.f *
									  (e.At(ROT, px, py) + e.At(ROT_RND, px, py) * (2.f * Random(a, b, g + 6u) - 1.f) +
									   e.At(ALTERNATING, px, py) * (float32)((a + b) & 1));
							const float32 disorder = e.At(DISORDER, px, py);
							m.cx += disorder * (Random(a, b, g + 7u) - 0.5f) / (float32)C;
							m.cy += disorder * (Random(a, b, g + 8u) - 0.5f) / (float32)R;
							m.identity = Random(a, b, g);
							m.top = 1.f - e.At(RELIEF_RND, px, py) * Random(a, b, g + 9u);
							m.order = emp == NK_Push_Row ? 1e-3f * (float32)i - (float32)j
														 : Random(a, b, g + 10u); // celle du haut couvre celle du bas
							if (count) {
								const int32 picked = choice == 1   ? a
													 : choice == 2 ? b
													 : choice == 3 ? a + b
																   : (int32)(Random(a, b, g + 11u) * (float32)count);
								m.input = rank[picked % count];
							}
							Place(e, m, u, v, shape, emp, e.At(TILT, px, py), s, order);
						}
					}
				});
				return true;
			}

			bool SeederCircle(const View &e, float32, NkTexImage *o, NkString &) {
				enum {
					COUNT,
					RINGS,
					RADIUS,
					SIZE,
					SIZE_RND,
					WIDTH,
					HEIGHT,
					ROT,
					ROT_RND,
					FOLLOW,
					OFFSET,
					PRESENCE,
					REPEAT,
					SHAPE,
					STACK,
					SEED
				};

				const int32 N = e.Integer(COUNT), A = e.Integer(RINGS), rep = e.Integer(REPEAT),
							shape = e.Integer(SHAPE), emp = e.Integer(STACK);
				const uint32 g = e.Seed(SEED);
				const bool follow = e.Integer(FOLLOW) == 0;
				int32 rank[3] = {};
				const int32 count = Connected(e, rank);
				const float32 wm = e.MaxAt(SIZE) * e.MaxAt(WIDTH), hm = e.MaxAt(SIZE) * e.MaxAt(HEIGHT),
							  distant = 0.5f * math::NkSqrt(wm * wm + hm * hm);
				const int32 edge =
					e.MaxAt(RADIUS) + distant > 0.5f ? 1 : 0; // elle deborde de sa case : ses voisines aussi
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 order = -1e30f;
					const float32 x = u * (float32)rep, y = v * (float32)rep;
					const int32 x0 = Floor(x), y0 = Floor(y);
					for (int32 j = y0 - edge; j <= y0 + edge; ++j)
						for (int32 i = x0 - edge; i <= x0 + edge; ++i) {
							const int32 ca = Mod(i, rep), cb = Mod(j, rep);
							const float32 ox = (float32)i + 0.5f, oy = (float32)j + 0.5f, dx = x - ox, dy = y - oy;
							const float32 d = math::NkSqrt(dx * dx + dy * dy),
										  turn = math::NkAtan2(dx, -dy) / kTurn * (float32)N;
							for (int32 r = 0; r < A; ++r) {
								const float32 ray = e.At(RADIUS, ox / (float32)rep, oy / (float32)rep) *
													(float32)(r + 1) / (float32)A,
											  dec = e.At(OFFSET, ox / (float32)rep, oy / (float32)rep) * (float32)r;
								if (Absolute(d - ray) > distant)
									continue;
								// les voisins d'angle qui peuvent toucher ce point
								int32 k = ray > distant ? (int32)(distant / ray * 1.6f / kTurn * (float32)N) + 1 : N;
								k = 2 * k + 1 > N ? N / 2 : k;
								const int32 n0 = Floor(turn - dec + 0.5f), n1 = n0 - k,
											n2 = 2 * k + 1 > N ? n1 + N - 1 : n0 + k;
								for (int32 n = n1; n <= n2; ++n) {
									const int32 a = PositiveMod(n, N) + 101 * ca, b = r + 37 * cb;
									const float32 t = kTurn * ((float32)n + dec) / (float32)N;
									Element m;
									m.cx = ox + ray * math::NkSin(t);
									m.cy = oy - ray * math::NkCos(t);
									const float32 px = m.cx / (float32)rep, py = m.cy / (float32)rep;
									if (Random(a, b, g + 2u) >= e.At(PRESENCE, px, py))
										continue;
									const float32 q =
										e.At(SIZE, px, py) * (1.f - e.At(SIZE_RND, px, py) * Random(a, b, g + 3u));
									m.w = q * e.At(WIDTH, px, py);
									m.h = q * e.At(HEIGHT, px, py);
									m.angle = (follow ? t : 0.f) +
											  kPi / 180.f *
												  (e.At(ROT, px, py) +
												   e.At(ROT_RND, px, py) * (2.f * Random(a, b, g + 6u) - 1.f));
									m.identity = Random(a, b, g);
									m.order = emp == NK_Push_Row ? -(float32)r : Random(a, b, g + 10u);
									if (count)
										m.input = rank[(r + PositiveMod(n, N)) % count];
									Place(e, m, x, y, shape, emp, 0.f, s, order);
								}
							}
						}
				});
				return true;
			}

			bool SeederStroke(const View &e, float32, NkTexImage *o, NkString &) {
				enum {
					LINES,
					COUNT,
					STROKE,
					AMP,
					WAVES,
					PHASE,
					SIZE,
					SIZE_RND,
					WIDTH,
					HEIGHT,
					ROT,
					ROT_RND,
					FOLLOW,
					PRESENCE,
					SHAPE,
					STACK,
					SEED
				};

				const int32 L = e.Integer(LINES), N = e.Integer(COUNT), stroke = e.Integer(STROKE),
							shape = e.Integer(SHAPE), emp = e.Integer(STACK), times = e.Integer(WAVES);
				const uint32 g = e.Seed(SEED);
				const bool follow = e.Integer(FOLLOW) == 0;
				const float32 ampMore = stroke == 1 ? 0.f : e.MaxAt(AMP); // vague, droit, zigzag
				int32 rank[3] = {};
				const int32 count = Connected(e, rank);
				const float32 wm = e.MaxAt(SIZE) * e.MaxAt(WIDTH), hm = e.MaxAt(SIZE) * e.MaxAt(HEIGHT),
							  distant = 0.5f * math::NkSqrt(wm * wm + hm * hm);
				const int32 kx = (int32)(distant * (float32)N) + 1,
							ky = (int32)((distant + ampMore) * (float32)L + 0.5f);
				auto Stroke = [&](float32 t) { // de -1 a 1 : la vague, ou le zigzag
					return stroke == 0 ? math::NkSin(kTurn * t) : 4.f * Absolute(Frac(t - 0.25f) - 0.5f) - 1.f;
				};
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 order = -1e30f;
					const int32 j0 = Floor(v * (float32)L), i0 = Floor(u * (float32)N);
					for (int32 j = j0 - ky; j <= j0 + ky; ++j)
						for (int32 i = i0 - kx; i <= i0 + kx; ++i) {
							const int32 a = Mod(i, N), b = Mod(j, L);
							Element m;
							m.cx = ((float32)i + 0.5f) / (float32)N;
							const float32 line = ((float32)j + 0.5f) / (float32)L,
										  amp = stroke == 1 ? 0.f : e.At(AMP, m.cx, line); // lus sur la ligne au repos
							const float32 t = (float32)times * m.cx + e.At(PHASE, 0.5f, line) * (float32)b;
							m.cy = line + amp * Stroke(t);
							if (Absolute(v - m.cy) > distant || Random(a, b, g + 2u) >= e.At(PRESENCE, m.cx, m.cy))
								continue;
							const float32 px = m.cx, py = m.cy,
										  q = e.At(SIZE, px, py) *
											  (1.f - e.At(SIZE_RND, px, py) * Random(a, b, g + 3u));
							m.w = q * e.At(WIDTH, px, py);
							m.h = q * e.At(HEIGHT, px, py);
							const float32 slope =
								amp * (Stroke(t + 0.01f * (float32)times) - Stroke(t - 0.01f * (float32)times)) / 0.02f;
							m.angle =
								(follow ? math::NkAtan2(slope, 1.f) : 0.f) +
								kPi / 180.f *
									(e.At(ROT, px, py) + e.At(ROT_RND, px, py) * (2.f * Random(a, b, g + 6u) - 1.f));
							m.identity = Random(a, b, g);
							m.order = emp == NK_Push_Row ? (float32)i : Random(a, b, g + 10u);
							if (count)
								m.input = rank[a % count];
							Place(e, m, u, v, shape, emp, 0.f, s, order);
						}
				});
				return true;
			}

			/// SANS GRILLE : on lance les elements un a un, du plus gros au plus petit, et on garde ceux qui ne
			/// touchent personne. Tout se decide en fractions de tuile : le meme semis a toutes les tailles.
			bool SeederFree(const View &e, float32, NkTexImage *o, NkString &) {
				enum {
					COUNT,
					SIZE,
					SMALL,
					SPACING,
					OVERLAP,
					WIDTH,
					HEIGHT,
					ROT,
					ROT_RND,
					PRESENCE,
					RELIEF_RND,
					TILT,
					SHAPE,
					STACK,
					SEED
				};

				const int32 N = e.Integer(COUNT), shape = e.Integer(SHAPE), emp = e.Integer(STACK);
				const uint32 g = e.Seed(SEED);
				int32 rank[3] = {};
				const int32 count = Connected(e, rank);
				NkVector<Element> el;
				NkVector<float32> ray; // le rayon qu'il defend
				el.Reserve((usize)N);
				ray.Reserve((usize)N);
				int32 run = 0;
				for (int32 n = 0; n < N; ++n)
					for (int32 trial = 0; trial < 30; ++trial) {
						const int32 k = run++;
						Element m;
						m.cx = Random(k, 1, g);
						m.cy = Random(k, 2, g);
						const float32 px = m.cx, py = m.cy;
						if (Random(k, 3, g) >= e.At(PRESENCE, px, py))
							continue;
						const float32 t = e.At(SIZE, px, py) *
										  (1.f - 0.95f * e.At(SMALL, px, py) * math::NkSqrt((float32)n / (float32)N));
						m.w = t * e.At(WIDTH, px, py);
						m.h = t * e.At(HEIGHT, px, py);
						const float32 big = m.w > m.h ? m.w : m.h;
						const bool corners = !count && (shape == NK_Shape_Square || shape == NK_Shape_Paving);
						const float32 r = 0.5f * (corners ? math::NkSqrt(m.w * m.w + m.h * m.h) : big),
									  part = 1.f - e.At(OVERLAP, px, py), play = e.At(SPACING, px, py);
						bool free = true;
						for (usize q = 0; free && q < el.Size(); ++q) { // la tuile suivante compte
							const float32 dx = Absolute(m.cx - el[q].cx), dy = Absolute(m.cy - el[q].cy),
										  x = dx > 0.5f ? 1.f - dx : dx, y = dy > 0.5f ? 1.f - dy : dy,
										  d = (r + ray[q]) * part + play;
							free = x * x + y * y >= d * d;
						}
						if (!free)
							continue;
						m.angle =
							kPi / 180.f * (e.At(ROT, px, py) + e.At(ROT_RND, px, py) * (2.f * Random(k, 4, g) - 1.f));
						m.identity = Random(k, 5, g);
						m.top = 1.f - e.At(RELIEF_RND, px, py) * Random(k, 6, g);
						m.order = emp == NK_Push_Row ? -m.cy : Random(k, 7, g);
						if (count)
							m.input = rank[(int32)(Random(k, 8, g) * (float32)count) % count];
						el.PushBack(m);
						ray.PushBack(r);
						break;
					}
				// par case, ceux qui peuvent la toucher
				constexpr int32 K = 32;
				auto Cells = [&](const Element &m, const auto &f) {
					const float32 r = 0.5f * math::NkSqrt(m.w * m.w + m.h * m.h);
					const int32 x0 = Floor((m.cx - r) * (float32)K), y0 = Floor((m.cy - r) * (float32)K);
					int32 x1 = Floor((m.cx + r) * (float32)K), y1 = Floor((m.cy + r) * (float32)K);
					x1 = x1 > x0 + K - 1 ? x0 + K - 1 : x1;
					y1 = y1 > y0 + K - 1 ? y0 + K - 1 : y1;
					for (int32 j = y0; j <= y1; ++j)
						for (int32 i = x0; i <= x1; ++i)
							f((usize)(PositiveMod(j, K) * K + PositiveMod(i, K)));
				};
				NkVector<int32> start, list;
				start.Resize((usize)(K * K + 1), 0);
				for (usize q = 0; q < el.Size(); ++q)
					Cells(el[q], [&](usize c) {
						// Compte les éléments qui touchent chaque case.
						++start[c + 1u];
					});
				for (usize c = 0; c < (usize)(K * K); ++c)
					start[c + 1u] += start[c];
				list.Resize((usize)start[(usize)(K * K)] + 1u, 0);
				NkVector<int32> place;
				place.Resize((usize)(K * K), 0);
				for (usize q = 0; q < el.Size(); ++q)
					Cells(el[q], [&](usize c) {
						// Range l'élément dans la liste de chaque case touchée.
						list[(usize)(start[c] + place[c]++)] = (int32)q;
					});
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 order = -1e30f;
					const usize c = (usize)(Floor(v * (float32)K) * K + Floor(u * (float32)K));
					for (int32 q = start[c]; q < start[c + 1u]; ++q) {
						Element m = el[(usize)list[(usize)q]];
						const float32 pen = e.At(TILT, m.cx, m.cy);
						if (!gNotPeriodic) { // sa copie la plus proche
							m.cx += math::NkFloor(u - m.cx + 0.5f);
							m.cy += math::NkFloor(v - m.cy + 0.5f);
						}
						Place(e, m, u, v, shape, emp, pen, s, order);
					}
				});
				return true;
			}

			/// Plusieurs reliefs poses les uns sur les autres : en chaque point, le plus haut se voit.
			bool PushReliefs(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 soft = e.r[0], contact = e.r[1];
				const int32 T = e.size;
				for (uint32 k = 1; k < 5u; ++k)
					o[k].Create(T, T, 1);
				ForEachPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const usize i = (usize)(y * T + x);
					float32 h = e.in[0] ? e.Gray(0, x, y) : 0.f, m[3] = {0.f, 0.f, 0.f}, joint = 1.f;
					for (uint32 k = 1; k < 4u; ++k) {
						if (!e.in[k])
							continue;
						const float32 q = e.Gray(k, x, y) + e.r[1u + k], d = q - h, a = SmoothStep(-soft, soft, d),
									  c = Clamp(Absolute(d) / contact, 0.f, 1.f);
						h = Blend(h, q, a);
						for (uint32 j = 0; j < k - 1u; ++j)
							m[j] *= 1.f - a;
						m[k - 1u] = a;
						joint = Blend(joint, 1.f, a); // un joint recouvert disparait
						joint = c < joint ? c : joint;
					}
					p[0] = Clamp(h, 0.f, 1.f);
					for (uint32 k = 0; k < 3u; ++k)
						o[k + 1u].px[i] = m[k];
					o[4].px[i] = joint;
				});
				return true;
			}

			// ── LES FORMES ET L'ESPACE ─────────────────────────────────────────────────
			bool ShapeAdjustable(const View &e, float32, NkTexImage *o, NkString &) {
				enum { KIND, WIDTH, HEIGHT, ROUND, SIDES, THICKNESS, OPENING, ROT, BORDER, PROFILE };

				const int32 category = e.Integer(KIND), profile = e.Integer(PROFILE);
				const float32 w = 0.5f * e.r[WIDTH], h = 0.5f * e.r[HEIGHT], a = e.r[ROT] * kPi / 180.f,
							  c = math::NkCos(a), z = math::NkSin(a);
				const float32 little = w < h ? w : h, round = e.r[ROUND] * little,
							  open = 0.5f * e.r[OPENING] * kPi / 180.f, edge = e.r[BORDER] * little + 0.002f;
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 dx = u - 0.5f, dy = v - 0.5f, x = dx * c + dy * z, y = dy * c - dx * z;
					float32 d;			 // la distance au bord, negative dedans
					if (category == 0) { // du carre au disque
						const float32 qx = Absolute(x) - w + round, qy = Absolute(y) - h + round,
									  mx = qx > 0.f ? qx : 0.f, my = qy > 0.f ? qy : 0.f, q = qx > qy ? qx : qy;
						d = math::NkSqrt(mx * mx + my * my) + (q < 0.f ? q : 0.f) - round;
					} else if (category == 1) { // polygone, aux coins arrondis
						const float32 step = kTurn / e.r[SIDES], r = math::NkSqrt(x * x + y * y * (w * w) / (h * h));
						float32 t = math::NkAtan2(x, -y * w / h);
						t -= step * math::NkFloor(t / step + 0.5f); // 0 a la pointe la plus proche
						const float32 ap = (w - round) * math::NkCos(0.5f * step),
									  half = (w - round) * math::NkSin(0.5f * step), at = 0.5f * step - Absolute(t);
						const float32 n = r * math::NkCos(at) - ap, l = r * math::NkSin(at),
									  outside = l > half ? l - half : 0.f;
						d = (n > 0.f || outside > 0.f ? math::NkSqrt((n > 0.f ? n * n : 0.f) + outside * outside) : n) -
							round;
					} else { // un arc ; ouvert a 360 : un anneau
						const float32 r = math::NkSqrt(x * x + y * y), t = Absolute(math::NkAtan2(x, -y)),
									  ep = 0.5f * e.r[THICKNESS] * little, R = little - ep;
						if (t <= open || open >= kPi - 1e-4f)
							d = Absolute(r - R) - ep;
						else { // ses bouts sont ronds
							const float32 bx = Absolute(x) - R * math::NkSin(open), by = -y - R * math::NkCos(open);
							d = math::NkSqrt(bx * bx + by * by) - ep;
						}
					}
					const float32 t = Clamp(-d / edge, 0.f, 1.f);
					s[1] = SmoothStep(0.f, 0.004f, -d);
					s[0] = profile == 1	  ? math::NkSqrt(t * (2.f - t))
						   : profile == 2 ? t * t
						   : profile == 3 ? SmoothStep(0.f, 1.f, t)
										  : t;
					s[2] = Clamp(0.5f - d, 0.f, 1.f);
				});
				return true;
			}

			bool Coordinates(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 n = e.r[0] + (gNotPeriodic ? 0.37f : 0.f), m = e.r[1], rotate = e.r[3] / 360.f;
				const bool result = e.Integer(2) == 0;
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = Frac(u * n), y = Frac(v * m), dx = x - 0.5f, dy = y - 0.5f;
					const float32 a =
						Frac(math::NkAtan2(dx, -dy) / kTurn + rotate + 1.f); // 0 en haut, dans le sens d'une montre
					s[0] = result ? 1.f - Absolute(2.f * x - 1.f) : x;
					s[1] = result ? 1.f - Absolute(2.f * y - 1.f) : y;
					s[2] = Clamp(2.f * math::NkSqrt(dx * dx + dy * dy), 0.f, 1.f);
					s[3] = result ? 1.f - Absolute(2.f * Frac(2.f * a) - 1.f)
								  : a; // aller et retour deux fois par tour : les quatre bords se valent
				});
				return true;
			}

			bool Fold(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0);
				const float32 times = e.r[1] + (gNotPeriodic ? 0.37f : 0.f), force = e.r[2], phase = e.r[4];
				const bool upright = e.Integer(3) == 1;
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					float32 a = upright ? v : u, b = upright ? u : v; // on deplace `a`, en avancant le long de `b`
					if (category == 0)
						a += 0.25f * force * math::NkSin(kTurn * (times * b + phase));
					else if (category == 1)
						a += 0.25f * force * (4.f * Absolute(Frac(times * b + phase + 0.25f) - 0.5f) - 1.f);
					else if (category == 2) // aller, puis retour
						a = 0.5f * (1.f - Absolute(2.f * Frac(times * a + phase) - 1.f));
					else if (category == 3) // en biais, d'un nombre entier de tuiles
						a += times * b + phase;
					else { // l'image s'enroule autour du centre, ou s'y tord
						const float32 dx = u - 0.5f, dy = v - 0.5f, d = math::NkSqrt(dx * dx + dy * dy);
						float32 t = math::NkAtan2(dy, dx) / kTurn;
						if (category == 4) {
							a = d < 0.5f ? times * t + phase : phase; // hors du disque : un fond uni, sans couture
							b = d < 0.5f ? force * d * 2.f : force;
						} else {
							const float32 k = d < 0.5f ? 1.f - 2.f * d : 0.f;
							t += force * k * k;
							a = 0.5f + d * math::NkCos(kTurn * t);
							b = 0.5f + d * math::NkSin(kTurn * t);
						}
						for (int32 q = 0; q < n; ++q)
							p[q] = e.Read(0, a, b, q);
						return;
					}
					for (int32 q = 0; q < n; ++q)
						p[q] = upright ? e.Read(0, b, a, q) : e.Read(0, a, b, q);
				});
				return true;
			}

#define NK_SEED {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
#define NK_SHAPES                                                                                                      \
	{{"forme_1", false, 0.f, true}, {"forme_2", false, 0.f, true}, {"forme_3", false, 0.f, true}}, 0,                  \
		{{"hauteur"}, {"masque"}, {"identite"}, {"position_x"}, {"position_y"}}, 0
#define NK_SINGLE                                                                                                      \
	{"forme",                                                                                                          \
	 G::NK_TexCategory_Choice,                                                                                         \
	 0.f,                                                                                                              \
	 1.f,                                                                                                              \
	 0.f,                                                                                                              \
	 "bombe|disque|carre|pave|fuseau",                                                                                 \
	 "ce qui est posé quand aucune image n'est branchée"}
#define NK_PUSH                                                                                                        \
	{"empiler",                                                                                                        \
	 G::NK_TexCategory_Choice,                                                                                         \
	 0.f,                                                                                                              \
	 1.f,                                                                                                              \
	 0.f,                                                                                                              \
	 "haut|hasard|rangee|ajouter",                                                                                     \
	 "qui passe dessus : le plus haut, au hasard, la rangée du haut (tuiles, écailles), ou tout s'ajoute"}
			const NkTexKind kBase[] = {
				{"semeur",
				 "Semeur en grille",
				 "Base",
				 "Pose une forme dans chaque case d'une grille : tout se règle, tout a son hasard, et chaque réglage "
				 "peut lire une image.",
				 "tile_sampler|tile_generator|semer_en_grille|grille|tuiles|semeur_grille",
				 NK_SHAPES,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 128.f, 6.f, nullptr, "éléments sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 128.f, 6.f, nullptr, "éléments sur la hauteur"},
				  {"decalage", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr,
				   "décale une rangée sur deux : 0.5 en quinconce"},
				  {"decalage_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "décale chaque rangée au hasard"},
				  {"espacement", G::NK_TexCategory_Real, 0.f, 0.2f, 0.f, nullptr,
				   "le vide entre deux éléments, le même en largeur et en hauteur : un joint"},
				  {"espacement_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "un vide inégal"},
				  {"taille", G::NK_TexCategory_Real, 0.f, 4.f, 0.9f, nullptr,
				   "1 remplit sa case ; plus : les éléments se chevauchent"},
				  {"taille_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "certains plus petits"},
				  {"largeur", G::NK_TexCategory_Real, 0.02f, 4.f, 1.f, nullptr, "proportion en largeur"},
				  {"hauteur", G::NK_TexCategory_Real, 0.02f, 4.f, 1.f, nullptr, "proportion en hauteur"},
				  {"proportion_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "des larges, des étroits"},
				  {"rotation", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr, "en degrés"},
				  {"rotation_alea", G::NK_TexCategory_Real, 0.f, 180.f, 0.f, nullptr,
				   "de combien chacun tourne au hasard, en degrés"},
				  {"alterner", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr,
				   "un élément sur deux tourne de plus : 90 croise, pour tresser"},
				  {"desordre", G::NK_TexCategory_Real, 0.f, 2.f, 0.f, nullptr, "chacun s'écarte de sa place"},
				  {"presence", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "part des cases garnies"},
				  {"relief_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "certains plus bas"},
				  {"pencher", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr,
				   "relève le bas (positif) ou le haut : écailles, ardoises, mailles"},
				  NK_SINGLE,
				  {"choix", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "hasard|colonnes|rangees|damier",
				   "plusieurs formes branchées : comment elles se partagent les cases"},
				  NK_PUSH,
				  NK_SEED},
				 0,
				 Seeder,
				 false,
				 true},
				{"semeur_cercle",
				 "Semeur en cercle",
				 "Base",
				 "Pose une forme en couronnes autour d'un centre : pétales, rivets, perles, rayons, mandala.",
				 "circular_array|splatter_circular|couronne|petales|radial|semer_en_cercle",
				 NK_SHAPES,
				 {{"nombre", G::NK_TexCategory_Integer, 1.f, 128.f, 10.f, nullptr, "éléments sur un tour"},
				  {"couronnes", G::NK_TexCategory_Integer, 1.f, 16.f, 1.f, nullptr, "cercles l'un dans l'autre"},
				  {"rayon", G::NK_TexCategory_Real, 0.f, 1.f, 0.32f, nullptr, "du centre à la couronne du dehors"},
				  {"taille", G::NK_TexCategory_Real, 0.f, 2.f, 0.18f, nullptr, "taille d'un élément"},
				  {"taille_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "certains plus petits"},
				  {"largeur", G::NK_TexCategory_Real, 0.02f, 4.f, 1.f, nullptr, "proportion en largeur"},
				  {"hauteur", G::NK_TexCategory_Real, 0.02f, 4.f, 1.f, nullptr,
				   "proportion en hauteur, vers le dehors"},
				  {"rotation", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr, "en degrés"},
				  {"rotation_alea", G::NK_TexCategory_Real, 0.f, 180.f, 0.f, nullptr,
				   "de combien chacun tourne au hasard"},
				  {"suivre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non",
				   "chacun regarde vers le dehors, ou tous restent droits"},
				  {"decalage", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr,
				   "d'une couronne à l'autre : 0.5 en quinconce"},
				  {"presence", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "part des places garnies"},
				  {"repeter", G::NK_TexCategory_Integer, 1.f, 32.f, 1.f, nullptr,
				   "combien de ces rosaces sur la largeur"},
				  NK_SINGLE,
				  NK_PUSH,
				  NK_SEED},
				 0,
				 SeederCircle,
				 false,
				 true},
				{"semeur_trait",
				 "Semeur le long d'un trait",
				 "Base",
				 "Aligne une forme le long de lignes droites, de vagues ou de zigzags : couture, chaîne, perles, "
				 "tresse.",
				 "path_scatter|couture|chaine|perles|alignement|semer_sur_un_trait",
				 NK_SHAPES,
				 {{"lignes", G::NK_TexCategory_Integer, 1.f, 64.f, 4.f, nullptr, "traits sur la hauteur"},
				  {"nombre", G::NK_TexCategory_Integer, 1.f, 256.f, 24.f, nullptr, "éléments le long d'un trait"},
				  {"trait", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "vague|droit|zigzag", "la forme du trait"},
				  {"creux", G::NK_TexCategory_Real, 0.f, 0.5f, 0.06f, nullptr, "de combien il monte et descend"},
				  {"vagues", G::NK_TexCategory_Integer, 1.f, 64.f, 2.f, nullptr, "vagues ou zigzags sur la largeur"},
				  {"dephasage", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr,
				   "décale chaque trait par rapport au précédent"},
				  {"taille", G::NK_TexCategory_Real, 0.f, 1.f, 0.05f, nullptr, "taille d'un élément"},
				  {"taille_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "certains plus petits"},
				  {"largeur", G::NK_TexCategory_Real, 0.02f, 4.f, 1.f, nullptr, "proportion le long du trait"},
				  {"hauteur", G::NK_TexCategory_Real, 0.02f, 4.f, 1.f, nullptr, "proportion en travers"},
				  {"rotation", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr, "en degrés"},
				  {"rotation_alea", G::NK_TexCategory_Real, 0.f, 180.f, 0.f, nullptr,
				   "de combien chacun tourne au hasard"},
				  {"suivre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non",
				   "chacun suit le trait, ou tous restent droits"},
				  {"presence", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "part des places garnies"},
				  NK_SINGLE,
				  NK_PUSH,
				  NK_SEED},
				 0,
				 SeederStroke,
				 false,
				 true},
				{"semeur_libre",
				 "Semeur libre",
				 "Base",
				 "Éparpille une forme sans grille et sans que rien ne se touche : galets, perles, rivets, gouttes. Une "
				 "image sur « presence » dit où il y en a.",
				 "poisson|scatter_free|eparpiller|galets|semer_au_hasard|blue_noise",
				 NK_SHAPES,
				 {{"nombre", G::NK_TexCategory_Integer, 1.f, 1000.f, 120.f, nullptr,
				   "combien on essaie d'en poser ; quand la place manque, il y en a moins"},
				  {"taille", G::NK_TexCategory_Real, 0.005f, 0.5f, 0.14f, nullptr,
				   "taille des plus gros, en fraction de la tuile"},
				  {"petits", G::NK_TexCategory_Real, 0.f, 1.f, 0.8f, nullptr,
				   "0 tous pareils, 1 de plus en plus petits : ils bouchent les trous"},
				  {"espacement", G::NK_TexCategory_Real, 0.f, 0.1f, 0.004f, nullptr,
				   "le vide gardé entre deux éléments"},
				  {"recouvrir", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr,
				   "0 ils ne se touchent jamais, 1 ils se posent n'importe où"},
				  {"largeur", G::NK_TexCategory_Real, 0.02f, 1.f, 1.f, nullptr, "proportion en largeur"},
				  {"hauteur", G::NK_TexCategory_Real, 0.02f, 1.f, 1.f, nullptr, "proportion en hauteur"},
				  {"rotation", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr, "en degrés"},
				  {"rotation_alea", G::NK_TexCategory_Real, 0.f, 180.f, 180.f, nullptr,
				   "de combien chacun tourne au hasard"},
				  {"presence", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr,
				   "0 jamais, 1 partout ; une image branchée ici dit où il y en a"},
				  {"relief_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "certains plus bas"},
				  {"pencher", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "relève le bas (positif) ou le haut"},
				  NK_SINGLE,
				  NK_PUSH,
				  NK_SEED},
				 0,
				 SeederFree,
				 false,
				 true},
				{"empiler",
				 "Empiler des reliefs",
				 "Base",
				 "Pose jusqu'à quatre reliefs les uns sur les autres : le plus haut se voit, et un masque par couche "
				 "sert à la colorer.",
				 "stack|height_stack|couches|superposer_reliefs|layers",
				 {{"relief_1", false, 0.f},
				  {"relief_2", false, 0.f},
				  {"relief_3", false, 0.f, true},
				  {"relief_4", false, 0.f, true}},
				 0,
				 {{"hauteur"}, {"masque_2"}, {"masque_3"}, {"masque_4"}, {"contact"}},
				 0,
				 {{"douceur", G::NK_TexCategory_Real, 0.f, 1.f, 0.03f, nullptr, "bord net ou fondu entre deux couches"},
				  {"contact", G::NK_TexCategory_Real, 0.001f, 1.f, 0.1f, nullptr,
				   "largeur de l'ombre là où deux couches se touchent"},
				  {"monter_2", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "monte ou descend la deuxième couche"},
				  {"monter_3", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "monte ou descend la troisième"},
				  {"monter_4", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "monte ou descend la quatrième"}},
				 0,
				 PushReliefs},
				{"forme_reglable",
				 "Forme réglable",
				 "Base",
				 "Une seule forme qui va du carré au disque, du triangle au polygone, du trait à l'anneau, avec le "
				 "bord de ton choix.",
				 "shape_mapper|rectangle_arrondi|capsule|arc|trait|anneau_reglable",
				 {},
				 0,
				 {{"hauteur"}, {"masque"}, {"distance"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "rectangle|polygone|arc", "le point de départ"},
				  {"largeur", G::NK_TexCategory_Real, 0.01f, 1.f, 0.8f, nullptr, "en fraction de la tuile"},
				  {"hauteur", G::NK_TexCategory_Real, 0.01f, 1.f, 0.8f, nullptr,
				   "en fraction de la tuile ; très petite : un trait"},
				  {"arrondi", G::NK_TexCategory_Real, 0.f, 1.f, 0.2f, nullptr, "0 des coins vifs, 1 tout rond"},
				  {"cotes", G::NK_TexCategory_Integer, 3.f, 24.f, 6.f, nullptr, "polygone : combien de côtés"},
				  {"epaisseur", G::NK_TexCategory_Real, 0.01f, 1.f, 0.3f, nullptr, "arc : grosseur du trait"},
				  {"ouverture", G::NK_TexCategory_Real, 1.f, 360.f, 240.f, nullptr, "arc : 360 donne un anneau"},
				  {"rotation", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr, "en degrés"},
				  {"bord", G::NK_TexCategory_Real, 0.f, 1.f, 0.4f, nullptr, "largeur de la pente du bord"},
				  {"profil", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "droit|rond|creuse|doux", "la coupe du bord"}},
				 0,
				 ShapeAdjustable},
				{"coordonnees",
				 "Coordonnées",
				 "Base",
				 "Où se trouve chaque point : sa place en largeur, en hauteur, sa distance au centre, son angle. La "
				 "matière première de tes calculs.",
				 "uv|position|texture_coordinate|coordinates|xy|polaire",
				 {},
				 0,
				 {{"x"}, {"y"}, {"rayon"}, {"angle"}},
				 0,
				 {{"repeter_x", G::NK_TexCategory_Integer, 1.f, 128.f, 1.f, nullptr, "combien de fois sur la largeur"},
				  {"repeter_y", G::NK_TexCategory_Integer, 1.f, 128.f, 1.f, nullptr, "combien de fois sur la hauteur"},
				  {"aller_retour", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non",
				   "oui : monte puis redescend, sans couture ; non : monte, puis repart de zéro"},
				  {"tourner", G::NK_TexCategory_Real, -360.f, 360.f, 0.f, nullptr, "l'angle de départ, en degrés"}},
				 0,
				 Coordinates},
				{"plier",
				 "Plier l'espace",
				 "Base",
				 "Tord la feuille avant d'y dessiner : vague, zigzag, miroir, biais, enroulé autour d'un centre, "
				 "torsion.",
				 "bend|onduler|polar|cartesian_to_polar|enrouler_autour|tordre|incliner|shear|skew|pencher|diagonale",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "vague|zigzag|miroir|biais|enrouler|torsion",
				   "la façon de plier"},
				  {"fois", G::NK_TexCategory_Integer, 1.f, 64.f, 2.f, nullptr, "vagues, plis ou tours sur la tuile"},
				  {"force", G::NK_TexCategory_Real, 0.f, 4.f, 0.4f, nullptr, "de combien"},
				  {"sens", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "couche|debout",
				   "on déplace en largeur, ou en hauteur"},
				  {"phase", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "où commence le pli"}},
				 0,
				 Fold},
			};
#undef NK_SEED
#undef NK_SHAPES
#undef NK_SINGLE
#undef NK_PUSH
		} // namespace

		const NkTexKind *NkTexBaseNodes(uint32 &n) {
			n = (uint32)(sizeof(kBase) / sizeof(kBase[0]));
			return kBase;
		}

	} // namespace textures
} // namespace nkentseu
