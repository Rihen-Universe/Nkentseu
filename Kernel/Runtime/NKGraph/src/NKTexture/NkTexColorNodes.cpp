// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexColorNodes.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « COULEUR » (16/12/2026) : choisir, remplacer, accorder et varier des couleurs. Regles : voir
// NkTexInternal.h. Les couleurs du graphe sont LINEAIRES. Ce qu'un oeil juge (un ecart, un contraste, des paliers
// egaux) se mesure sur la couleur telle qu'on la voit (sRGB), puis revient en lineaire ; un GRIS est une mesure : il
// n'est jamais converti.

#include "NKTexture/NkTexInternal.h"

namespace nkentseu {
	namespace textures {

		using namespace texcompute;

		namespace {
			using G = NkTexCategory;

			inline float32 Luminance(const float32 *c) {
				return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			}

			/// Vu par l'oeil (couleur) ou tel quel (gris), et retour.
			inline float32 Seen(float32 c, int32 n) {
				return n == 1 ? c : NkTexToSRGB(Clamp(c, 0.f, 1.f));
			}

			inline float32 Linear(float32 c, int32 n) {
				c = Clamp(c, 0.f, 1.f);
				return n == 1 ? c : NkTexFromSRGB(c);
			}

			/// Un tirage tire d'un gris d'identite : sans saut, deux gris presque egaux donnent presque le meme.
			inline float32 Draws(float32 id, float32 times, float32 more) {
				return 1.f - Absolute(2.f * Frac(id * times + more) - 1.f);
			}

			/// 1 la ou la couleur ressemble a `ref` (des parts d'ecart a l'oeil, de 0 a 1), 0 au-dela.
			float32 Resembles(const float32 *c, const float32 ref[3], float32 tolerance, float32 soft) {
				float32 d = 0.f;
				for (int32 q = 0; q < 3; ++q) {
					const float32 w = NkTexToSRGB(Clamp(c[q], 0.f, 1.f)) - ref[q];
					d += w * w;
				}
				return 1.f - SmoothStep(tolerance, tolerance + soft + 1e-4f, math::NkSqrt(d / 3.f));
			}

			bool Reference(const char *text, float32 lin[3], float32 seen[3], NkString &err) {
				if (!NkTexReadColor(text, lin)) {
					err = NkString("couleur illisible : ") + NkString(text);
					return false;
				}
				for (int32 q = 0; q < 3; ++q)
					seen[q] = NkTexToSRGB(lin[q]);
				return true;
			}

			bool Replace(const View &e, float32, NkTexImage *o, NkString &err) {
				float32 of[3], seen[3], by[3], useless[3];
				if (!Reference(e.t[0], of, seen, err) || !Reference(e.t[1], by, useless, err))
					return false;
				const float32 tol = e.r[2], soft = e.r[3], ld = Luminance(of) > 0.002f ? Luminance(of) : 0.002f;
				const int32 T = e.size;
				o[1].Create(T, T, 1);
				ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Channel(0, x, y, 0), e.Channel(0, x, y, 1), e.Channel(0, x, y, 2)};
					const float32 m = Resembles(c, seen, tol, soft),
								  shadow = Clamp(Luminance(c) / ld, 0.f, 4.f); // l'ombre et la lumiere restent
					for (int32 q = 0; q < 3; ++q)
						p[q] = Blend(c[q], Clamp(by[q] * shadow, 0.f, 1.f), m);
					o[1].px[(usize)(y * T + x)] = m;
				});
				return true;
			}

			bool MaskColor(const View &e, float32, NkTexImage *o, NkString &err) {
				float32 lin[3], seen[3];
				if (!Reference(e.t[0], lin, seen, err))
					return false;
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Channel(0, x, y, 0), e.Channel(0, x, y, 1), e.Channel(0, x, y, 2)};
					p[0] = Resembles(c, seen, e.r[1], e.r[2]);
				});
				return true;
			}

			bool Contrast(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 k = e.r[0], l = e.r[1], pivot = e.r[2];
				ForEachPixelLike(e, o[0], [&](int32 x, int32 y, float32, float32, float32 *p, int32 n) {
					for (int32 q = 0; q < n; ++q)
						p[q] = Linear((Seen(e.Channel(0, x, y, q), n) - pivot) * k + pivot + l, n);
				});
				return true;
			}

			bool Match(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 T = e.size;
				float32 m[2][3], s[2][3];
				for (uint32 k = 0; k < 2; ++k) // la moyenne et l'etalement de chaque image
					for (int32 q = 0; q < 3; ++q) {
						float64 a = 0.0, b = 0.0;
						for (int32 y = 0; y < T; ++y)
							for (int32 x = 0; x < T; ++x) {
								const float64 c = e.Channel(k, x, y, q);
								a += c;
								b += c * c;
							}
						a /= (float64)T * T;
						b = b / ((float64)T * T) - a * a;
						m[k][q] = (float32)a;
						s[k][q] = math::NkSqrt(b > 0.0 ? (float32)b : 0.f);
					}
				ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					for (int32 q = 0; q < 3; ++q) {
						const float32 c = e.Channel(0, x, y, q),
									  g = s[0][q] > 1e-4f ? Clamp(s[1][q] / s[0][q], 0.f, 4.f) : 1.f;
						p[q] = Clamp(Blend(c, (c - m[0][q]) * g + m[1][q], e.r[0]), 0.f, 1.f);
					}
				});
				return true;
			}

			bool ColorsRandom(const View &e, float32, NkTexImage *o, NkString &err) {
				NkVector<NkTexRampStop> ar;
				if (!NkTexReadRamp(e.t[0], ar, &err))
					return false;
				const bool fade = e.Integer(1) == 1;
				const int32 n = (int32)ar.Size();
				const float32 shade = e.r[2], draw = 0.618034f * (float32)e.Seed(3);
				ForEachPixel(o[0], e.size, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 id = e.Gray(0, x, y), t = Draws(id, 3.7f, draw),
								  clair = 1.f + shade * (Draws(id, 8.3f, 0.37f + draw) - 0.5f);
					const float32 w = fade ? t * (float32)(n - 1) : Clamp(t * (float32)n, 0.f, (float32)n - 0.001f);
					const int32 k = (int32)w;
					const NkTexRampStop &a = ar[(usize)k], &b = ar[(usize)(k + 1 < n ? k + 1 : k)];
					for (int32 q = 0; q < 3; ++q)
						p[q] = Clamp(clair * (fade ? Blend(a.c[q], b.c[q], w - (float32)k) : a.c[q]), 0.f, 1.f);
				});
				return true;
			}

			bool Levels(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 k = e.r[0];
				ForEachPixelLike(e, o[0], [&](int32 x, int32 y, float32, float32, float32 *p, int32 n) {
					for (int32 q = 0; q < n; ++q)
						p[q] = Linear(
							Clamp(math::NkFloor(Seen(e.Channel(0, x, y, q), n) * k), 0.f, k - 1.f) / (k - 1.f), n);
				});
				return true;
			}

			bool Balance(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 f[3] = {1.f + 0.4f * e.r[0], 1.f - 0.4f * e.r[1], 1.f - 0.4f * e.r[0]}, shadows = e.r[2],
							  light = e.r[3];
				ForEachPixel(o[0], e.size, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Channel(0, x, y, 0), e.Channel(0, x, y, 1), e.Channel(0, x, y, 2)};
					const float32 d[3] = {c[0] * f[0], c[1] * f[1], c[2] * f[2]}, l = Luminance(d),
								  k = l > 1e-6f ? Luminance(c) / l : 1.f; // la meme lumiere
					for (int32 q = 0; q < 3; ++q) {
						const float32 s = Seen(d[q] * k, 3);
						p[q] = Linear(s + 0.5f * shadows * (1.f - s) * (1.f - s) + 0.5f * light * s * s, 3);
					}
				});
				return true;
			}

			bool VaryColor(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 draw = 0.618034f * (float32)e.Seed(3);
				ForEachPixel(o[0], e.size, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Channel(0, x, y, 0), e.Channel(0, x, y, 1), e.Channel(0, x, y, 2)},
								  id = e.Gray(1, x, y);
					NkTexTint(c, 2.f * e.r[0] * (Draws(id, 3.7f, draw) - 0.5f),
							  1.f + 2.f * e.r[1] * (Draws(id, 5.3f, 0.37f + draw) - 0.5f),
							  1.f + 2.f * e.r[2] * (Draws(id, 8.3f, 0.71f + draw) - 0.5f), p);
				});
				return true;
			}

			bool GrayOf(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0);
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Channel(0, x, y, 0), e.Channel(0, x, y, 1), e.Channel(0, x, y, 2)};
					const float32 a = c[0] > c[1] ? c[0] : c[1], b = c[0] < c[1] ? c[0] : c[1],
								  mx = a > c[2] ? a : c[2], mn = b < c[2] ? b : c[2], d = mx - mn;
					switch (category) {
						case 1:
							p[0] = (c[0] + c[1] + c[2]) / 3.f;
							break;
						case 2:
							p[0] = mx;
							break;
						case 3:
							p[0] = mn;
							break;
						case 4:
							p[0] = mx > 0.f ? d / mx : 0.f;
							break;
						case 5: // la teinte : 0 rouge, un tiers vert, deux tiers bleu
							p[0] = d <= 0.f ? 0.f
											: Frac((mx == c[0]	 ? (c[1] - c[2]) / d
													: mx == c[1] ? 2.f + (c[2] - c[0]) / d
																 : 4.f + (c[0] - c[1]) / d) /
													   6.f +
												   1.f);
							break;
						default:
							p[0] = Luminance(c);
							break;
					}
				});
				return true;
			}

#define NK_SEED {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
#define NK_COLORS {{"couleur", true, 0.5f}}, 0
			const NkTexKind kColor[] = {
				{"remplacer",
				 "Remplacer une couleur",
				 "Couleur",
				 "Change une couleur en une autre, en gardant les ombres : repeindre un mur, changer un fil.",
				 "replace_color|changer_couleur|substituer|repeindre",
				 NK_COLORS,
				 {{"couleur", true}, {"masque"}},
				 0,
				 {{"de", G::NK_TexCategory_Color, 0.f, 1.f, 0.f, "#2f7a43", "la couleur à chercher"},
				  {"par", G::NK_TexCategory_Color, 0.f, 1.f, 0.f, "#b03a2e", "celle qui la remplace"},
				  {"tolerance", G::NK_TexCategory_Real, 0.f, 1.f, 0.15f, nullptr,
				   "jusqu'où une couleur voisine compte"},
				  {"douceur", G::NK_TexCategory_Real, 0.f, 1.f, 0.1f, nullptr, "passage progressif au bord"}},
				 0,
				 Replace},
				{"masque_couleur",
				 "Choisir par la couleur",
				 "Couleur",
				 "Blanc là où l'image a cette couleur, noir ailleurs.",
				 "color_to_mask|selectionner_couleur|chroma|color_key",
				 NK_COLORS,
				 {{"masque"}},
				 0,
				 {{"cherchee", G::NK_TexCategory_Color, 0.f, 1.f, 0.f, "#2f7a43", "la couleur à chercher"},
				  {"tolerance", G::NK_TexCategory_Real, 0.f, 1.f, 0.15f, nullptr,
				   "jusqu'où une couleur voisine compte"},
				  {"douceur", G::NK_TexCategory_Real, 0.f, 1.f, 0.1f, nullptr, "passage progressif au bord"}},
				 0,
				 MaskColor},
				{"contraste",
				 "Contraste et lumière",
				 "Couleur",
				 "Écarte ou rapproche les clairs et les sombres, et éclaircit.",
				 "contrast|brightness|eclaircir_tout|luminosite_contraste",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"contraste", G::NK_TexCategory_Real, 0.f, 8.f, 1.5f, nullptr, "1 inchangé, 0 tout gris"},
				  {"lumiere", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "plus clair ou plus sombre"},
				  {"milieu", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr, "le gris qui ne bouge pas"}},
				 0,
				 Contrast},
				{"accorder",
				 "Accorder à une image",
				 "Couleur",
				 "Donne à une image l'ambiance d'une autre : mêmes couleurs moyennes, même contraste.",
				 "color_match|match|ambiance|harmoniser",
				 {{"couleur", true, 0.5f}, {"modele", true, 0.5f}},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"force", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "0 inchangé, 1 tout à fait accordé"}},
				 0,
				 Match},
				{"couleurs_alea",
				 "Une couleur par élément",
				 "Couleur",
				 "Tire dans une palette la couleur de chaque brique, pierre ou fil, d'après son gris d'identité.",
				 "random_color|palette|random_palette|colorer_par_identite",
				 {{"identite", false, 0.5f}},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"palette", G::NK_TexCategory_Ramp, 0.f, 1.f, 0.f,
				   "0 #7a2f22; 0.25 #c9782f; 0.5 #e5c46a; 0.75 #2f6b5e; 1 #23314f", "les couleurs à tirer"},
				  {"choix", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "nettes|melangees",
				   "les couleurs de la palette, ou tous leurs mélanges"},
				  {"nuance", G::NK_TexCategory_Real, 0.f, 1.f, 0.15f, nullptr,
				   "chacun un peu plus clair ou plus sombre"},
				  NK_SEED},
				 0,
				 ColorsRandom},
				{"paliers",
				 "Paliers de couleur",
				 "Couleur",
				 "Réduit une image à quelques tons en aplats : affiche, sérigraphie, batik.",
				 "posterize|posteriser|aplats|serigraphie|batik",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"tons", G::NK_TexCategory_Integer, 2.f, 64.f, 4.f, nullptr, "combien de tons par couleur"}},
				 0,
				 Levels},
				{"balance",
				 "Balance des couleurs",
				 "Couleur",
				 "Réchauffe ou refroidit une image, ouvre les ombres, calme les clairs.",
				 "color_balance|temperature|white_balance|chaud|froid",
				 NK_COLORS,
				 {{"couleur", true}},
				 0,
				 {{"chaleur", G::NK_TexCategory_Real, -1.f, 1.f, 0.3f, nullptr, "négatif froid, positif chaud"},
				  {"rose", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "négatif vert, positif rose"},
				  {"ombres", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "ouvrir ou boucher les sombres"},
				  {"clairs", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "pousser ou calmer les clairs"}},
				 0,
				 Balance},
				{"varier_couleur",
				 "Varier chaque élément",
				 "Couleur",
				 "Décale un peu la teinte, la force et la lumière de chaque brique, lame ou feuille.",
				 "color_variation|variation|varier|nuancer|hsl_random",
				 {{"couleur", true, 0.5f}, {"identite", false, 0.5f}},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"teinte", G::NK_TexCategory_Real, 0.f, 180.f, 10.f, nullptr,
				   "écart de teinte le plus grand, en degrés"},
				  {"saturation", G::NK_TexCategory_Real, 0.f, 1.f, 0.15f, nullptr, "écart de force de la couleur"},
				  {"lumiere", G::NK_TexCategory_Real, 0.f, 1.f, 0.2f, nullptr, "écart de lumière"},
				  NK_SEED},
				 0,
				 VaryColor},
				{"vers_gris",
				 "Couleur vers gris",
				 "Couleur",
				 "Tire un gris d'une couleur : sa lumière, sa force, sa teinte.",
				 "desaturate|grayscale|noir_et_blanc|rgb_to_bw|luminance",
				 NK_COLORS,
				 {{"valeur"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f,
				   "lumiere|moyenne|plus_clair|plus_sombre|saturation|teinte", "ce qu'on lit dans la couleur"}},
				 0,
				 GrayOf},
			};
#undef NK_SEED
#undef NK_COLORS
		} // namespace

		const NkTexKind *NkTexColorNodes(uint32 &n) {
			n = (uint32)(sizeof(kColor) / sizeof(kColor[0]));
			return kColor;
		}

	} // namespace textures
} // namespace nkentseu
