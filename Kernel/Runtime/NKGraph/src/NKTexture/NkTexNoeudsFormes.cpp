// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexNoeudsFormes.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « FORMES ET SEMIS » (16/12/2026). Rodolf : « aussi unreal est riche en noeud pour la creation de texture y
// pense a se rapprocher pareil pour substance painter ». Chacun : sa ligne de catalogue et son calcul, ici, au processeur.
// Regles du fichier : voir NkTexInterne.h.

#include "NKTexture/NkTexInterne.h"

namespace nkentseu {
	namespace textures {

		using namespace texcalcul;

		namespace {
			using G = NkTexGenre;

			inline float32 Mini(float32 a, float32 b) {
				return a < b ? a : b;
			}
			inline float32 Maxi(float32 a, float32 b) {
				return a > b ? a : b;
			}
			/// Un nombre de rangees en quinconce : pair, sinon la derniere ne retombe pas sur la premiere.
			inline int32 Pair(int32 n) {
				return n + (n & 1);
			}
			inline float32 Rond(float32 d) { // la section d'un cylindre : 1 au milieu, 0 au bord
				return d >= 1.f || d <= -1.f ? 0.f : math::NkSqrt(1.f - d * d);
			}

			/// La case en quinconce la plus proche (hexagone : sy = 0,866 ; losange : sy = 0,5). `bord` : la distance a son
			/// bord, en largeurs de case ; `milieu` : celle du centre au bord le plus proche.
			void Quinconce(float32 x, float32 y, int32 C, int32 R, float32 sy, float32 &bord, float32 &milieu, int32 &ix, int32 &iy) {
				float32 d1 = 1e9f, cx = 0.f, cy = 0.f;
				const int32 j0 = Plancher(y), i0 = Plancher(x);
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
				bord = 1e9f;
				const float32 rx = x - cx, ry = (y - cy) * sy;
				const float32 V[6][2] = {{1.f, 0.f}, {-1.f, 0.f}, {0.5f, sy}, {-0.5f, sy}, {0.5f, -sy}, {-0.5f, -sy}};
				milieu = 1e9f;
				for (const float32(&v)[2] : V) { // la mediatrice avec chaque voisine
					const float32 l = math::NkSqrt(v[0] * v[0] + v[1] * v[1]), q = 0.5f * l - (rx * v[0] + ry * v[1]) / l;
					bord = Mini(bord, q);
					milieu = Mini(milieu, 0.5f * l);
				}
			}

			bool Pavage(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0), lame = e.Entier(5);
				int32 C = e.Entier(1), R = e.Entier(2);
				if (genre < 3)
					R = Pair(R);
				else if (genre == 3) { // une case de la trame = la largeur d'une lame ; le motif revient apres deux longueurs
					C = ((C + 2 * lame - 1) / (2 * lame)) * 2 * lame;
					R = ((R + 2 * lame - 1) / (2 * lame)) * 2 * lame;
				}
				const float32 joint = e.r[3], doux = e.r[4], pas = 1.f / (float32)(C > R ? C : R);
				const uint32 g = e.Graine(6);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, y = v * (float32)R, fx = Frac(x), fy = Frac(y);
					int32 ix = Plancher(x), iy = Plancher(y);
					float32 bord = 0.f, milieu = 0.5f;
					if (genre == 0)
						Quinconce(x, y, C, R, 0.8660254f, bord, milieu, ix, iy);
					else if (genre == 1)
						Quinconce(x, y, C, R, 0.5f, bord, milieu, ix, iy);
					else if (genre == 2) { // une trame penchee d'une demi-case par rangee, chaque case coupee en deux
						const float32 q = x - 0.5f * y, a = Frac(q), c = 1.f - a - fy;
						const bool haut = c < 0.f;
						bord = 0.8660254f * (haut ? Mini(Mini(1.f - a, 1.f - fy), -c) : Mini(Mini(a, fy), c));
						milieu = 0.2886751f;
						ix = 2 * Mod(Plancher(q), C) + (haut ? 1 : 0);
					} else if (genre == 3) { // en batons rompus
						const int32 k = ModVrai(ix - iy, 2 * lame);
						const bool couche = k < lame;
						const float32 a = couche ? (float32)k + fx : (float32)(2 * lame - 1 - k) + fy, b = couche ? fy : fx;
						bord = Mini(Mini(a, (float32)lame - a), Mini(b, 1.f - b));
						ix = couche ? Mod(ix - k, C) : Mod(ix, C) + C;
						iy = couche ? Mod(iy, R) : Mod(iy - (2 * lame - 1 - k), R);
					} else { // un octogone, et un petit carre sur la pointe a chaque coin
						const float32 dx = Mini(fx, 1.f - fx), dy = Mini(fy, 1.f - fy), c = 0.29f, q = (dx + dy - c) * 0.7071068f;
						if (q < 0.f) {
							bord = -q;
							milieu = c * 0.7071068f;
							ix = Mod(fx < 0.5f ? ix : ix + 1, C) + C;
							iy = Mod(fy < 0.5f ? iy : iy + 1, R);
						} else
							bord = Mini(Mini(dx, dy), q);
					}
					const float32 d = bord * pas; // en fraction de tuile, comme le joint
					s[0] = joint > 0.f ? Marche(0.5f * joint, 0.5f * joint + doux, d) : 1.f;
					s[1] = Alea(ix, iy, g);
					s[2] = Borne(bord / milieu, 0.f, 1.f);
				});
				return true;
			}

			bool Ecailles(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Entier(0), R = Pair(e.Entier(1)), forme = e.Entier(2);
				const float32 rec = 1.f + e.r[3], alea = e.r[4];
				const uint32 g = e.Graine(5);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, y = v * (float32)R;
					const int32 j0 = Plancher(y);
					for (int32 j = j0 - 1; j <= j0; ++j) { // la rangee du dessus couvre celle du dessous
						const float32 xd = x - 0.5f * (float32)(j & 1), t = y - (float32)j, d = 2.f * Frac(xd) - 1.f, a = Absolu(d);
						const float32 bas = rec - 0.5f * (forme == 0 ? 1.f - Rond(a) : forme == 1 ? a : 0.f);
						if (t > bas)
							continue;
						const int32 ix = Mod(Plancher(xd), C), iy = Mod(j, R);
						const float32 penche = alea * (Alea(ix, iy, g + 3u) - 0.5f);
						s[0] = Borne((0.15f + 0.75f * t / rec) * (1.f - 0.2f * a * a) + 0.3f * penche * d + 0.2f * penche, 0.f, 1.f);
						s[1] = Alea(ix, iy, g);
						s[2] = Marche(0.f, 0.08f, bas - t) * (forme == 2 ? Marche(0.f, 0.08f, 1.f - a) : 1.f);
						return;
					}
				});
				return true;
			}

			bool Pastilles(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Entier(0), profil = e.Entier(3);
				const bool quinconce = e.Entier(4) == 0;
				const int32 R = quinconce ? Pair(e.Entier(1)) : e.Entier(1);
				const float32 alea = e.r[5];
				const uint32 g = e.Graine(6);
				const float32 cx = (float32)C, cy = (float32)R, rayon = 0.5f * e.r[2] * (C > R ? 1.f / cx : 1.f / cy); // en tuile
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * cx, y = v * cy;
					const int32 j0 = Plancher(y), i0 = Plancher(x);
					for (int32 j = j0 - 1; j <= j0 + 1; ++j)
						for (int32 i = i0 - 1; i <= i0 + 1; ++i) {
							const float32 dec = quinconce && (j & 1) ? 1.f : 0.5f;
							const int32 a = Mod(i, C), b = Mod(j, R);
							const float32 r = rayon * (1.f - alea * Alea(a, b, g + 1u));
							float32 dx = ((float32)i + dec - x) / cx, dy = ((float32)j + 0.5f - y) / cy;
							if (profil == 3) { // une larme : longue et etroite, en travers de sa voisine
								const float32 p = 0.7071068f * (dx + dy), q = 0.7071068f * (dx - dy);
								const bool sens = ((a + b) & 1) != 0;
								dx = sens ? p : q;
								dy = 2.8f * (sens ? q : p);
							}
							const float32 d = math::NkSqrt(dx * dx + dy * dy) / r;
							if (d >= 1.f)
								continue;
							const float32 h = profil == 1 ? Marche(1.f, 0.8f, d) : profil == 2 ? 1.f - d : profil == 4 ? Rond((d - 0.7f) / 0.3f) : Rond(d);
							if (h > s[0]) {
								s[0] = h;
								s[2] = Alea(a, b, g);
							}
							s[1] = Maxi(s[1], Marche(1.f, 0.9f, d));
						}
				});
				return true;
			}

			bool Rosace(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0), N = e.Entier(1);
				const float32 branches = e.r[2], cercles = e.r[3], torsion = e.r[4], taille = e.r[5];
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 dx = 2.f * Frac(u * (float32)N) - 1.f, dy = 2.f * Frac(v * (float32)N) - 1.f;
					const float32 d = math::NkSqrt(dx * dx + dy * dy) / taille;
					const float32 tour = math::NkAtan2(dx, -dy) / (2.f * kPi); // 0 vers le haut, -0,5 a 0,5
					s[1] = Marche(1.f, 0.97f, d);
					if (d >= 1.f)
						return; // hors de la rosace, aucun angle : au bord de la tuile il ferait une couture
					s[2] = Frac(tour + 1.f);
					const float32 q = tour * branches + torsion * d, onde = 0.5f + 0.5f * math::NkCos(2.f * kPi * q);
					const float32 anneau = cercles > 0.f ? 0.5f - 0.5f * math::NkCos(2.f * kPi * d * cercles) : 1.f;
					if (genre == 0) // petales : leur longueur suit l'angle
						s[0] = Borne((onde * 0.75f + 0.25f - d) * 4.f, 0.f, 1.f) * (0.55f + 0.45f * anneau);
					else if (genre == 1)
						s[0] = onde * (0.4f + 0.6f * anneau);
					else if (genre == 2)
						s[0] = anneau;
					else // spirale : autant de bras que de branches, `cercles` tours
						s[0] = 0.5f + 0.5f * math::NkCos(2.f * kPi * (tour * branches + d * Maxi(cercles, 1.f)));
					s[0] *= s[1];
				});
				return true;
			}

			bool Cordage(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Entier(0);
				const float32 tours = e.r[1], brins = e.r[2], creux = e.r[3];
				const bool alterne = e.Entier(4) == 1;
				const uint32 g = e.Graine(5);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, d = 2.f * Frac(x) - 1.f, r = Rond(d);
					const int32 i = Mod(Plancher(x), C);
					const float32 angle = math::NkAtan2(d, r) / kPi; // -0,5 a 0,5 sur la face visible
					const float32 sens = alterne && (i & 1) ? -1.f : 1.f, q = v * tours + sens * angle * brins * 0.5f;
					const float32 brin = Absolu(math::NkSin(kPi * q));
					s[0] = r * (1.f - creux + creux * math::NkSqrt(brin));
					s[1] = Alea(i, Mod(Plancher(q), (int32)tours), g);
					s[2] = Marche(0.f, 0.3f, r) * Marche(0.f, 0.35f, brin);
				});
				return true;
			}

			bool Maille(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Entier(0), R = e.Entier(1);
				const float32 pente = e.r[2], poil = e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, a = Absolu(2.f * Frac(x) - 1.f); // 0 au creux du V, 1 entre deux colonnes
					const float32 q = v * (float32)R + pente * (1.f - a), f = Frac(q);
					const float32 fil = math::NkSin(kPi * f), jambe = math::NkSqrt(Maxi(0.f, math::NkSin(kPi * Borne(a * 0.92f + 0.04f, 0.f, 1.f))));
					const float32 torsade = 0.5f + 0.5f * math::NkSin(2.f * kPi * (3.f * f + 2.f * a));
					s[0] = fil * jambe * (1.f - poil * 0.35f * torsade);
					s[1] = Alea(Mod(Plancher(x), C), Mod(Plancher(q), R), g);
					s[2] = Marche(0.15f, 0.45f, fil * jambe);
				});
				return true;
			}

			bool Grillage(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0);
				const bool tisse = e.Entier(4) == 0;
				const int32 C = genre == 0 && tisse ? Pair(e.Entier(1)) : e.Entier(1), R = genre != 1 && (genre == 2 || tisse) ? Pair(e.Entier(2)) : e.Entier(2);
				const float32 fil = 0.5f * e.r[3];
				// le masque : la part du point que le fil couvre ; un fil fin garde sa grosseur quelle que soit l'image
				const float32 gx = genre == 1 ? math::NkSqrt((float32)(C * C + R * R)) : (float32)C, gy = genre == 1 ? gx : (float32)R;
				auto Couvre = [&](float32 d, float32 cases) { return Borne((fil - Absolu(d)) * (float32)e.taille / cases + 0.5f, 0.f, 1.f); };
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C, y = v * (float32)R;
					if (genre == 2) { // en nid d'abeille : le bord des cases
						float32 bord = 0.f, milieu = 1.f;
						int32 a = 0, b = 0;
						Quinconce(x, y, C, R, 0.8660254f, bord, milieu, a, b);
						s[0] = Rond(bord / fil);
						s[1] = Couvre(bord, gx);
					} else {
						const float32 p = genre == 1 ? x + y : x, q = genre == 1 ? x - y + (float32)R : y;
						const int32 ip = Plancher(p + 0.5f), iq = Plancher(q + 0.5f);
						const float32 a = Rond((p - (float32)ip) / fil), b = Rond((q - (float32)iq) / fil);
						if (!tisse)
							s[0] = Maxi(a, b);
						else { // l'un passe dessus, l'autre dessous, et l'inverse au croisement d'apres
							const float32 onde = math::NkCos(kPi * q) * ((ip & 1) ? -1.f : 1.f), onde2 = math::NkCos(kPi * p) * ((iq & 1) ? 1.f : -1.f);
							s[0] = Maxi(a > 0.f ? 0.6f * a + 0.2f + 0.2f * onde : 0.f, b > 0.f ? 0.6f * b + 0.2f + 0.2f * onde2 : 0.f);
						}
						s[1] = Maxi(Couvre(p - (float32)ip, gx), Couvre(q - (float32)iq, gy));
					}
				});
				return true;
			}

			bool Cannes(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 C = e.Entier(0), N = e.Entier(1);
				const float32 bague = e.r[2], alea = e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = u * (float32)C;
					const int32 i = Mod(Plancher(x), C);
					const float32 q = v * (float32)N + alea * Alea(i, 1, g); // chaque canne a ses noeuds a sa hauteur
					const float32 d = Frac(q + 0.5f) - 0.5f;				 // 0 sur le noeud
					const float32 large = 1.f - 0.18f * alea * Alea(i, 2, g);
					const float32 r = Rond((2.f * Frac(x) - 1.f) / large);
					const float32 anneau = Marche(bague, 0.f, Absolu(d)), gorge = Marche(0.25f * bague, 0.f, Absolu(d - 0.6f * bague));
					s[0] = r * (0.86f + 0.14f * anneau - 0.22f * gorge) * (1.f - 0.15f * alea * Alea(i, 3, g));
					s[1] = Alea(i, Mod(Plancher(q), N), g);
					s[2] = r > 0.f ? anneau : 0.f;
				});
				return true;
			}

			bool Cailloux(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 N = e.Entier(0), tailles = e.Entier(1);
				const float32 presence = e.r[2], angles = e.r[3], plat = e.r[4];
				const uint32 g = e.Graine(5);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					for (int32 l = 0; l < tailles; ++l) {
						const int32 n = N << l;
						const float32 x = u * (float32)n, y = v * (float32)n, haut = 1.f / (float32)(1 + l); // les petits sont bas
						const uint32 gl = g + 131u * (uint32)l;
						const int32 i0 = Plancher(x), j0 = Plancher(y);
						for (int32 j = j0 - 1; j <= j0 + 1; ++j)
							for (int32 i = i0 - 1; i <= i0 + 1; ++i) {
								const int32 a = Mod(i, n), b = Mod(j, n);
								if (Alea(a, b, gl + 4u) >= presence)
									continue;
								const float32 dx = (float32)i + 0.2f + 0.6f * Alea(a, b, gl + 1u) - x, dy = (float32)j + 0.2f + 0.6f * Alea(a, b, gl + 2u) - y;
								const float32 rayon = 0.34f + 0.28f * Alea(a, b, gl + 3u), d2 = dx * dx + dy * dy;
								if (d2 >= rayon * rayon)
									continue;
								float32 d = math::NkSqrt(d2) / rayon;
								if (angles > 0.f) { // cinq facettes au hasard rognent le rond
									float32 f = 0.f;
									const float32 t0 = 2.f * kPi * Alea(a, b, gl + 5u);
									for (int32 k = 0; k < 5; ++k) {
										const float32 t = t0 + 2.f * kPi * ((float32)k + 0.6f * Alea(a * 5 + k, b, gl + 6u)) / 5.f;
										f = Maxi(f, (dx * math::NkCos(t) + dy * math::NkSin(t)) / (rayon * 0.78f));
									}
									d = Melange(d, f, angles);
								}
								if (d >= 1.f)
									continue;
								const float32 h = haut * math::NkPow(Rond(d), 1.f - 0.8f * plat) * (0.8f + 0.2f * Alea(a, b, gl + 7u));
								if (h > s[0]) {
									s[0] = h;
									s[1] = Alea(a, b, gl);
									s[2] = Marche(0.f, 0.2f, 1.f - d);
								}
							}
					}
				});
				return true;
			}

			bool Frise(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 B = e.Entier(0), N = e.Entier(1), motif = e.Entier(2);
				const float32 lisere = e.r[3];
				const uint32 g = e.Graine(4);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 y = v * (float32)B;
					const int32 b = Mod(Plancher(y), B);
					const float32 fy = Frac(y), dl = Mini(fy, 1.f - fy);
					s[1] = Alea(b, 0, g);
					if (dl < 0.5f * lisere) { // le filet entre deux bandes
						s[0] = 1.f;
						s[2] = 0.f;
						return;
					}
					const int32 m = motif ? motif - 1 : (int32)(Hache(b, 1, g) % 7u);
					const int32 n = N << (int32)(motif ? 0u : Hache(b, 2, g) % 2u);
					const float32 x = u * (float32)n, fx = Frac(x), a = Absolu(2.f * fx - 1.f);
					const float32 t = (dl - 0.5f * lisere) / Maxi(0.5f - 0.5f * lisere, 0.001f), h = fy < 0.5f ? 0.5f * t : 1.f - 0.5f * t; // 0 en haut, 1 en bas
					const float32 c = 1.f - t; // 0 au milieu de la bande, 1 a son bord
					bool dedans = false;
					switch (m) {
						case 0: dedans = a < h; break;									   // triangles
						case 1: dedans = a + c < 0.85f && a + c > 0.35f; break;			   // losanges creux
						case 2: dedans = Absolu(h - 0.2f - 0.4f * a) < 0.12f || Absolu(h - 0.5f - 0.4f * a) < 0.06f; break; // zigzags
						case 3: dedans = (a < 0.28f && c < 0.8f) || (c < 0.28f && a < 0.8f); break; // croix
						case 4: dedans = a * a + c * c < 0.36f; break;					   // points
						case 5: dedans = ((Plancher(x * 2.f) + Plancher(h * 3.999f)) & 1) != 0; break; // carres
						default: dedans = a < 0.5f; break;								   // rayures
					}
					s[0] = dedans ? 1.f : 0.f;
					s[2] = Alea(Mod(Plancher(x), n), b, g + 5u);
				});
				return true;
			}

#define NK_GRAINE {"graine", G::NK_ENTIER, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
			const NkTexNature kFormes[] = {
				{"pavage", "Pavage", "Motif", "Hexagones, losanges, triangles, bâtons rompus, octogones : tomettes, zelliges, parquet.", "hexagone|hexagones|tomette|tomettes|chevron|zellige|nid_abeille|herringbone", {}, 0,
				 {{"masque"}, {"identite"}, {"profil"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "hexagone|losange|triangle|chevron|octogone", "la forme d'un carreau ; chevron : des lames en bâtons rompus"},
				  {"colonnes", G::NK_ENTIER, 1.f, 128.f, 6.f, nullptr, "carreaux sur la largeur (chevron : largeurs de lame)"},
				  {"rangees", G::NK_ENTIER, 1.f, 128.f, 6.f, nullptr, "rangées sur la hauteur (arrondies pour le raccord)"},
				  {"joint", G::NK_REEL, 0.f, 0.1f, 0.01f, nullptr, "largeur du joint, en fraction de la tuile"},
				  {"adouci", G::NK_REEL, 0.0001f, 0.1f, 0.004f, nullptr, "douceur du bord d'un carreau"},
				  {"lame", G::NK_ENTIER, 2.f, 8.f, 3.f, nullptr, "chevron : longueur d'une lame, en largeurs"}, NK_GRAINE}, 0, Pavage},
				{"ecailles", "Écailles et tuiles", "Motif", "Des rangées qui se recouvrent : tuiles d'un toit, écailles, bardeaux, plumes.", "tuiles|tuile|toit|ecaille|bardeaux|plumes|poisson|shingles", {}, 0,
				 {{"hauteur"}, {"identite"}, {"masque"}}, 0,
				 {{"colonnes", G::NK_ENTIER, 1.f, 128.f, 8.f, nullptr, "tuiles sur la largeur"}, {"rangees", G::NK_ENTIER, 2.f, 128.f, 10.f, nullptr, "rangées sur la hauteur (paires)"},
				  {"bout", G::NK_CHOIX, 0.f, 1.f, 0.f, "rond|pointe|droit", "la forme du bas d'une tuile"},
				  {"recouvrement", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "combien une rangée passe sur la suivante"},
				  {"hauteur_alea", G::NK_REEL, 0.f, 1.f, 0.3f, nullptr, "des tuiles plus ou moins soulevées"}, NK_GRAINE}, 0, Ecailles},
				{"pastilles", "Pastilles et trous", "Motif", "Des ronds réguliers : rivets, clous, trous d'une tôle, picots, tôle larmée.", "rivets|rivet|trous|perfore|points|picots|clous|larmee|bosses_regulieres", {}, 0,
				 {{"hauteur"}, {"masque"}, {"identite"}}, 0,
				 {{"colonnes", G::NK_ENTIER, 1.f, 128.f, 8.f, nullptr, "pastilles sur la largeur"}, {"rangees", G::NK_ENTIER, 1.f, 128.f, 8.f, nullptr, "rangées sur la hauteur"},
				  {"taille", G::NK_REEL, 0.02f, 2.f, 0.6f, nullptr, "largeur d'une pastille ; 1 : elles se touchent"},
				  {"profil", G::NK_CHOIX, 0.f, 1.f, 0.f, "dome|plat|pointe|larme|anneau", "son relief ; larme : la tôle des marchepieds"},
				  {"quinconce", G::NK_CHOIX, 0.f, 1.f, 0.f, "oui|non", "une rangée sur deux décalée"},
				  {"taille_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "variation de la taille"}, NK_GRAINE}, 0, Pastilles},
				{"rosace", "Rosace", "Motif", "Un motif autour d'un centre : pétales, rayons, cercles, spirale ; ciment, broderie, métal embouti.", "mandala|radial|rayons|petales|spirale|medaillon", {}, 0,
				 {{"valeur"}, {"masque"}, {"angle"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "petales|rayons|cercles|spirale", "le dessin"}, {"cases", G::NK_ENTIER, 1.f, 32.f, 1.f, nullptr, "rosaces sur la largeur et la hauteur"},
				  {"branches", G::NK_ENTIER, 1.f, 64.f, 8.f, nullptr, "pétales, rayons ou bras"}, {"cercles", G::NK_ENTIER, 0.f, 32.f, 3.f, nullptr, "anneaux du centre au bord"},
				  {"torsion", G::NK_REEL, -4.f, 4.f, 0.f, nullptr, "les branches tournent en s'éloignant"}, {"taille", G::NK_REEL, 0.1f, 1.f, 0.95f, nullptr, "largeur dans sa case"}}, 0, Rosace},
				{"cordage", "Cordes et câbles", "Motif", "Des cordes côte à côte, torsadées : corde, câble, natte, ficelle.", "corde|cordes|cable|cables|torsade|ficelle|rope", {}, 0,
				 {{"hauteur"}, {"identite"}, {"masque"}}, 0,
				 {{"cordes", G::NK_ENTIER, 1.f, 128.f, 6.f, nullptr, "cordes sur la largeur"}, {"torsades", G::NK_ENTIER, 1.f, 256.f, 12.f, nullptr, "brins croisés sur la hauteur"},
				  {"brins", G::NK_ENTIER, 1.f, 8.f, 3.f, nullptr, "brins d'une corde : plus il y en a, plus ils penchent"}, {"creux", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "profondeur entre deux brins"},
				  {"sens", G::NK_CHOIX, 0.f, 1.f, 0.f, "pareil|alterne", "alterné : deux cordes voisines tournent à l'envers, comme une natte"}, NK_GRAINE}, 0, Cordage},
				{"maille", "Tricot", "Motif", "Les mailles en V d'un tricot : laine, chandail, chaussette.", "tricot|laine|jersey|knit|mailles|chandail", {}, 0,
				 {{"hauteur"}, {"identite"}, {"masque"}}, 0,
				 {{"colonnes", G::NK_ENTIER, 1.f, 256.f, 14.f, nullptr, "mailles sur la largeur"}, {"rangs", G::NK_ENTIER, 1.f, 256.f, 18.f, nullptr, "rangs sur la hauteur"},
				  {"pente", G::NK_REEL, 0.f, 3.f, 0.9f, nullptr, "combien les V sont pointus"}, {"torsade", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "les brins visibles dans le fil"}, NK_GRAINE}, 0, Maille},
				{"grillage", "Grille et grillage", "Motif", "Des fils et des vides : grille, moustiquaire, grillage à poules, métal déployé.", "grille|grid|moustiquaire|treillis|fils|wire|cloture", {}, 0,
				 {{"hauteur"}, {"masque"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "carre|losange|hexagone", "la forme des vides"}, {"colonnes", G::NK_ENTIER, 1.f, 256.f, 8.f, nullptr, "vides sur la largeur"},
				  {"rangees", G::NK_ENTIER, 1.f, 256.f, 8.f, nullptr, "vides sur la hauteur"}, {"fil", G::NK_REEL, 0.01f, 1.f, 0.2f, nullptr, "grosseur d'un fil, en part d'un vide"},
				  {"croisement", G::NK_CHOIX, 0.f, 1.f, 0.f, "tisse|soude", "tissé : un fil passe dessus puis dessous ; soudé : à plat"}}, 0, Grillage},
				{"cannes", "Bambou et roseaux", "Motif", "Des tiges rondes côte à côte, avec leurs nœuds : bambou, roseau, canisse, rondins.", "bambou|roseau|roseaux|canne|tiges|canisse|rondins|bamboo", {}, 0,
				 {{"hauteur"}, {"identite"}, {"noeuds"}}, 0,
				 {{"cannes", G::NK_ENTIER, 1.f, 128.f, 8.f, nullptr, "tiges sur la largeur"}, {"noeuds", G::NK_ENTIER, 1.f, 32.f, 2.f, nullptr, "nœuds d'une tige sur la hauteur"},
				  {"bague", G::NK_REEL, 0.005f, 0.5f, 0.07f, nullptr, "hauteur d'un nœud, en part de l'intervalle"}, {"hauteur_alea", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "des tiges toutes pareilles (0) ou chacune la sienne (1)"}, NK_GRAINE}, 0, Cannes},
				{"cailloux", "Cailloux et gravier", "Motif", "Des pierres de plusieurs tailles, les petites entre les grosses : gravier, galets, éboulis.", "gravier|galets|galet|pierres_rondes|eboulis|pebbles|laterite", {}, 0,
				 {{"hauteur"}, {"identite"}, {"masque"}}, 0,
				 {{"echelle", G::NK_ENTIER, 1.f, 128.f, 5.f, nullptr, "les plus grosses pierres sur la largeur"}, {"tailles", G::NK_ENTIER, 1.f, 5.f, 3.f, nullptr, "combien de tailles : chacune deux fois plus petite"},
				  {"presence", G::NK_REEL, 0.f, 1.f, 0.85f, nullptr, "part des places garnies"}, {"angles", G::NK_REEL, 0.f, 1.f, 0.6f, nullptr, "0 des galets ronds, 1 des pierres cassées"},
				  {"aplati", G::NK_REEL, 0.f, 1.f, 0.2f, nullptr, "le dessus plat"}, NK_GRAINE}, 0, Cailloux},
				{"frise", "Frises et pagne", "Motif", "Des bandes de triangles, losanges, zigzags, croix, points : pagne, tissage, poterie, frise.", "pagne|kente|wax|bandes_motifs|zigzag|geometrique|ndop|bogolan", {}, 0,
				 {{"masque"}, {"bande"}, {"identite"}}, 0,
				 {{"bandes", G::NK_ENTIER, 1.f, 64.f, 6.f, nullptr, "bandes sur la hauteur"}, {"repeter", G::NK_ENTIER, 1.f, 128.f, 8.f, nullptr, "motifs sur la largeur"},
				  {"motif", G::NK_CHOIX, 0.f, 1.f, 0.f, "melange|triangles|losanges|zigzag|croix|points|carres|rayures", "mélange : chaque bande tire le sien"},
				  {"lisere", G::NK_REEL, 0.f, 0.5f, 0.12f, nullptr, "le filet entre deux bandes, en part d'une bande"}, NK_GRAINE}, 0, Frise},
			};
#undef NK_GRAINE
		} // namespace

		const NkTexNature *NkTexNoeudsFormes(uint32 &n) {
			n = (uint32)(sizeof(kFormes) / sizeof(kFormes[0]));
			return kFormes;
		}

	} // namespace textures
} // namespace nkentseu
