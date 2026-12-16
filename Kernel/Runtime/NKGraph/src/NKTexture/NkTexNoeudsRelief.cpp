// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexNoeudsRelief.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « RELIEF » (16/12/2026) : ce qui se lit dans une hauteur (creux, cretes, ombre, pente, usure) et ce qui en
// fabrique une (biseau, terrasses, zones remplies). Regles du fichier : voir NkTexInterne.h.
// Une « hauteur de relief » se dit en fraction de tuile : l'ombre ne depend ni des points ni de la taille reelle.

#include "NKTexture/NkTexInterne.h"

namespace nkentseu {
	namespace textures {

		namespace texcalcul {
			void FlouGris(const Vue &e, uint32 k, float32 sigma, NkTexImage &o) {
				const SansMasque tout;
				const int32 T = e.taille;
				const float32 s = sigma * (float32)T;
				int32 R = (int32)(3.f * s + 0.999f);
				R = R > T / 2 ? T / 2 : R;
				NkVector<float32> w;
				w.Resize((usize)(R + 1));
				float32 somme = 0.f;
				for (int32 i = 0; i <= R; ++i) {
					w[(usize)i] = s > 0.f ? math::NkExp(-(float32)(i * i) / (2.f * s * s)) : 1.f;
					somme += (i ? 2.f : 1.f) * w[(usize)i];
				}
				NkTexImage t;
				ParPixel(t, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					p[0] = w[0] * e.Gris(k, x, y);
					for (int32 i = 1; i <= R; ++i)
						p[0] += w[(usize)i] * (e.Gris(k, (x + i) % T, y) + e.Gris(k, (x + T - i) % T, y));
				});
				ParPixel(o, T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					float32 q = w[0] * t.Gris(x, y);
					for (int32 i = 1; i <= R; ++i)
						q += w[(usize)i] * (t.Gris(x, (y + i) % T) + t.Gris(x, (y + T - i) % T));
					p[0] = q / (somme * somme);
				});
			}
		} // namespace texcalcul
		using namespace texcalcul;

		namespace {
			using G = NkTexGenre;
			constexpr float32 kTour = 2.f * kPi;

			/// De combien un point depasse ses voisins, a `r` et a la moitie de `r` : positif sur une arete, negatif dans un creux.
			float32 Bosse(const Vue &e, float32 u, float32 v, float32 r) {
				float32 s = 0.f;
				for (int32 k = 0; k < 16; ++k) {
					const float32 t = kTour * (float32)k / 16.f, q = k & 1 ? r : 0.5f * r;
					s += e.LireGris(0, u + q * math::NkCos(t), v + q * math::NkSin(t));
				}
				return e.LireGris(0, u, v) - s / 16.f;
			}
			/// La pente en un point, par tuile parcourue (mesuree sur un 256e de tuile : la meme a toutes les tailles).
			inline void Pente2(const Vue &e, float32 u, float32 v, float32 &gx, float32 &gy) {
				constexpr float32 h = 1.f / 256.f;
				gx = (e.LireGris(0, u + h, v) - e.LireGris(0, u - h, v)) / (2.f * h);
				gy = (e.LireGris(0, u, v + h) - e.LireGris(0, u, v - h)) / (2.f * h);
			}

			bool Courbure(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 r = e.r[0], f = e.r[1];
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 c = f * Bosse(e, u, v, r);
					s[0] = Borne(0.5f + 0.5f * c, 0.f, 1.f);
					s[1] = Borne(c, 0.f, 1.f);
					s[2] = Borne(-c, 0.f, 1.f);
				});
				return true;
			}

			bool Occlusion(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 r = e.r[0], haut = e.r[1], f = e.r[2];
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 h = e.LireGris(0, u, v);
					float32 ferme = 0.f;
					for (int32 k = 0; k < 12; ++k) { // dans chaque direction, l'horizon le plus haut cache une part du ciel
						const float32 t = kTour * ((float32)k + 0.5f) / 12.f, c = math::NkCos(t), z = math::NkSin(t);
						float32 pente = 0.f;
						for (int32 i = 1; i <= 8; ++i) {
							const float32 d = r * (float32)(i * i) / 64.f, q = (e.LireGris(0, u + d * c, v + d * z) - h) * haut / d;
							pente = q > pente ? q : pente;
						}
						ferme += pente / math::NkSqrt(1.f + pente * pente) / 12.f;
					}
					s[0] = Borne(1.f - f * ferme, 0.f, 1.f);
				});
				return true;
			}

			bool UsureAretes(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 large = e.r[0], part = e.r[1], rude = e.r[2];
				const int32 N = e.Entier(3);
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 c = Borne(5.f * Bosse(e, u, v, large), 0.f, 1.f);
					const float32 b = Borne(0.5f + 0.9f * (0.6f * Pentes(u, v, N, N, g) + 0.4f * Pentes(u, v, 3 * N, 3 * N, g + 101u)), 0.f, 1.f);
					s[0] = Marche(1.f - part - 0.12f, 1.f - part + 0.12f, c * Melange(1.f, 1.6f * b, rude));
				});
				return true;
			}

			bool PenteN(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 f = e.r[0] / 16.f;
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 x, y;
					Pente2(e, u, v, x, y);
					s[0] = Borne(f * math::NkSqrt(x * x + y * y), 0.f, 1.f);
					s[1] = x == 0.f && y == 0.f ? 0.f : Frac(math::NkAtan2(-y, -x) / kTour + 1.f); // vers ou l'eau coule : 0 a droite, 0.25 en bas
				});
				return true;
			}

			bool Ombrage(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 a = e.r[0] * kPi / 180.f, z = e.r[1] * kPi / 180.f, haut = e.r[2];
				const float32 lx = math::NkCos(z) * math::NkCos(a), ly = -math::NkCos(z) * math::NkSin(a), lz = math::NkSin(z);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 x, y;
					Pente2(e, u, v, x, y);
					x *= haut;
					y *= haut;
					s[0] = Borne((lz - x * lx - y * ly) / math::NkSqrt(1.f + x * x + y * y), 0.f, 1.f);
				});
				return true;
			}

			bool Biseau(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 large = e.r[0];
				const int32 profil = e.Entier(2);
				NkTexImage d;
				Distances(e, 0, e.r[1], true, large, d);
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 t = Borne(d.Gris(x, y) / large, 0.f, 1.f);
					p[0] = profil == 1 ? math::NkSqrt(1.f - (1.f - t) * (1.f - t)) : profil == 2 ? t * t : profil == 3 ? Marche(0.f, 1.f, t) : t;
				});
				return true;
			}

			bool NormaleDetail(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 f = e.r[0];
				ParPixel(o[0], e.taille, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					float32 s[2] = {0.f, 0.f};
					for (uint32 k = 0; k < 2; ++k)
						if (e.in[k]) { // une normale se lit comme une pente : deux reliefs l'un sur l'autre ajoutent leurs pentes
							const float32 z = 2.f * e.Canal(k, x, y, 2) - 1.f, m = (k ? f : 1.f) / (z > 0.05f ? z : 0.05f);
							s[0] += (2.f * e.Canal(k, x, y, 0) - 1.f) * m;
							s[1] += (2.f * e.Canal(k, x, y, 1) - 1.f) * m;
						}
					const float32 l = math::NkSqrt(s[0] * s[0] + s[1] * s[1] + 1.f);
					p[0] = 0.5f + 0.5f * s[0] / l;
					p[1] = 0.5f + 0.5f * s[1] / l;
					p[2] = 0.5f + 0.5f / l;
				});
				return true;
			}

			bool Terrasses(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 n = e.r[0], doux = e.r[1];
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 t = Borne(e.LireGris(0, u, v), 0.f, 1.f) * n, m = math::NkFloor(t);
					s[0] = Borne((m + (doux > 0.f ? Marche(1.f - doux, 1.f, t - m) : 0.f)) / n, 0.f, 1.f);
					s[1] = Borne(m / (n - 1.f), 0.f, 1.f);
				});
				return true;
			}

			bool Remplir(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 T = e.taille;
				const float32 seuil = e.r[0], pente = e.r[1];
				const float32 tirage = 0.618034f * (float32)e.Graine(2);
				NkVector<int32> chef; // chaque point connait un point de sa zone, plus petit que lui ; -1 : hors de toute zone
				chef.Resize((usize)(T * T), -1);
				auto Tete = [&](int32 i) {
					while (chef[(usize)i] != i) {
						chef[(usize)i] = chef[(usize)chef[(usize)i]];
						i = chef[(usize)i];
					}
					return i;
				};
				auto Unir = [&](int32 a, int32 b) {
					if (chef[(usize)a] < 0 || chef[(usize)b] < 0)
						return;
					a = Tete(a);
					b = Tete(b);
					chef[(usize)(a > b ? a : b)] = a > b ? b : a;
				};
				for (int32 i = 0; i < T * T; ++i)
					chef[(usize)i] = e.Gris(0, i % T, i / T) >= seuil ? i : -1;
				for (int32 y = 0; y < T; ++y)
					for (int32 x = 0; x < T; ++x) { // la tuile suivante compte : une zone coupee par le bord n'en fait qu'une
						Unir(y * T + x, y * T + (x + 1) % T);
						Unir(y * T + x, ((y + 1) % T) * T + x);
					}
				struct Zone {
						float64 cx = 0.0, sx = 0.0, cy = 0.0, sy = 0.0;
						int32 n = 0;
				};
				NkVector<Zone> z;
				z.Resize((usize)(T * T));
				NkVector<float32> co, si;
				co.Resize((usize)T);
				si.Resize((usize)T);
				for (int32 i = 0; i < T; ++i) {
					co[(usize)i] = math::NkCos(kTour * ((float32)i + 0.5f) / (float32)T);
					si[(usize)i] = math::NkSin(kTour * ((float32)i + 0.5f) / (float32)T);
				}
				for (int32 i = 0; i < T * T; ++i)
					if (chef[(usize)i] >= 0) {
						chef[(usize)i] = Tete(i);
						Zone &q = z[(usize)chef[(usize)i]];
						q.cx += co[(usize)(i % T)];
						q.sx += si[(usize)(i % T)];
						q.cy += co[(usize)(i / T)];
						q.sy += si[(usize)(i / T)];
						++q.n;
					}
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const int32 c = chef[(usize)((int32)(v * (float32)T) * T + (int32)(u * (float32)T))];
					if (c < 0)
						return;
					// son gris vient de son CENTRE, sans a-coup : la meme zone garde (presque) le meme gris a toutes les tailles
					const Zone &q = z[(usize)c];
					const float32 mx = math::NkAtan2((float32)q.sx, (float32)q.cx) / kTour, my = math::NkAtan2((float32)q.sy, (float32)q.cy) / kTour;
					auto Tire = [&](float32 a, float32 b, float32 d) { return 1.f - Absolu(2.f * Frac(a * mx + b * my + d + tirage) - 1.f); };
					const float32 cote = math::NkSqrt((float32)q.n) / (float32)T, t = kTour * Tire(5.f, 11.f, 0.3f);
					const float32 dx = Frac(u - mx + 0.5f) - 0.5f, dy = Frac(v - my + 0.5f) - 0.5f;
					s[0] = Tire(13.f, 17.f, 0.f);
					s[1] = Borne(cote, 0.f, 1.f);
					s[2] = Borne(0.5f + pente * (dx * math::NkCos(t) + dy * math::NkSin(t)) / cote, 0.f, 1.f);
				});
				return true;
			}

			bool PasseHaut(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 f = e.r[1];
				NkTexImage b;
				FlouGris(e, 0, e.r[0], b);
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = Borne(0.5f + f * (e.Gris(0, x, y) - b.Gris(x, y)), 0.f, 1.f); });
				return true;
			}

#define NK_GRAINE {"graine", G::NK_ENTIER, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
#define NK_HAUTEUR {{"hauteur", false, 0.5f}}, 0
			const NkTexNature kRelief[] = {
				{"courbure", "Courbure", "Relief", "Sépare les arêtes des creux d'un relief : où ça s'use, où ça s'encrasse.", "curvature|aretes|creux|cavite|edge", NK_HAUTEUR, {{"courbure"}, {"aretes"}, {"creux"}}, 0,
				 {{"rayon", G::NK_REEL, 0.001f, 0.2f, 0.02f, nullptr, "taille des arêtes cherchées, en fraction de la tuile"}, {"force", G::NK_REEL, 0.f, 40.f, 6.f, nullptr, "plus de contraste"}}, 0, Courbure},
				{"occlusion", "Ombre des creux", "Relief", "Assombrit ce que le relief cache au ciel : fentes, joints, dessous des pierres.", "ao|ambient_occlusion|ombre_des_creux|creux_sombres", NK_HAUTEUR, {{"occlusion"}}, 0,
				 {{"rayon", G::NK_REEL, 0.005f, 0.5f, 0.1f, nullptr, "jusqu'où un voisin fait de l'ombre"}, {"relief", G::NK_REEL, 0.f, 1.f, 0.1f, nullptr, "hauteur du relief, en fraction de la tuile"}, {"force", G::NK_REEL, 0.f, 3.f, 1.f, nullptr, "ombre plus ou moins marquée"}}, 0, Occlusion},
				{"usure_aretes", "Arêtes usées", "Relief", "Trouve les arêtes frottées d'un relief, irrégulières comme en vrai : peinture partie, métal nu.", "edge_wear|usure|eraflures|bords_uses|wear", NK_HAUTEUR, {{"masque"}}, 0,
				 {{"largeur", G::NK_REEL, 0.001f, 0.2f, 0.03f, nullptr, "largeur de l'usure"}, {"quantite", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "0 neuf, 1 très usé"}, {"rudesse", G::NK_REEL, 0.f, 1.f, 0.8f, nullptr, "0 un bord régulier, 1 des éclats"},
				  {"echelle", G::NK_ENTIER, 1.f, 128.f, 16.f, nullptr, "grand = de petits éclats"}, NK_GRAINE}, 0, UsureAretes},
				{"pente", "Pente", "Relief", "Dit où le relief est raide, et vers où l'eau coulerait.", "slope|steepness|inclinaison|raideur|direction", NK_HAUTEUR, {{"raideur"}, {"direction"}}, 0,
				 {{"force", G::NK_REEL, 0.f, 20.f, 2.f, nullptr, "plus grand : une petite pente compte déjà"}}, 0, PenteN},
				{"ombrage", "Éclairer le relief", "Relief", "Éclaire une hauteur de côté, en gris : donne du volume à un dessin plat.", "hillshade|light|eclairage|shading|relief_eclaire", NK_HAUTEUR, {{"lumiere"}}, 0,
				 {{"angle", G::NK_REEL, -180.f, 180.f, 135.f, nullptr, "d'où vient la lumière : 0 à droite, 90 en haut"}, {"elevation", G::NK_REEL, 0.f, 90.f, 45.f, nullptr, "0 rasante, 90 d'en haut"}, {"relief", G::NK_REEL, 0.f, 1.f, 0.08f, nullptr, "hauteur du relief, en fraction de la tuile"}}, 0, Ombrage},
				{"biseau", "Biseau", "Relief", "Donne de l'épaisseur à une forme plate : le bord monte, le milieu reste à plat.", "bevel|chanfrein|arrondi|embosser|emboss", {{"entree", false, 0.f}}, 0, {{"hauteur"}}, 0,
				 {{"largeur", G::NK_REEL, 0.002f, 0.5f, 0.05f, nullptr, "largeur du bord, en fraction de la tuile"}, {"seuil", G::NK_REEL, 0.01f, 1.f, 0.5f, nullptr, "à partir de quel gris on est dans la forme"}, {"profil", G::NK_CHOIX, 0.f, 1.f, 0.f, "droit|rond|creuse|doux", "la coupe du bord"}}, 0, Biseau},
				{"normale_detail", "Ajouter un détail de relief", "Relief", "Pose un relief fin (tissu, grain) sur un grand relief, sans écraser ni l'un ni l'autre.", "normal_blend|combine_normals|detail_normal|normales", {{"normale", true, 0.5f}, {"detail", true, 0.5f}}, 0, {{"normale", true}}, 0,
				 {{"force", G::NK_REEL, 0.f, 4.f, 1.f, nullptr, "force du détail"}}, 0, NormaleDetail},
				{"terrasses", "Terrasses", "Relief", "Coupe une pente en marches : rizières, falaise, carton, écorce.", "terrace|marches|escalier|gradins|steps", NK_HAUTEUR, {{"hauteur"}, {"identite"}}, 0,
				 {{"marches", G::NK_ENTIER, 2.f, 64.f, 6.f, nullptr, "combien de marches"}, {"douceur", G::NK_REEL, 0.f, 1.f, 0.3f, nullptr, "0 des marches nettes, 1 des pentes"}}, 0, Terrasses},
				{"remplir", "Remplir les zones", "Relief", "Donne à chaque tache blanche séparée son propre gris, sa taille et sa pente : pierres, îles, éclats.", "flood_fill|zones|iles|regions|segmenter", {{"entree", false, 0.f}}, 0, {{"identite"}, {"taille"}, {"pente"}}, 0,
				 {{"seuil", G::NK_REEL, 0.01f, 1.f, 0.5f, nullptr, "à partir de quel gris on est dans une zone"}, {"pencher", G::NK_REEL, 0.f, 2.f, 0.6f, nullptr, "force de la pente de chaque zone"}, NK_GRAINE}, 0, Remplir},
				{"passe_haut", "Garder le détail", "Relief", "Retire les grandes ombres et garde les petits détails : une photo ou un relief devient régulier.", "high_pass|highpass|aplanir|egaliser|details", {{"entree", false, 0.5f}}, 0, {{"valeur"}}, 0,
				 {{"rayon", G::NK_REEL, 0.002f, 0.2f, 0.04f, nullptr, "tout ce qui est plus grand s'efface"}, {"force", G::NK_REEL, 0.f, 8.f, 1.5f, nullptr, "contraste du détail gardé"}}, 0, PasseHaut},
			};
#undef NK_GRAINE
#undef NK_HAUTEUR
		} // namespace

		const NkTexNature *NkTexNoeudsRelief(uint32 &n) {
			n = (uint32)(sizeof(kRelief) / sizeof(kRelief[0]));
			return kRelief;
		}

	} // namespace textures
} // namespace nkentseu
