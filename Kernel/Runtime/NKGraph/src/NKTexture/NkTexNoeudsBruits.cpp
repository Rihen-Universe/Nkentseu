// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexNoeudsBruits.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « BRUITS » (16/12/2026) : ce que la nature dessine au hasard (cretes, cristaux, craquelures, fibres, vagues,
// veines, labyrinthes, grain, eclaboussures, strates). Regles du fichier : voir NkTexInterne.h.
// Une onde se raccorde quand elle fait un nombre ENTIER de tours sur la tuile, dans les deux sens : `Ondes` y veille.

#include "NKTexture/NkTexInterne.h"

namespace nkentseu {
	namespace textures {

		using namespace texcalcul;

		namespace {
			using G = NkTexGenre;
			constexpr float32 kTour = 2.f * kPi;

			bool Cretes(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0), n = e.Entier(1), oct = e.Entier(2);
				const float32 net = 1.f + 3.f * e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 somme = 0.f, tot = 0.f, amp = 0.5f, avant = 1.f;
					// un bruit de pentes, un peu deplace par un autre ; chaque taille part d'un autre endroit de la tuile
					const float32 d = 0.35f / (float32)n, du = d * Pentes(u, v, n, n, g + 71u), dv = d * Pentes(u, v, n, n, g + 83u);
					for (int32 k = 0; k < oct; ++k) {
						const float32 a = Borne(1.3f * Absolu(Pentes(u + du + Alea(k, 1, g), v + dv + Alea(k, 2, g), n << k, n << k, g + 101u * (uint32)k)), 0.f, 1.f);
						const float32 q = math::NkPow(genre == 0 ? 1.f - a : a, genre == 2 ? 1.f : net);
						somme += amp * q * (genre == 0 ? avant : 1.f); // une crete porte le detail, une vallee reste lisse
						tot += amp;
						avant = q;
						amp *= 0.5f;
					}
					s[0] = somme / tot;
				});
				return true;
			}

			/// La cellule la plus proche, et la distance a son bord (la mediatrice), en largeurs de case.
			void Cellule(float32 x, float32 y, int32 N, float32 des, uint32 g, int32 &ix, int32 &iy, float32 &rx, float32 &ry, float32 &bord) {
				const int32 i0 = Plancher(x), j0 = Plancher(y);
				const float32 base = 0.5f - 0.5f * des;
				auto Vers = [&](int32 i, int32 j, float32 &dx, float32 &dy) {
					const int32 a = Mod(i, N), b = Mod(j, N);
					dx = (float32)i + base + des * Alea(a, b, g) - x;
					dy = (float32)j + base + des * Alea(a, b, g + 7u) - y;
				};
				float32 mieux = 1e9f;
				int32 mi = 0, mj = 0;
				for (int32 j = j0 - 1; j <= j0 + 1; ++j)
					for (int32 i = i0 - 1; i <= i0 + 1; ++i) {
						float32 dx, dy;
						Vers(i, j, dx, dy);
						if (dx * dx + dy * dy < mieux) {
							mieux = dx * dx + dy * dy;
							rx = dx;
							ry = dy;
							mi = i;
							mj = j;
						}
					}
				bord = 1e9f;
				for (int32 j = mj - 2; j <= mj + 2; ++j)
					for (int32 i = mi - 2; i <= mi + 2; ++i) {
						if (i == mi && j == mj)
							continue;
						float32 dx, dy;
						Vers(i, j, dx, dy);
						const float32 ex = dx - rx, ey = dy - ry, l = math::NkSqrt(ex * ex + ey * ey);
						if (l > 1e-5f) {
							const float32 q = (0.5f * (dx + rx) * ex + 0.5f * (dy + ry) * ey) / l;
							bord = q < bord ? q : bord;
						}
					}
				ix = Mod(mi, N);
				iy = Mod(mj, N);
			}

			bool Facettes(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0), N = e.Entier(1);
				const float32 des = e.r[2], pente = e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					int32 a = 0, b = 0;
					float32 rx = 0.f, ry = 0.f, bord = 0.f;
					Cellule(u * (float32)N, v * (float32)N, N, des, g, a, b, rx, ry, bord);
					if (genre == 0) { // un cristal : un plan penche au hasard
						const float32 t = kTour * Alea(a, b, g + 11u);
						s[0] = Borne(0.35f + 0.3f * Alea(a, b, g + 12u) + pente * 0.5f * (rx * math::NkCos(t) + ry * math::NkSin(t)), 0.f, 1.f);
					} else if (genre == 1) // un coup de marteau : un creux rond
						s[0] = Borne(1.f - pente + pente * 1.4f * (rx * rx + ry * ry), 0.f, 1.f);
					else // une pierre taillee : le milieu plat, les bords abattus
						s[0] = Borne(bord / (0.02f + 0.5f * pente), 0.f, 1.f) * (0.75f + 0.25f * Alea(a, b, g + 12u));
					s[1] = Alea(a, b, g + 6u);
					s[2] = Borne(bord * 2.f, 0.f, 1.f);
				});
				return true;
			}

			bool Craquelures(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Entier(0), niveaux = e.Entier(2);
				const float32 large = e.r[1], tordu = e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					s[2] = 1.f;
					for (int32 l = 0; l < niveaux; ++l) {
						const int32 n = N << l;
						const uint32 gl = g + 211u * (uint32)l;
						const float32 x = u * (float32)n + tordu * 1.6f * (Fbm(u, v, 2 * n, 2 * n, 3, gl + 31u) - 0.5f);
						const float32 y = v * (float32)n + tordu * 1.6f * (Fbm(u, v, 2 * n, 2 * n, 3, gl + 47u) - 0.5f);
						int32 a = 0, b = 0;
						float32 rx = 0.f, ry = 0.f, bord = 0.f;
						Cellule(x, y, n, 1.f, gl, a, b, rx, ry, bord);
						// la largeur varie le long d'une fissure ; les fines s'arretent parfois
						const float32 w = large * (float32)N * (0.35f + 1.3f * Valeur(u, v, n, n, gl + 5u)) * (l ? Marche(0.3f, 0.6f, Valeur(u, v, N, N, gl + 9u)) : 1.f);
						const float32 f = w > 1e-5f ? 1.f - Marche(0.35f * w, w, bord < 0.f ? 0.f : bord) : 0.f, fort = f / (float32)(1 + l);
						s[0] = fort > s[0] ? fort : s[0];
						if (!l)
							s[1] = Alea(a, b, g + 6u);
						const float32 plaque = Borne(bord * 4.f, 0.f, 1.f); // le bord d'une plaque se releve
						s[2] = plaque < s[2] ? Melange(s[2], plaque, l ? 0.35f : 1.f) : s[2];
					}
				});
				return true;
			}

			bool Fibres(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 X = e.Entier(0), Y = e.Entier(1), penche = e.Entier(2);
				const float32 onde = e.r[3], densite = e.r[4];
				const uint32 g = e.Graine(5);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 w = u + (float32)penche * v + onde * 0.12f * (Fbm(u, v, 3, 3, 2, g + 77u) - 0.5f);
					for (int32 l = 0; l < 3; ++l) { // trois couches : les brins se croisent et se couvrent
						const float32 x = w * (float32)X + 0.37f * (float32)l, d = 2.f * Frac(x) - 1.f;
						const int32 i = Mod(Plancher(x), X);
						const uint32 gl = g + 57u * (uint32)l;
						const float32 y = v * (float32)Y + Alea(i, 0, gl);
						const int32 j = Plancher(y), b = Mod(j, Y);
						if (Alea(i, b, gl + 1u) >= densite)
							continue;
						const float32 t = y - (float32)j, bout = Marche(0.f, 0.12f, t) * Marche(1.f, 0.88f, t);
						const float32 q = 1.f - d * d, h = q * bout * (0.35f + 0.65f * Alea(i, b, gl + 2u));
						if (h > s[0]) {
							s[0] = h;
							s[1] = Alea(i, b, gl + 3u);
						}
					}
				});
				return true;
			}

			struct Onde {
					float32 a, b, phase, poids;
			};
			/// `n` ondes de longueur voisine : `echelle` tours sur la tuile, autour de `direction`, ecartees de `eventail`.
			float32 Ondes(Onde *w, int32 n, float32 echelle, float32 direction, float32 eventail, float32 etale, uint32 g) {
				float32 carres = 0.f;
				for (int32 k = 0; k < n; ++k) {
					const float32 t = (direction + eventail * ((n > 1 ? ((float32)k + 0.5f) / (float32)n : 0.5f) - 0.5f + 0.3f * (Alea(k, 1, g) - 0.5f) / (float32)n)) * kPi / 180.f;
					const float32 l = echelle * (1.f + etale * (Alea(k, 2, g) - 0.5f));
					w[k].a = math::NkFloor(l * math::NkCos(t) + 0.5f); // des tours entiers : le raccord
					w[k].b = math::NkFloor(l * math::NkSin(t) + 0.5f);
					if (w[k].a == 0.f && w[k].b == 0.f)
						w[k].a = 1.f;
					if (gNonPeriodique)
						w[k].a += 0.37f;
					w[k].phase = Alea(k, 3, g);
					w[k].poids = 0.5f + 0.5f * Alea(k, 4, g);
					carres += w[k].poids * w[k].poids;
				}
				return math::NkSqrt(0.5f * carres); // l'ecart type de leur somme
			}

			bool Vagues(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 n = e.Entier(1);
				const float32 crete = e.r[4];
				Onde w[24];
				Ondes(w, n, e.r[0], e.r[2], e.r[3], 0.5f, e.Graine(5));
				float32 tot = 0.f;
				for (int32 k = 0; k < n; ++k)
					tot += w[k].poids;
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					for (int32 k = 0; k < n; ++k) {
						const float32 q = kTour * (w[k].a * u + w[k].b * v + w[k].phase);
						const float32 rond = 0.5f + 0.5f * math::NkSin(q), pointe = 1.f - Absolu(math::NkSin(0.5f * q)); // la houle, ou la crete
						s[0] += w[k].poids * Melange(rond, pointe, crete);
					}
					s[0] /= tot;
				});
				return true;
			}

			bool Veines(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Entier(0), oct = e.Entier(2), couches = e.Entier(3);
				const float32 large = 0.5f * e.r[1];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					for (int32 l = 0; l < couches; ++l) {
						const uint32 gl = g + 307u * (uint32)l;
						const float32 a = Absolu(Fbm(u, v, N << l, N << l, oct, gl) - 0.5f);
						const float32 w = large * (0.25f + 1.5f * Valeur(u, v, N << l, N << l, gl + 13u)); // elle s'elargit et s'amincit
						const float32 q = (1.f - Marche(0.f, w > 1e-4f ? w : 1e-4f, a)) / (float32)(1 + l);
						s[0] = q > s[0] ? q : s[0];
					}
				});
				return true;
			}

			bool Labyrinthe(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 part = e.r[1], net = e.r[2], regulier = e.r[3];
				Onde w[24];
				const float32 ecart = Ondes(w, 24, e.r[0], 0.f, 180.f * (1.f - 0.75f * regulier), 0.25f, e.Graine(4));
				const float32 seuil = (1.f - 2.f * part) * 1.6f, doux = 0.02f + 1.2f * (1.f - net);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 q = 0.f;
					for (const Onde &k : w)
						q += k.poids * math::NkCos(kTour * (k.a * u + k.b * v + k.phase));
					q /= ecart;
					s[0] = Marche(seuil - doux, seuil + doux, q);
					s[1] = Borne(0.5f + 0.25f * (q - seuil), 0.f, 1.f);
				});
				return true;
			}

			bool Grain(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0), N = e.Entier(1);
				const float32 part = e.r[2];
				const uint32 g = e.Graine(3);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const int32 x = Mod(Plancher(u * (float32)N), N), y = Mod(Plancher(v * (float32)N), N);
					const float32 a = Alea(x, y, g);
					if (genre == 0)
						s[0] = a;
					else if (genre == 1) // la cloche : surtout des gris moyens
						s[0] = 0.25f * (a + Alea(x, y, g + 1u) + Alea(x, y, g + 2u) + Alea(x, y, g + 3u));
					else if (genre == 2) // paillettes : rares, chacune son eclat
						s[0] = a < part ? 0.35f + 0.65f * Alea(x, y, g + 1u) : 0.f;
					else
						s[0] = a < 0.5f * part ? 0.f : a > 1.f - 0.5f * part ? 1.f : 0.5f;
				});
				return true;
			}

			bool Eclaboussures(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Entier(0);
				const float32 presence = e.r[1], grosse = e.r[2], dechire = e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					for (int32 l = 0; l < 3; ++l) { // de grosses gouttes, de moyennes, puis une pluie de petites
						const int32 n = N << l;
						const uint32 gl = g + 97u * (uint32)l;
						const int32 jets = l < 2 && dechire > 0.f ? 9 - 3 * l : 0; // dechire nul : des ronds, rien d'autre
						const float32 x = u * (float32)n, y = v * (float32)n;
						const int32 i0 = Plancher(x), j0 = Plancher(y);
						for (int32 j = j0 - 1; j <= j0 + 1; ++j)
							for (int32 i = i0 - 1; i <= i0 + 1; ++i) {
								const int32 a = Mod(i, n), b = Mod(j, n);
								if (Alea(a, b, gl + 1u) >= presence)
									continue;
								const float32 dx = (float32)i + 0.25f + 0.5f * Alea(a, b, gl + 2u) - x, dy = (float32)j + 0.25f + 0.5f * Alea(a, b, gl + 3u) - y;
								const float32 q = Alea(a, b, gl + 4u), r = grosse * 0.38f * (0.25f + 0.75f * q * q), d = math::NkSqrt(dx * dx + dy * dy) / r;
								const float32 loin = 1.2f / r < 3.2f ? 1.2f / r : 3.2f; // jamais plus loin que la case voisine
								if (d >= loin)
									continue;
								// la goutte principale : un rond bossele ; puis ses trainees, chacune finie par une goutte
								const float32 t = math::NkAtan2(-dy, -dx), f = kTour * Alea(a, b, gl + 5u);
								float32 h = 1.f - d + dechire * 0.06f * (math::NkSin(2.f * t + f) + math::NkSin(5.f * t + 3.f * f));
								for (int32 k = 0; k < jets; ++k) {
									const float32 z = Alea(a * 16 + k, b, gl + 6u), w = kTour * ((float32)k + 0.9f * Alea(a * 16 + k, b, gl + 7u)) / (float32)jets;
									const float32 cx = math::NkCos(w), sx = math::NkSin(w), le = (-dx * cx - dy * sx) / r, tr = Absolu(dx * sx - dy * cx) / r;
									const float32 L = 1.f + dechire * (0.15f + 1.35f * z * z), fin = 0.05f + 0.09f * Alea(a * 16 + k, b, gl + 8u);
									if (le > 0.5f && le < L) { // la trainee, large au depart, mince au bout
										const float32 e2 = (L - le) / (L - 0.5f), g2 = (0.03f + 0.2f * e2 * e2 * e2) * (dechire < 0.3f ? dechire / 0.3f : 1.f) - tr;
										h = g2 > h ? g2 : h;
									}
									const float32 p1 = fin - math::NkSqrt((le - L) * (le - L) + tr * tr);
									h = p1 > h ? p1 : h;
									const float32 L2 = L + 0.2f + 0.5f * Alea(a * 16 + k, b, gl + 9u); // une goutte detachee, plus loin
									if (L2 + fin < loin && z > 0.35f) {
										const float32 p2 = 0.7f * fin - math::NkSqrt((le - L2) * (le - L2) + tr * tr);
										h = p2 > h ? p2 : h;
									}
								}
								if (h <= 0.f)
									continue;
								const float32 m = Marche(0.f, 0.05f, h), epais = math::NkSqrt(Borne(1.f - (1.f - h) * (1.f - h), 0.f, 1.f)) * (0.5f + 0.5f * q);
								s[0] = m > s[0] ? m : s[0];
								if (epais > s[2]) {
									s[2] = epais;
									s[1] = Alea(a, b, gl);
								}
							}
					}
				});
				return true;
			}

			bool Strates(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Entier(0), large = e.Entier(3);
				const float32 inegal = 0.9f * e.r[1], onde = e.r[2];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 y = (v + onde * (Fbm(u, v, large, large, 4, g + 41u) - 0.5f)) * (float32)N;
					auto Limite = [&](int32 i) { return (float32)i + inegal * (Alea(Mod(i, N), 0, g + 2u) - 0.5f); };
					int32 i = Plancher(y);
					if (y < Limite(i))
						--i;
					else if (y >= Limite(i + 1))
						++i;
					const float32 a = Limite(i), b = Limite(i + 1), t = (y - a) / (b - a);
					s[0] = Alea(Mod(i, N), 1, g);
					s[1] = t;
					s[2] = Borne(4.f * (t < 1.f - t ? t : 1.f - t), 0.f, 1.f);
				});
				return true;
			}

#define NK_GRAINE {"graine", G::NK_ENTIER, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
			const NkTexNature kBruits[] = {
				{"cretes", "Bruit en crêtes", "Bruit", "Des crêtes ou des bosses à plusieurs tailles : montagnes, plis, écorce, mottes de terre.", "ridged|crete|montagne|billow|turbulence|plis|ecorce|mottes", {}, 0, {{"valeur"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "cretes|bosses|turbulence", "des arêtes vives, des bosses rondes, ou le mélange des deux"}, {"echelle", G::NK_ENTIER, 1.f, 256.f, 4.f, nullptr, "taches sur la tuile : grand = fin"},
				  {"octaves", G::NK_ENTIER, 1.f, 8.f, 5.f, nullptr, "niveaux de détail"}, {"nettete", G::NK_REEL, 0.f, 1.f, 0.35f, nullptr, "des crêtes plus fines, des bosses plus creusées"}, NK_GRAINE}, 0, Cretes},
				{"facettes", "Cristaux et facettes", "Bruit", "Des éclats plats, des coups de marteau ou des pierres taillées : cristal, givre, métal martelé, silex.", "cristal|cristaux|facette|martele|givre|glace|silex|taille", {}, 0,
				 {{"hauteur"}, {"identite"}, {"bords"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "cristal|martele|pierre", "un plan penché, un creux rond, ou un dessus plat aux bords abattus"}, {"echelle", G::NK_ENTIER, 1.f, 256.f, 8.f, nullptr, "facettes sur la tuile"},
				  {"desordre", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "0 grille parfaite, 1 très irrégulier"}, {"pente", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "force du relief de chaque facette"}, NK_GRAINE}, 0, Facettes},
				{"craquelures", "Craquelures", "Bruit", "De grandes fissures, puis de plus fines : terre sèche, peinture écaillée, bitume, vernis.", "fissure|fissures|crack|cracks|terre_seche|craquele|craquelure", {}, 0,
				 {{"fissures"}, {"plaques"}, {"relief"}}, 0,
				 {{"echelle", G::NK_ENTIER, 1.f, 128.f, 5.f, nullptr, "grandes plaques sur la tuile"}, {"largeur", G::NK_REEL, 0.f, 0.1f, 0.012f, nullptr, "largeur d'une grande fissure"},
				  {"niveaux", G::NK_ENTIER, 1.f, 4.f, 2.f, nullptr, "combien de tailles de fissures"}, {"tordu", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "0 des fissures droites, 1 très sinueuses"}, NK_GRAINE}, 0, Craquelures},
				{"fibres", "Fibres et brins", "Bruit", "Des brins couchés dans un sens : paille, poils, métal brossé, chaume, balai, natte.", "paille|poils|poil|brosse|chaume|herbe_seche|fourrure|hair", {}, 0, {{"hauteur"}, {"identite"}}, 0,
				 {{"brins", G::NK_ENTIER, 2.f, 1024.f, 60.f, nullptr, "brins sur la largeur"}, {"longueurs", G::NK_ENTIER, 1.f, 64.f, 3.f, nullptr, "brins bout à bout sur la hauteur : petit = long"},
				  {"pencher", G::NK_ENTIER, -8.f, 8.f, 0.f, nullptr, "0 debout, 1 en diagonale"}, {"ondulation", G::NK_REEL, 0.f, 4.f, 0.6f, nullptr, "des brins droits (0) ou qui serpentent"},
				  {"densite", G::NK_REEL, 0.f, 1.f, 0.8f, nullptr, "part des places garnies"}, NK_GRAINE}, 0, Fibres},
				{"vagues", "Vagues", "Bruit", "Des ondes qui se croisent : eau, sable ridé, dunes, tissu froissé.", "vague|eau|houle|sable|dunes|dune|water|ripples|mer", {}, 0, {{"hauteur"}}, 0,
				 {{"echelle", G::NK_ENTIER, 1.f, 128.f, 5.f, nullptr, "vagues sur la tuile"}, {"nombre", G::NK_ENTIER, 1.f, 24.f, 7.f, nullptr, "combien d'ondes se croisent : 1 régulier, 12 désordonné"},
				  {"direction", G::NK_REEL, -180.f, 180.f, 70.f, nullptr, "d'où elles viennent, en degrés"}, {"eventail", G::NK_REEL, 0.f, 180.f, 60.f, nullptr, "0 toutes dans le même sens, 180 dans tous les sens"},
				  {"crete", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "0 une houle ronde, 1 des crêtes pointues"}, NK_GRAINE}, 0, Vagues},
				{"veines", "Veines", "Bruit", "Des traits fins et sinueux : marbre, rivières, nervures, filons, rides.", "veine|marbre|filon|nervures|riviere|eclairs|marble", {}, 0, {{"veines"}}, 0,
				 {{"echelle", G::NK_ENTIER, 1.f, 128.f, 3.f, nullptr, "boucles sur la tuile"}, {"epaisseur", G::NK_REEL, 0.f, 0.5f, 0.06f, nullptr, "grosseur des veines"}, {"octaves", G::NK_ENTIER, 1.f, 8.f, 5.f, nullptr, "niveaux de détail : plus ils sont nombreux, plus elles tremblent"},
				  {"couches", G::NK_ENTIER, 1.f, 4.f, 2.f, nullptr, "de grosses veines, puis de plus fines et plus pâles"}, NK_GRAINE}, 0, Veines},
				{"labyrinthe", "Labyrinthe", "Bruit", "Des bandes qui serpentent, toutes de même largeur : corail, zébrures, peau, empreinte digitale.", "corail|zebre|zebrures|leopard|empreinte|turing|cerveau|peau", {}, 0,
				 {{"valeur"}, {"hauteur"}}, 0,
				 {{"echelle", G::NK_ENTIER, 2.f, 128.f, 12.f, nullptr, "bandes sur la tuile"}, {"part", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "part du blanc : peu, des taches ; beaucoup, des trous"},
				  {"nettete", G::NK_REEL, 0.f, 1.f, 0.8f, nullptr, "bord fondu (0) ou net (1)"}, {"regulier", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "0 dans tous les sens, 1 des bandes presque parallèles (zèbre)"}, NK_GRAINE}, 0, Labyrinthe},
				{"grain", "Grain et paillettes", "Bruit", "Un point au hasard par case : sable fin, paillettes, poivre et sel, papier.", "paillettes|poivre|sel|white_noise|poussiere|glitter|grains", {}, 0, {{"valeur"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "uniforme|cloche|paillettes|poivre_et_sel", "tous les gris ; surtout les moyens ; rares et brillants ; noir et blanc"}, {"echelle", G::NK_ENTIER, 2.f, 4096.f, 256.f, nullptr, "points sur la tuile"},
				  {"part", G::NK_REEL, 0.f, 1.f, 0.06f, nullptr, "paillettes, poivre et sel : part des points touchés"}, NK_GRAINE}, 0, Grain},
				{"eclaboussures", "Éclaboussures", "Bruit", "De grosses taches au bord déchiré et leurs gouttes : boue, peinture, rouille, moisissure, lichen.", "tache|taches|splash|gouttes|boue|moisissure|lichen|peinture", {}, 0,
				 {{"masque"}, {"identite"}, {"profil"}}, 0,
				 {{"echelle", G::NK_ENTIER, 1.f, 64.f, 4.f, nullptr, "les plus grosses taches sur la tuile"}, {"presence", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "part des places garnies"},
				  {"taille", G::NK_REEL, 0.05f, 1.f, 0.8f, nullptr, "largeur des taches"}, {"dechire", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "0 des ronds, 1 des langues"}, NK_GRAINE}, 0, Eclaboussures},
				{"strates", "Strates", "Bruit", "Des couches d'épaisseur inégale qui ondulent : roche, falaise, agate, bois, terre en coupe.", "strate|couches|falaise|agate|sediment|layers|roche", {}, 0,
				 {{"identite"}, {"position"}, {"bords"}}, 0,
				 {{"couches", G::NK_ENTIER, 1.f, 256.f, 14.f, nullptr, "couches sur la hauteur"}, {"inegal", G::NK_REEL, 0.f, 1.f, 0.7f, nullptr, "des couches égales (0) ou très différentes (1)"},
				  {"ondulation", G::NK_REEL, 0.f, 1.f, 0.15f, nullptr, "combien elles montent et descendent"}, {"echelle", G::NK_ENTIER, 1.f, 32.f, 2.f, nullptr, "ondulations sur la tuile"}, NK_GRAINE}, 0, Strates},
			};
#undef NK_GRAINE
		} // namespace

		const NkTexNature *NkTexNoeudsBruits(uint32 &n) {
			n = (uint32)(sizeof(kBruits) / sizeof(kBruits[0]));
			return kBruits;
		}

	} // namespace textures
} // namespace nkentseu
