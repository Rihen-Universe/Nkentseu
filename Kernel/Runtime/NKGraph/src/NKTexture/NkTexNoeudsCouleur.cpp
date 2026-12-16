// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexNoeudsCouleur.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « COULEUR » (16/12/2026) : choisir, remplacer, accorder et varier des couleurs. Regles : voir NkTexInterne.h.
// Les couleurs du graphe sont LINEAIRES. Ce qu'un oeil juge (un ecart, un contraste, des paliers egaux) se mesure sur la
// couleur telle qu'on la voit (sRGB), puis revient en lineaire ; un GRIS est une mesure : il n'est jamais converti.

#include "NKTexture/NkTexInterne.h"

namespace nkentseu {
	namespace textures {

		using namespace texcalcul;

		namespace {
			using G = NkTexGenre;

			inline float32 Lum(const float32 *c) {
				return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			}
			/// Vu par l'oeil (couleur) ou tel quel (gris), et retour.
			inline float32 Vu(float32 c, int32 n) {
				return n == 1 ? c : NkTexVersSRGB(Borne(c, 0.f, 1.f));
			}
			inline float32 Lineaire(float32 c, int32 n) {
				c = Borne(c, 0.f, 1.f);
				return n == 1 ? c : NkTexDepuisSRGB(c);
			}
			/// Un tirage tire d'un gris d'identite : sans saut, deux gris presque egaux donnent presque le meme.
			inline float32 Tire(float32 id, float32 fois, float32 plus) {
				return 1.f - Absolu(2.f * Frac(id * fois + plus) - 1.f);
			}
			/// 1 la ou la couleur ressemble a `ref` (des parts d'ecart a l'oeil, de 0 a 1), 0 au-dela.
			float32 Ressemble(const float32 *c, const float32 ref[3], float32 tolerance, float32 doux) {
				float32 d = 0.f;
				for (int32 q = 0; q < 3; ++q) {
					const float32 w = NkTexVersSRGB(Borne(c[q], 0.f, 1.f)) - ref[q];
					d += w * w;
				}
				return 1.f - Marche(tolerance, tolerance + doux + 1e-4f, math::NkSqrt(d / 3.f));
			}
			bool Reference(const char *texte, float32 lin[3], float32 vu[3], NkString &err) {
				if (!NkTexLireCouleur(texte, lin)) {
					err = NkString("couleur illisible : ") + NkString(texte);
					return false;
				}
				for (int32 q = 0; q < 3; ++q)
					vu[q] = NkTexVersSRGB(lin[q]);
				return true;
			}

			bool Remplacer(const Vue &e, float32, NkTexImage *o, NkString &err) {
				float32 de[3], vu[3], par[3], inutile[3];
				if (!Reference(e.t[0], de, vu, err) || !Reference(e.t[1], par, inutile, err))
					return false;
				const float32 tol = e.r[2], doux = e.r[3], ld = Lum(de) > 0.002f ? Lum(de) : 0.002f;
				const int32 T = e.taille;
				o[1].Creer(T, T, 1);
				ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Canal(0, x, y, 0), e.Canal(0, x, y, 1), e.Canal(0, x, y, 2)};
					const float32 m = Ressemble(c, vu, tol, doux), ombre = Borne(Lum(c) / ld, 0.f, 4.f); // l'ombre et la lumiere restent
					for (int32 q = 0; q < 3; ++q)
						p[q] = Melange(c[q], Borne(par[q] * ombre, 0.f, 1.f), m);
					o[1].px[(usize)(y * T + x)] = m;
				});
				return true;
			}

			bool MasqueCouleur(const Vue &e, float32, NkTexImage *o, NkString &err) {
				float32 lin[3], vu[3];
				if (!Reference(e.t[0], lin, vu, err))
					return false;
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Canal(0, x, y, 0), e.Canal(0, x, y, 1), e.Canal(0, x, y, 2)};
					p[0] = Ressemble(c, vu, e.r[1], e.r[2]);
				});
				return true;
			}

			bool Contraste(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 k = e.r[0], l = e.r[1], pivot = e.r[2];
				ParPixelComme(e, o[0], [&](int32 x, int32 y, float32, float32, float32 *p, int32 n) {
					for (int32 q = 0; q < n; ++q)
						p[q] = Lineaire((Vu(e.Canal(0, x, y, q), n) - pivot) * k + pivot + l, n);
				});
				return true;
			}

			bool Accorder(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 T = e.taille;
				float32 m[2][3], s[2][3];
				for (uint32 k = 0; k < 2; ++k) // la moyenne et l'etalement de chaque image
					for (int32 q = 0; q < 3; ++q) {
						float64 a = 0.0, b = 0.0;
						for (int32 y = 0; y < T; ++y)
							for (int32 x = 0; x < T; ++x) {
								const float64 c = e.Canal(k, x, y, q);
								a += c;
								b += c * c;
							}
						a /= (float64)T * T;
						b = b / ((float64)T * T) - a * a;
						m[k][q] = (float32)a;
						s[k][q] = math::NkSqrt(b > 0.0 ? (float32)b : 0.f);
					}
				ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					for (int32 q = 0; q < 3; ++q) {
						const float32 c = e.Canal(0, x, y, q), g = s[0][q] > 1e-4f ? Borne(s[1][q] / s[0][q], 0.f, 4.f) : 1.f;
						p[q] = Borne(Melange(c, (c - m[0][q]) * g + m[1][q], e.r[0]), 0.f, 1.f);
					}
				});
				return true;
			}

			bool CouleursAlea(const Vue &e, float32, NkTexImage *o, NkString &err) {
				NkVector<NkTexArret> ar;
				if (!NkTexLireRampe(e.t[0], ar, &err))
					return false;
				const bool fondu = e.Entier(1) == 1;
				const int32 n = (int32)ar.Size();
				const float32 nuance = e.r[2], tirage = 0.618034f * (float32)e.Graine(3);
				ParPixel(o[0], e.taille, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 id = e.Gris(0, x, y), t = Tire(id, 3.7f, tirage), clair = 1.f + nuance * (Tire(id, 8.3f, 0.37f + tirage) - 0.5f);
					const float32 w = fondu ? t * (float32)(n - 1) : Borne(t * (float32)n, 0.f, (float32)n - 0.001f);
					const int32 k = (int32)w;
					const NkTexArret &a = ar[(usize)k], &b = ar[(usize)(k + 1 < n ? k + 1 : k)];
					for (int32 q = 0; q < 3; ++q)
						p[q] = Borne(clair * (fondu ? Melange(a.c[q], b.c[q], w - (float32)k) : a.c[q]), 0.f, 1.f);
				});
				return true;
			}

			bool Paliers(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 k = e.r[0];
				ParPixelComme(e, o[0], [&](int32 x, int32 y, float32, float32, float32 *p, int32 n) {
					for (int32 q = 0; q < n; ++q)
						p[q] = Lineaire(Borne(math::NkFloor(Vu(e.Canal(0, x, y, q), n) * k), 0.f, k - 1.f) / (k - 1.f), n);
				});
				return true;
			}

			bool Balance(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 f[3] = {1.f + 0.4f * e.r[0], 1.f - 0.4f * e.r[1], 1.f - 0.4f * e.r[0]}, ombres = e.r[2], claires = e.r[3];
				ParPixel(o[0], e.taille, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Canal(0, x, y, 0), e.Canal(0, x, y, 1), e.Canal(0, x, y, 2)};
					const float32 d[3] = {c[0] * f[0], c[1] * f[1], c[2] * f[2]}, l = Lum(d), k = l > 1e-6f ? Lum(c) / l : 1.f; // la meme lumiere
					for (int32 q = 0; q < 3; ++q) {
						const float32 s = Vu(d[q] * k, 3);
						p[q] = Lineaire(s + 0.5f * ombres * (1.f - s) * (1.f - s) + 0.5f * claires * s * s, 3);
					}
				});
				return true;
			}

			bool VarierCouleur(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 tirage = 0.618034f * (float32)e.Graine(3);
				ParPixel(o[0], e.taille, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Canal(0, x, y, 0), e.Canal(0, x, y, 1), e.Canal(0, x, y, 2)}, id = e.Gris(1, x, y);
					NkTexTeinter(c, 2.f * e.r[0] * (Tire(id, 3.7f, tirage) - 0.5f), 1.f + 2.f * e.r[1] * (Tire(id, 5.3f, 0.37f + tirage) - 0.5f), 1.f + 2.f * e.r[2] * (Tire(id, 8.3f, 0.71f + tirage) - 0.5f), p);
				});
				return true;
			}

			bool GrisDe(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0);
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 c[3] = {e.Canal(0, x, y, 0), e.Canal(0, x, y, 1), e.Canal(0, x, y, 2)};
					const float32 a = c[0] > c[1] ? c[0] : c[1], b = c[0] < c[1] ? c[0] : c[1], mx = a > c[2] ? a : c[2], mn = b < c[2] ? b : c[2], d = mx - mn;
					switch (genre) {
						case 1: p[0] = (c[0] + c[1] + c[2]) / 3.f; break;
						case 2: p[0] = mx; break;
						case 3: p[0] = mn; break;
						case 4: p[0] = mx > 0.f ? d / mx : 0.f; break;
						case 5: // la teinte : 0 rouge, un tiers vert, deux tiers bleu
							p[0] = d <= 0.f ? 0.f : Frac((mx == c[0] ? (c[1] - c[2]) / d : mx == c[1] ? 2.f + (c[2] - c[0]) / d : 4.f + (c[0] - c[1]) / d) / 6.f + 1.f);
							break;
						default: p[0] = Lum(c); break;
					}
				});
				return true;
			}

#define NK_GRAINE {"graine", G::NK_ENTIER, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
#define NK_COULEURS {{"couleur", true, 0.5f}}, 0
			const NkTexNature kCouleur[] = {
				{"remplacer", "Remplacer une couleur", "Couleur", "Change une couleur en une autre, en gardant les ombres : repeindre un mur, changer un fil.", "replace_color|changer_couleur|substituer|repeindre", NK_COULEURS, {{"couleur", true}, {"masque"}}, 0,
				 {{"de", G::NK_COULEUR, 0.f, 1.f, 0.f, "#2f7a43", "la couleur à chercher"}, {"par", G::NK_COULEUR, 0.f, 1.f, 0.f, "#b03a2e", "celle qui la remplace"},
				  {"tolerance", G::NK_REEL, 0.f, 1.f, 0.15f, nullptr, "jusqu'où une couleur voisine compte"}, {"douceur", G::NK_REEL, 0.f, 1.f, 0.1f, nullptr, "passage progressif au bord"}}, 0, Remplacer},
				{"masque_couleur", "Choisir par la couleur", "Couleur", "Blanc là où l'image a cette couleur, noir ailleurs.", "color_to_mask|selectionner_couleur|chroma|color_key", NK_COULEURS, {{"masque"}}, 0,
				 {{"cherchee", G::NK_COULEUR, 0.f, 1.f, 0.f, "#2f7a43", "la couleur à chercher"}, {"tolerance", G::NK_REEL, 0.f, 1.f, 0.15f, nullptr, "jusqu'où une couleur voisine compte"}, {"douceur", G::NK_REEL, 0.f, 1.f, 0.1f, nullptr, "passage progressif au bord"}}, 0, MasqueCouleur},
				{"contraste", "Contraste et lumière", "Couleur", "Écarte ou rapproche les clairs et les sombres, et éclaircit.", "contrast|brightness|eclaircir_tout|luminosite_contraste", {{"entree", true, 0.5f}}, 0, {{"sortie", true}}, 0,
				 {{"contraste", G::NK_REEL, 0.f, 8.f, 1.5f, nullptr, "1 inchangé, 0 tout gris"}, {"lumiere", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "plus clair ou plus sombre"}, {"milieu", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "le gris qui ne bouge pas"}}, 0, Contraste},
				{"accorder", "Accorder à une image", "Couleur", "Donne à une image l'ambiance d'une autre : mêmes couleurs moyennes, même contraste.", "color_match|match|ambiance|harmoniser", {{"couleur", true, 0.5f}, {"modele", true, 0.5f}}, 0, {{"couleur", true}}, 0,
				 {{"force", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "0 inchangé, 1 tout à fait accordé"}}, 0, Accorder},
				{"couleurs_alea", "Une couleur par élément", "Couleur", "Tire dans une palette la couleur de chaque brique, pierre ou fil, d'après son gris d'identité.", "random_color|palette|random_palette|colorer_par_identite", {{"identite", false, 0.5f}}, 0, {{"couleur", true}}, 0,
				 {{"palette", G::NK_RAMPE, 0.f, 1.f, 0.f, "0 #7a2f22; 0.25 #c9782f; 0.5 #e5c46a; 0.75 #2f6b5e; 1 #23314f", "les couleurs à tirer"}, {"choix", G::NK_CHOIX, 0.f, 1.f, 0.f, "nettes|melangees", "les couleurs de la palette, ou tous leurs mélanges"},
				  {"nuance", G::NK_REEL, 0.f, 1.f, 0.15f, nullptr, "chacun un peu plus clair ou plus sombre"}, NK_GRAINE}, 0, CouleursAlea},
				{"paliers", "Paliers de couleur", "Couleur", "Réduit une image à quelques tons en aplats : affiche, sérigraphie, batik.", "posterize|posteriser|aplats|serigraphie|batik", {{"entree", true, 0.5f}}, 0, {{"sortie", true}}, 0,
				 {{"tons", G::NK_ENTIER, 2.f, 64.f, 4.f, nullptr, "combien de tons par couleur"}}, 0, Paliers},
				{"balance", "Balance des couleurs", "Couleur", "Réchauffe ou refroidit une image, ouvre les ombres, calme les clairs.", "color_balance|temperature|white_balance|chaud|froid", NK_COULEURS, {{"couleur", true}}, 0,
				 {{"chaleur", G::NK_REEL, -1.f, 1.f, 0.3f, nullptr, "négatif froid, positif chaud"}, {"rose", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "négatif vert, positif rose"},
				  {"ombres", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "ouvrir ou boucher les sombres"}, {"clairs", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "pousser ou calmer les clairs"}}, 0, Balance},
				{"varier_couleur", "Varier chaque élément", "Couleur", "Décale un peu la teinte, la force et la lumière de chaque brique, lame ou feuille.", "color_variation|variation|varier|nuancer|hsl_random", {{"couleur", true, 0.5f}, {"identite", false, 0.5f}}, 0, {{"couleur", true}}, 0,
				 {{"teinte", G::NK_REEL, 0.f, 180.f, 10.f, nullptr, "écart de teinte le plus grand, en degrés"}, {"saturation", G::NK_REEL, 0.f, 1.f, 0.15f, nullptr, "écart de force de la couleur"}, {"lumiere", G::NK_REEL, 0.f, 1.f, 0.2f, nullptr, "écart de lumière"}, NK_GRAINE}, 0, VarierCouleur},
				{"vers_gris", "Couleur vers gris", "Couleur", "Tire un gris d'une couleur : sa lumière, sa force, sa teinte.", "desaturate|grayscale|noir_et_blanc|rgb_to_bw|luminance", NK_COULEURS, {{"valeur"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "lumiere|moyenne|plus_clair|plus_sombre|saturation|teinte", "ce qu'on lit dans la couleur"}}, 0, GrisDe},
			};
#undef NK_GRAINE
#undef NK_COULEURS
		} // namespace

		const NkTexNature *NkTexNoeudsCouleur(uint32 &n) {
			n = (uint32)(sizeof(kCouleur) / sizeof(kCouleur[0]));
			return kCouleur;
		}

	} // namespace textures
} // namespace nkentseu
