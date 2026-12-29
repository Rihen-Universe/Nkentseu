// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexDeformNodes.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « DEFORMER » (16/12/2026) : ce qui deplace, etire, elargit ou redistribue une image sans l'inventer.
// Regles du fichier : voir NkTexInternal.h. L'image d'entree se raccorde : la lire en un point replie (View::Read)
// suffit, tant que le deplacement lui-meme se raccorde (un nombre ENTIER de tours, un champ deja sans couture).

#include "NKTexture/NkTexInternal.h"

namespace nkentseu {
	namespace textures {

		namespace texcompute {
			void Distances(const View &e, uint32 k, float32 threshold, bool inside, float32 scope, NkTexImage &o) {
				const WithoutMask all;
				const int32 T = e.size;
				const float32 distant = scope * (float32)T;
				NkTexImage line; // d'abord le long de la rangee, dans les deux sens, en repassant le bord
				line.Create(T, T, 1);
				ParallelRows(T, [&](int32 y) {
					float32 *const d = line.px.Data() + (usize)(y * T);
					for (int32 x = 0; x < T; ++x)
						d[x] = (e.Gray(k, x, y) >= threshold) != inside ? 0.f : distant;
					for (int32 x = 1; x < 2 * T; ++x) {
						const float32 q = d[(x - 1) % T] + 1.f;
						d[x % T] = q < d[x % T] ? q : d[x % T];
					}
					for (int32 x = 2 * T - 2; x >= 0; --x) {
						const float32 q = d[(x + 1) % T] + 1.f;
						d[x % T] = q < d[x % T] ? q : d[x % T];
					}
				});
				ForEachPixel(o, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					float32 m = line.Gray(x, y);
					m *= m;
					for (int32 j = 1; j <= T / 2 && (float32)(j * j) < m; ++j) {
						const float32 a = line.Gray(x, (y + j) % T), b = line.Gray(x, (y + T - j) % T),
									  c = a < b ? a : b, q = c * c + (float32)(j * j);
						m = q < m ? q : m;
					}
					p[0] = math::NkSqrt(m) / (float32)T;
				});
			}
		} // namespace texcompute

		using namespace texcompute;

		namespace {
			using G = NkTexCategory;

			/// Le point (u, v) de l'entree 0, tous ses canaux.
			inline void Take(const View &e, float32 u, float32 v, float32 *p, int32 n) {
				for (int32 q = 0; q < n; ++q)
					p[q] = e.Read(0, u, v, q);
			}

			bool Swirl(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Integer(0);
				const float32 angle = e.r[1] * kPi / 180.f, radius = 0.5f * e.r[2], disorder = e.r[3];
				const uint32 g = e.Seed(4);
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					const float32 x = u * (float32)N, y = v * (float32)N;
					const int32 i = Floor(x), j = Floor(y);
					const float32 dx = x - (float32)i - 0.5f, dy = y - (float32)j - 0.5f,
								  d = math::NkSqrt(dx * dx + dy * dy) / radius;
					if (d >= 1.f)
						return Take(e, u, v, p, n);
					const float32 k = 1.f - d,
								  a = angle * k * k * (1.f - 2.f * disorder * Random(Mod(i, N), Mod(j, N), g));
					const float32 c = math::NkCos(a), s = math::NkSin(a);
					Take(e, ((float32)i + 0.5f + dx * c - dy * s) / (float32)N,
						 ((float32)j + 0.5f + dx * s + dy * c) / (float32)N, p, n);
				});
				return true;
			}

			/// Combien de lectures pour `length` : une tous les deux points, 256 au plus (a 64, un export en 2048
			/// faisait des pointilles dans les coulures).
			inline int32 Step(float32 length, int32 T) {
				const int32 n = (int32)(Absolute(length) * (float32)T * 0.5f) + 1;
				return n < 8 ? 8 : n > 256 ? 256 : n;
			}

			bool BlurDirection(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 a = e.r[0] * kPi / 180.f, of = e.r[1] * math::NkCos(a), dv = e.r[1] * math::NkSin(a);
				const int32 N = Step(e.r[1], e.size);
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					for (int32 q = 0; q < n; ++q)
						p[q] = 0.f;
					for (int32 k = 0; k < N; ++k) {
						const float32 t = ((float32)k + 0.5f) / (float32)N - 0.5f;
						for (int32 q = 0; q < n; ++q)
							p[q] += e.Read(0, u + t * of, v + t * dv, q) / (float32)N;
					}
				});
				return true;
			}

			bool BlurSlope(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 mode = e.Integer(1), N = 16;
				const float32 step = e.r[0] / (float32)N, h = 1.f / 128.f;
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					Take(e, u, v, p, n);
					for (int32 k = 1; k <= N; ++k) { // on descend la pente du champ, en ramassant l'image au passage
						const float32 gx = e.ReadGray(1, u + h, v) - e.ReadGray(1, u - h, v),
									  gy = e.ReadGray(1, u, v + h) - e.ReadGray(1, u, v - h);
						u -= step * 4.f * gx;
						v -= step * 4.f * gy;
						for (int32 q = 0; q < n; ++q) {
							const float32 w = e.Read(0, u, v, q);
							p[q] = mode == 0 ? p[q] + w : mode == 1 ? (w < p[q] ? w : p[q]) : (w > p[q] ? w : p[q]);
						}
					}
					if (mode == 0)
						for (int32 q = 0; q < n; ++q)
							p[q] /= (float32)(N + 1);
				});
				return true;
			}

			bool Drips(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 length = e.r[0], unequal = e.r[1];
				const int32 strands = e.Integer(2), N = Step(2.f * length, e.size);
				const uint32 g = e.Seed(3);
				ForEachPixel(o[0], e.size, 1, [&](int32, int32, float32 u, float32 v, float32 *p) {
					// chaque filet a sa longueur, et il tremble un peu en descendant
					const float32 w = u + 0.25f / (float32)strands * (ValueNoise(u, v, strands, 3, g + 3u) - 0.5f);
					const float32 a = ValueNoise(w, 0.f, strands, 1, g), l = length * (1.f - unequal * (1.f - a * a));
					p[0] = e.ReadGray(0, u, v);
					for (int32 k = 1; k <= N; ++k) {
						const float32 t = (float32)k / (float32)N, q = e.ReadGray(0, w, v - t * l) * (1.f - t);
						p[0] = q > p[0] ? q : p[0];
					}
				});
				return true;
			}

			bool DeformationXY(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 fx = 2.f * e.r[0], fy = 2.f * e.r[1];
				ForEachPixelLike(e, o[0], [&](int32 x, int32 y, float32 u, float32 v, float32 *p, int32 n) {
					Take(e, u + fx * (e.Gray(1, x, y) - 0.5f), v + fy * (e.Gray(2, x, y) - 0.5f), p, n);
				});
				return true;
			}

			bool Dilate(const View &e, float32, NkTexImage *o, NkString &) {
				const bool erode = e.Integer(1) == 1;
				const float32 R = e.r[0];
				const int32 turns = (int32)Clamp(R * (float32)e.size * 0.75f + 1.f, 1.f, 10.f);
				float32 c[16], s[16];
				for (int32 k = 0; k < 16; ++k) {
					c[k] = math::NkCos(kPi * (float32)k / 8.f);
					s[k] = math::NkSin(kPi * (float32)k / 8.f);
				}
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					for (int32 q = 0; q < n; ++q) {
						float32 m = e.Read(0, u, v, q);
						for (int32 t = 1; t <= turns; ++t)
							for (int32 k = 0; k < 16; ++k) {
								const float32 r = R * (float32)t / (float32)turns,
											  w = e.Read(0, u + r * c[k], v + r * s[k], q);
								m = (erode ? w < m : w > m) ? w : m;
							}
						p[q] = m;
					}
				});
				return true;
			}

			bool Distance(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 side = e.Integer(2);
				const float32 scope = e.r[0];
				NkTexImage outside, inside;
				if (side != 1)
					Distances(e, 0, e.r[1], false, scope, outside);
				if (side != 0)
					Distances(e, 0, e.r[1], true, scope, inside);
				ForEachPixelGray(e, o, [&](float32 u, float32 v, float32 *s) {
					const int32 x = (int32)(u * (float32)e.size), y = (int32)(v * (float32)e.size);
					const float32 a = outside.Valid() ? outside.Gray(x, y) : 0.f,
								  b = inside.Valid() ? inside.Gray(x, y) : 0.f;
					s[1] = Clamp((a > b ? a : b) / scope, 0.f, 1.f);
					s[0] = 1.f - s[1];
				});
				return true;
			}

#if 0 // garde, pas ouvert (16/12/2026) : « plier » genre=biais fait deja exactement cela
			bool Incliner(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 a = e.r[0] + (gNotPeriodic ? 0.37f : 0.f), b = e.r[1];
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					const float32 w = u + a * v;
					Take(e, w, v + b * w, p, n);
				});
				return true;
			}

#endif
			bool Symmetry(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0);
				const float32 part = kPi / (2.f * (float32)e.Integer(1)), rotate = e.r[2] * kPi / 180.f;
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					if (category < 3) {
						if (category != 1 && u > 0.5f)
							u = 1.f - u;
						if (category != 0 && v > 0.5f)
							v = 1.f - v;
						return Take(e, u, v, p, n);
					}
					// un kaleidoscope : toute la tuile est une seule part, repliee de l'une a l'autre (un nombre pair
					// de parts par quart de tour : le bord gauche est le miroir du bord droit, et ils se raccordent)
					const float32 dx = u - 0.5f, dy = v - 0.5f, d = math::NkSqrt(dx * dx + dy * dy);
					float32 t = Absolute(math::NkAtan2(dy, dx));
					t -= 2.f * part * math::NkFloor(t / (2.f * part));
					t = (t > part ? 2.f * part - t : t) + rotate;
					Take(e, 0.5f + d * math::NkCos(t), 0.5f + d * math::NkSin(t), p, n);
				});
				return true;
			}

			bool Jitter(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 f = e.r[0];
				const int32 N = e.Integer(1), oct = e.Integer(2);
				const uint32 g = e.Seed(3);
				ForEachPixelLike(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					float32 du = 0.f, dv = 0.f, a = f;
					for (int32 k = 0; k < oct; ++k, a *= 0.5f) {
						du += a * GradientNoise(u, v, N << k, N << k, g + 101u * (uint32)k);
						dv += a * GradientNoise(u, v, N << k, N << k, g + 57u + 101u * (uint32)k);
					}
					Take(e, u + du, v + dv, p, n);
				});
				return true;
			}

			bool CellsRandom(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Integer(0), R = e.Integer(1), rotate = e.Integer(3), T = e.size;
				const float32 shift = e.r[2], diff = e.r[4];
				const uint32 g = e.Seed(5);
				o[1].Create(T, T, 1);
				ForEachPixelLike(e, o[0], [&](int32 px, int32 py, float32 u, float32 v, float32 *p, int32 n) {
					const float32 x = u * (float32)C, y = v * (float32)R;
					const int32 i = Floor(x), j = Floor(y), a = Mod(i, C), b = Mod(j, R);
					float32 fx = (x - (float32)i - 0.5f) / (float32)C, fy = (y - (float32)j - 0.5f) / (float32)R;
					if (rotate) { // un quart de tour ou un demi-tour, en longueurs vraies : rien ne s'etire dans une
								  // case allongee
						const int32 q = (int32)(4.f * Random(a, b, g + 1u)) & (rotate == 2 ? 2 : 3);
						for (int32 k = 0; k < q; ++k) {
							const float32 w = fx;
							fx = fy;
							fy = -w;
						}
					}
					Take(e, ((float32)i + 0.5f) / (float32)C + fx + shift * Random(a, b, g + 2u),
						 ((float32)j + 0.5f) / (float32)R + fy + shift * Random(a, b, g + 3u), p, n);
					const float32 id = Random(a, b, g);
					for (int32 q = 0; q < n; ++q)
						p[q] = Clamp(p[q] * (1.f + diff * (id - 0.5f)), 0.f, 1.f);
					o[1].px[(usize)(py * T + px)] = id;
				});
				return true;
			}

#define NK_SEED {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
			const NkTexKind kDeform[] = {
				{"tourbillon",
				 "Tourbillon",
				 "Deformer",
				 "Enroule l'image autour d'un point : remous, coquille, marbre brassé.",
				 "swirl|twirl|spirale|remous|enrouler",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"nombre", G::NK_TexCategory_Integer, 1.f, 32.f, 1.f, nullptr, "tourbillons sur la largeur"},
				  {"angle", G::NK_TexCategory_Real, -1440.f, 1440.f, 220.f, nullptr,
				   "combien le centre tourne, en degrés"},
				  {"rayon", G::NK_TexCategory_Real, 0.05f, 1.f, 1.f, nullptr,
				   "largeur du tourbillon ; 1 touche le bord de sa case"},
				  {"desordre", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr,
				   "chacun sa force, et parfois l'autre sens"},
				  NK_SEED},
				 0,
				 Swirl},
				{"flou_direction",
				 "Flou en ligne",
				 "Deformer",
				 "Étire l'image dans un seul sens : métal brossé, pluie, poils, traces de frottement.",
				 "motion_blur|directional_blur|filer|brossage|trainee",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"angle", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr,
				   "0 à l'horizontale, 90 à la verticale"},
				  {"longueur", G::NK_TexCategory_Real, 0.f, 1.f, 0.15f, nullptr,
				   "longueur de la traînée, en fraction de la tuile"}},
				 0,
				 BlurDirection},
				{"flou_pente",
				 "Flou selon la pente",
				 "Deformer",
				 "Fait glisser l'image le long des pentes d'un relief : bords ébréchés, pierre érodée, plis.",
				 "slope_blur|erosion|eroder_selon|glisser",
				 {{"entree", true, 0.5f}, {"champ", false, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"force", G::NK_TexCategory_Real, 0.f, 1.f, 0.15f, nullptr, "jusqu'où l'image glisse"},
				  {"mode", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "moyenne|creuser|gonfler",
				   "adoucir, garder le plus sombre (ébréché) ou le plus clair"}},
				 0,
				 BlurSlope},
				{"coulures",
				 "Coulures",
				 "Deformer",
				 "Fait couler le blanc vers le bas en filets inégaux : rouille, pluie sale, cire, peinture.",
				 "drips|leaks|coulure|rouille_qui_coule|filets",
				 {{"entree", false, 0.f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"longueur", G::NK_TexCategory_Real, 0.f, 1.f, 0.4f, nullptr,
				   "le plus long filet, en fraction de la tuile"},
				  {"inegal", G::NK_TexCategory_Real, 0.f, 1.f, 0.9f, nullptr, "0 tous égaux, 1 très différents"},
				  {"filets", G::NK_TexCategory_Integer, 2.f, 256.f, 40.f, nullptr,
				   "filets sur la largeur : grand = fins"},
				  NK_SEED},
				 0,
				 Drips},
				{"deformation_xy",
				 "Déformer par deux images",
				 "Deformer",
				 "Déplace l'image en largeur selon une image et en hauteur selon une autre.",
				 "warp_xy|vector_warp|displace",
				 {{"entree", true, 0.5f}, {"en_x", false, 0.5f}, {"en_y", false, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"force_x", G::NK_TexCategory_Real, -1.f, 1.f, 0.1f, nullptr, "déplacement le plus grand en largeur"},
				  {"force_y", G::NK_TexCategory_Real, -1.f, 1.f, 0.1f, nullptr,
				   "déplacement le plus grand en hauteur"}},
				 0,
				 DeformationXY},
				{"dilater",
				 "Élargir ou amincir",
				 "Base",
				 "Fait gagner du terrain au blanc, ou au noir : grossir un trait, fermer un trou, amincir un joint.",
				 "dilate|erode|epaissir|amincir|eroder|grossir",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"rayon", G::NK_TexCategory_Real, 0.f, 0.1f, 0.015f, nullptr, "de combien, en fraction de la tuile"},
				  {"mode", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "elargir|amincir",
				   "le blanc gagne, ou le noir gagne"}},
				 0,
				 Dilate},
				{"distance",
				 "Distance au bord",
				 "Base",
				 "Un dégradé qui part du bord d'une forme : halo, contour, usure près des bords.",
				 "distance_field|sdf|halo|contour|bord",
				 {{"entree", false, 0.f}},
				 0,
				 {{"halo"}, {"distance"}},
				 0,
				 {{"portee", G::NK_TexCategory_Real, 0.005f, 0.5f, 0.1f, nullptr,
				   "jusqu'où va le dégradé, en fraction de la tuile"},
				  {"seuil", G::NK_TexCategory_Real, 0.01f, 1.f, 0.5f, nullptr,
				   "à partir de quel gris on est dans la forme"},
				  {"cote", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "dehors|dedans|les_deux", "de quel côté du bord"}},
				 0,
				 Distance},
#if 0
				{"incliner", "Incliner", "Deformer", "Penche l'image sans rompre le raccord : rayures en biais, tissu, hachures.", "shear|skew|pencher|biais|diagonale", {{"entree", true, 0.5f}}, 0, {{"sortie", true}}, 0,
				 {{"en_x", G::NK_TexCategory_Integer, -16.f, 16.f, 1.f, nullptr, "tuiles parcourues en largeur quand on descend d'une tuile"}, {"en_y", G::NK_TexCategory_Integer, -16.f, 16.f, 0.f, nullptr, "tuiles parcourues en hauteur"}}, 0, Incliner},
#endif
				{"symetrie",
				 "Symétrie",
				 "Deformer",
				 "Replie l'image sur elle-même : miroir, quatre coins, kaléidoscope.",
				 "mirror|kaleidoscope|miroir|mandala|replier",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "gauche_droite|haut_bas|quatre|kaleidoscope",
				   "comment elle se replie"},
				  {"branches", G::NK_TexCategory_Integer, 1.f, 24.f, 2.f, nullptr,
				   "kaléidoscope : parts dans un quart de tour"},
				  {"tourner", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr,
				   "kaléidoscope : une autre part de l'image"}},
				 0,
				 Symmetry},
				{"tremble",
				 "Faire trembler",
				 "Deformer",
				 "Rend un dessin trop net plus naturel : bords irréguliers, main levée, pierre usée.",
				 "jitter|trembler|irregulier|rough_edges|main_levee",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"force", G::NK_TexCategory_Real, 0.f, 0.2f, 0.02f, nullptr, "déplacement, en fraction de la tuile"},
				  {"echelle", G::NK_TexCategory_Integer, 1.f, 256.f, 10.f, nullptr, "grand = un tremblement fin"},
				  {"octaves", G::NK_TexCategory_Integer, 1.f, 6.f, 3.f, nullptr, "niveaux de détail"},
				  NK_SEED},
				 0,
				 Jitter},
				{"cases_alea",
				 "Cases au hasard",
				 "Deformer",
				 "Découpe en cases et montre dans chacune un autre endroit de l'image : carreaux, dalles, patchwork.",
				 "random_tiles|patchwork|dalles|carreaux_varies|melanger_cases",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}, {"identite"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 128.f, 4.f, nullptr, "cases sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 128.f, 4.f, nullptr, "cases sur la hauteur"},
				  {"decaler", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr,
				   "0 chaque case garde sa place, 1 n'importe où"},
				  {"tourner", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "non|quarts|demis",
				   "tourner chaque case au hasard"},
				  {"ecart", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr,
				   "des cases plus claires, d'autres plus sombres"},
				  NK_SEED},
				 0,
				 CellsRandom},
			};
#undef NK_SEED
		} // namespace

		const NkTexKind *NkTexDeformNodes(uint32 &n) {
			n = (uint32)(sizeof(kDeform) / sizeof(kDeform[0]));
			return kDeform;
		}

	} // namespace textures
} // namespace nkentseu
