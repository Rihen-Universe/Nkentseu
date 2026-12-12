// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKImage/Codecs/WEBP/NkWebPDecodeur.cpp
// -----------------------------------------------------------------------------
// Voir NkWebPDecodeur.h. Trois parties, dans l'ordre du fichier :
//   1. le flux « sans perte » (codes préfixes, renvois, cache, transformations) ;
//   2. la transparence d'une image avec pertes ;
//   3. l'image avec pertes : du YUV à demi-couleur vers le RVB.
// =============================================================================
#include "NKImage/Codecs/WEBP/NkWebPDecodeur.h"
#include "NKImage/Codecs/VP8/NkVp8Decoder.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace webp {
		namespace {

			// =================================================================
			//  1. LE FLUX SANS PERTE
			// =================================================================

			/// Au-delà, le fichier demande une image que personne n'a dessinée : on refuse
			/// plutôt que de réserver des gigaoctets sur la foi d'un en-tête.
			constexpr uint64 kPixelsMax = 268435456ull; // 16384 x 16384

			/// Lecteur de bits, poids faible d'abord.
			struct LecteurBits {
					const uint8 *donnees = nullptr;
					usize taille = 0;
					usize position = 0;
					uint64 reserve = 0;
					int32 nbBits = 0;
					bool fini = false; // on a demandé plus de bits que le fichier n'en porte

					void Ouvrir(const uint8 *d, usize n) {
						donnees = d;
						taille = n;
						position = 0;
						reserve = 0;
						nbBits = 0;
						fini = false;
					}
					inline void Remplir() {
						while (nbBits <= 56 && position < taille) {
							reserve |= (uint64)donnees[position++] << nbBits;
							nbBits += 8;
						}
					}
					inline void Jeter(int32 n) {
						if (n > nbBits) {
							fini = true;
							reserve = 0;
							nbBits = 0;
							return;
						}
						reserve >>= n;
						nbBits -= n;
					}
					inline uint32 Lire(int32 n) {
						if (n == 0)
							return 0;
						if (nbBits < n)
							Remplir();
						const uint32 v = (uint32)(reserve & (((uint64)1 << n) - 1));
						Jeter(n);
						return v;
					}
			};

			constexpr int32 kLongueurMax = 15;
			constexpr int32 kBitsTable = 9;

			/// Un code préfixe. Les codes courts se lisent dans une table ; les autres, de
			/// la façon canonique, un bit à la fois.
			struct CodePrefixe {
					NkVector<uint16> table;	   // (symbole << 4) | longueur ; 0 = code plus long
					NkVector<uint16> symboles; // rangés par longueur puis par valeur
					uint16 nombre[kLongueurMax + 1] = {};
					int32 seul = -1; // un seul symbole : il ne coûte aucun bit

					bool Construire(const uint8 *longueurs, int32 n) {
						for (int32 i = 0; i <= kLongueurMax; ++i)
							nombre[i] = 0;
						seul = -1;
						int32 presents = 0, dernier = -1;
						for (int32 i = 0; i < n; ++i) {
							if (longueurs[i] > kLongueurMax)
								return false;
							if (longueurs[i]) {
								++nombre[longueurs[i]];
								++presents;
								dernier = i;
							}
						}
						if (presents == 0)
							return false;
						if (presents == 1) {
							seul = dernier;
							return true;
						}
						// Le code doit remplir exactement l'espace des mots : ni trou, ni
						// débordement. C'est ce contrôle qui arrête un fichier abîmé.
						int32 libres = 1;
						for (int32 l = 1; l <= kLongueurMax; ++l) {
							libres = (libres << 1) - (int32)nombre[l];
							if (libres < 0)
								return false;
						}
						if (libres != 0)
							return false;

						uint32 debut[kLongueurMax + 2] = {};
						for (int32 l = 1; l <= kLongueurMax; ++l)
							debut[l + 1] = debut[l] + nombre[l];
						symboles.Resize((uint64)presents);
						for (int32 i = 0; i < n; ++i)
							if (longueurs[i])
								symboles[debut[longueurs[i]]++] = (uint16)i;

						table.Resize((uint64)1 << kBitsTable);
						for (uint64 i = 0; i < table.Size(); ++i)
							table[i] = 0;
						uint32 code = 0;
						uint32 rang = 0;
						for (int32 l = 1; l <= kBitsTable; ++l) {
							for (uint32 k = 0; k < nombre[l]; ++k, ++code, ++rang) {
								uint32 retourne = 0;
								for (int32 b = 0; b < l; ++b)
									if (code & (1u << b))
										retourne |= 1u << (l - 1 - b);
								const uint16 valeur = (uint16)((symboles[rang] << 4) | (uint32)l);
								for (uint32 t = retourne; t < (1u << kBitsTable); t += (1u << l))
									table[t] = valeur;
							}
							code <<= 1;
						}
						return true;
					}

					inline int32 Lire(LecteurBits &lb) const {
						if (seul >= 0)
							return seul;
						if (lb.nbBits < kLongueurMax)
							lb.Remplir();
						const uint16 e = table[(uint64)(lb.reserve & ((1u << kBitsTable) - 1))];
						if (e) {
							lb.Jeter(e & 15);
							return e >> 4;
						}
						// Code plus long que la table : lecture canonique.
						int32 code = 0, premier = 0, rang = 0;
						uint64 bits = lb.reserve;
						for (int32 l = 1; l <= kLongueurMax; ++l) {
							code |= (int32)(bits & 1);
							bits >>= 1;
							const int32 n = (int32)nombre[l];
							if (code - premier < n) {
								lb.Jeter(l);
								return (int32)symboles[(uint64)(rang + (code - premier))];
							}
							rang += n;
							premier = (premier + n) << 1;
							code <<= 1;
						}
						lb.fini = true;
						return 0;
					}
			};

			/// Les cinq codes d'un groupe : vert et longueurs, rouge, bleu, alpha, distance.
			struct Groupe {
					CodePrefixe codes[5];
			};

			const uint8 kOrdreLongueurs[19] = {17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

			/// Les 120 distances courtes, en (colonne, ligne) autour du pixel (RFC 9649, 5.2.2).
			const int8 kVoisins[120][2] = {
				{0, 1},	 {1, 0},  {1, 1},  {-1, 1}, {0, 2},	 {2, 0},  {1, 2},  {-1, 2}, {2, 1},	 {-2, 1}, {2, 2},  {-2, 2},
				{0, 3},	 {3, 0},  {1, 3},  {-1, 3}, {3, 1},	 {-3, 1}, {2, 3},  {-2, 3}, {3, 2},	 {-3, 2}, {0, 4},  {4, 0},
				{1, 4},	 {-1, 4}, {4, 1},  {-4, 1}, {3, 3},	 {-3, 3}, {2, 4},  {-2, 4}, {4, 2},	 {-4, 2}, {0, 5},  {3, 4},
				{-3, 4}, {4, 3},  {-4, 3}, {5, 0},	{1, 5},	 {-1, 5}, {5, 1},  {-5, 1}, {2, 5},	 {-2, 5}, {5, 2},  {-5, 2},
				{4, 4},	 {-4, 4}, {3, 5},  {-3, 5}, {5, 3},	 {-5, 3}, {0, 6},  {6, 0},	{1, 6},	 {-1, 6}, {6, 1},  {-6, 1},
				{2, 6},	 {-2, 6}, {6, 2},  {-6, 2}, {4, 5},	 {-4, 5}, {5, 4},  {-5, 4}, {3, 6},	 {-3, 6}, {6, 3},  {-6, 3},
				{0, 7},	 {7, 0},  {1, 7},  {-1, 7}, {5, 5},	 {-5, 5}, {7, 1},  {-7, 1}, {4, 6},	 {-4, 6}, {6, 4},  {-6, 4},
				{2, 7},	 {-2, 7}, {7, 2},  {-7, 2}, {3, 7},	 {-3, 7}, {7, 3},  {-7, 3}, {5, 6},	 {-5, 6}, {6, 5},  {-6, 5},
				{8, 0},	 {4, 7},  {-4, 7}, {7, 4},	{-7, 4}, {8, 1},  {8, 2},  {6, 6},	{-6, 6}, {8, 3},  {5, 7},  {-5, 7},
				{7, 5},	 {-7, 5}, {8, 4},  {6, 7},	{-6, 7}, {7, 6},  {-7, 6}, {8, 5},	{7, 7},	 {-7, 7}, {8, 6},  {8, 7}};

			inline int32 PartsDe(int32 taille, int32 bits) {
				return (taille + (1 << bits) - 1) >> bits;
			}

			/// Longueur d'un renvoi, ou distance : un symbole puis des bits bruts.
			inline int32 LireEtendu(LecteurBits &lb, int32 symbole) {
				if (symbole < 4)
					return symbole + 1;
				const int32 extra = (symbole - 2) >> 1;
				const int32 base = (2 + (symbole & 1)) << extra;
				return base + (int32)lb.Lire(extra) + 1;
			}

			inline int32 DistanceEnPixels(int32 code, int32 largeur) {
				if (code > 120)
					return code - 120;
				const int32 d = (int32)kVoisins[code - 1][0] + (int32)kVoisins[code - 1][1] * largeur;
				return d < 1 ? 1 : d;
			}

			bool LireCode(LecteurBits &lb, int32 alphabet, CodePrefixe &code) {
				NkVector<uint8> longueurs;
				longueurs.Resize((uint64)alphabet);
				for (int32 i = 0; i < alphabet; ++i)
					longueurs[(uint64)i] = 0;

				if (lb.Lire(1)) { // un ou deux symboles écrits en clair
					const int32 combien = (int32)lb.Lire(1) + 1;
					const int32 a = (int32)lb.Lire(lb.Lire(1) ? 8 : 1);
					if (a >= alphabet)
						return false;
					longueurs[(uint64)a] = 1;
					if (combien == 2) {
						const int32 b = (int32)lb.Lire(8);
						if (b >= alphabet)
							return false;
						longueurs[(uint64)b] = 1;
					}
				} else { // les longueurs sont elles-mêmes codées
					uint8 lg[19] = {};
					const int32 n = (int32)lb.Lire(4) + 4;
					for (int32 i = 0; i < n; ++i)
						lg[kOrdreLongueurs[i]] = (uint8)lb.Lire(3);
					CodePrefixe cl;
					if (!cl.Construire(lg, 19))
						return false;
					int32 reste = alphabet;
					if (lb.Lire(1)) {
						const int32 bits = 2 + 2 * (int32)lb.Lire(3);
						reste = 2 + (int32)lb.Lire(bits);
						if (reste > alphabet)
							return false;
					}
					int32 s = 0;
					uint8 avant = 8;
					while (s < alphabet) {
						if (reste-- == 0)
							break;
						const int32 c = cl.Lire(lb);
						if (lb.fini)
							return false;
						if (c < 16) {
							longueurs[(uint64)s++] = (uint8)c;
							if (c)
								avant = (uint8)c;
							continue;
						}
						const int32 fois = (c == 16)   ? 3 + (int32)lb.Lire(2)
										   : (c == 17) ? 3 + (int32)lb.Lire(3)
													   : 11 + (int32)lb.Lire(7);
						const uint8 v = (c == 16) ? avant : (uint8)0;
						if (s + fois > alphabet)
							return false;
						for (int32 i = 0; i < fois; ++i)
							longueurs[(uint64)s++] = v;
					}
				}
				return !lb.fini && code.Construire(longueurs.Data(), alphabet);
			}

			enum : int32 { kPredire = 0, kCroiser = 1, kVert = 2, kPalette = 3 };

			struct Transformation {
					int32 type = 0;
					int32 bits = 0;
					int32 largeur = 0; // celle de l'image AU MOMENT où la transformation est lue
					NkVector<uint32> donnees;
			};

			bool LireImage(LecteurBits &lb, int32 w, int32 h, bool principale, NkVector<uint32> &sortie);

			/// Les pixels, une fois les codes connus.
			bool LirePixels(LecteurBits &lb, int32 w, int32 h, const NkVector<Groupe> &groupes,
							const NkVector<uint32> &carte, int32 bitsCarte, int32 bitsCache, NkVector<uint32> &sortie) {
				const int32 total = w * h;
				sortie.Resize((uint64)total);
				NkVector<uint32> cache;
				const int32 tailleCache = bitsCache > 0 ? (1 << bitsCache) : 0;
				cache.Resize((uint64)tailleCache);
				for (int32 i = 0; i < tailleCache; ++i)
					cache[(uint64)i] = 0;
				const int32 largeurCarte = bitsCarte > 0 ? PartsDe(w, bitsCarte) : 0;
				uint32 *px = sortie.Data();
				uint32 *ca = cache.Data();

				int32 pos = 0, x = 0, y = 0;
				const Groupe *g = groupes.Data();
				const int32 masque = bitsCarte > 0 ? (1 << bitsCarte) - 1 : ~0;
				while (pos < total) {
					if (bitsCarte > 0 && (x & masque) == 0)
						g = &groupes[(uint64)carte[(uint64)((y >> bitsCarte) * largeurCarte + (x >> bitsCarte))]];
					const int32 s = g->codes[0].Lire(lb);
					if (s < 256) {
						const uint32 r = (uint32)g->codes[1].Lire(lb);
						const uint32 b = (uint32)g->codes[2].Lire(lb);
						const uint32 a = (uint32)g->codes[3].Lire(lb);
						const uint32 argb = (a << 24) | (r << 16) | ((uint32)s << 8) | b;
						px[pos++] = argb;
						if (tailleCache)
							ca[(0x1E35A7BDu * argb) >> (32 - bitsCache)] = argb;
						if (++x == w) {
							x = 0;
							++y;
						}
					} else if (s < 280) {
						const int32 longueur = LireEtendu(lb, s - 256);
						const int32 d = DistanceEnPixels(LireEtendu(lb, g->codes[4].Lire(lb)), w);
						if (lb.fini || d > pos || longueur > total - pos)
							return false;
						for (int32 i = 0; i < longueur; ++i, ++pos) {
							const uint32 argb = px[pos - d];
							px[pos] = argb;
							if (tailleCache)
								ca[(0x1E35A7BDu * argb) >> (32 - bitsCache)] = argb;
						}
						x += longueur;
						while (x >= w) {
							x -= w;
							++y;
						}
						// Un renvoi peut finir au milieu d'un carreau de la carte des groupes.
						if (bitsCarte > 0 && pos < total)
							g = &groupes[(uint64)carte[(uint64)((y >> bitsCarte) * largeurCarte + (x >> bitsCarte))]];
					} else {
						const int32 rang = s - 280;
						if (rang >= tailleCache)
							return false;
						px[pos++] = ca[rang];
						if (++x == w) {
							x = 0;
							++y;
						}
					}
					if (lb.fini)
						return false;
				}
				return true;
			}

			/// Le cache, les groupes de codes, puis les pixels d'une image ou d'une sous-image.
			bool LireImage(LecteurBits &lb, int32 w, int32 h, bool principale, NkVector<uint32> &sortie) {
				int32 bitsCache = 0;
				if (lb.Lire(1)) {
					bitsCache = (int32)lb.Lire(4);
					if (bitsCache < 1 || bitsCache > 11)
						return false;
				}
				NkVector<uint32> carte;
				int32 bitsCarte = 0, nbGroupes = 1;
				if (principale && lb.Lire(1)) {
					bitsCarte = (int32)lb.Lire(3) + 2;
					if (!LireImage(lb, PartsDe(w, bitsCarte), PartsDe(h, bitsCarte), false, carte))
						return false;
					for (uint64 i = 0; i < carte.Size(); ++i) {
						carte[i] = (carte[i] >> 8) & 0xFFFFu;
						if ((int32)carte[i] + 1 > nbGroupes)
							nbGroupes = (int32)carte[i] + 1;
					}
				}
				if (lb.fini)
					return false;
				const int32 alphabets[5] = {280 + (bitsCache > 0 ? (1 << bitsCache) : 0), 256, 256, 256, 40};
				NkVector<Groupe> groupes;
				groupes.Resize((uint64)nbGroupes);
				for (int32 i = 0; i < nbGroupes; ++i)
					for (int32 k = 0; k < 5; ++k)
						if (!LireCode(lb, alphabets[k], groupes[(uint64)i].codes[k]))
							return false;
				return LirePixels(lb, w, h, groupes, carte, bitsCarte, bitsCache, sortie);
			}

			// ── Les quatre transformations, à l'envers ───────────────────────────

			inline uint32 Ajouter(uint32 a, uint32 b) {
				const uint32 ag = (a & 0xFF00FF00u) + (b & 0xFF00FF00u);
				const uint32 rb = (a & 0x00FF00FFu) + (b & 0x00FF00FFu);
				return (ag & 0xFF00FF00u) | (rb & 0x00FF00FFu);
			}
			inline uint32 Moyenne(uint32 a, uint32 b) {
				return (((a ^ b) & 0xFEFEFEFEu) >> 1) + (a & b);
			}
			inline int32 Borner(int32 v) {
				return v < 0 ? 0 : (v > 255 ? 255 : v);
			}
			inline int32 Ecart(int32 a, int32 b) {
				return a > b ? a - b : b - a;
			}
			/// Celui des deux voisins qui ressemble le plus à gauche + haut - diagonale.
			inline uint32 Choisir(uint32 gauche, uint32 haut, uint32 diag) {
				int32 versGauche = 0, versHaut = 0;
				for (int32 d = 0; d < 32; d += 8) {
					const int32 g = (int32)((gauche >> d) & 255u);
					const int32 h = (int32)((haut >> d) & 255u);
					const int32 c = (int32)((diag >> d) & 255u);
					versGauche += Ecart(h, c);
					versHaut += Ecart(g, c);
				}
				return versGauche < versHaut ? gauche : haut;
			}
			inline uint32 BornerPlein(uint32 gauche, uint32 haut, uint32 diag) {
				uint32 r = 0;
				for (int32 d = 0; d < 32; d += 8)
					r |= (uint32)Borner((int32)((gauche >> d) & 255u) + (int32)((haut >> d) & 255u) -
										(int32)((diag >> d) & 255u))
						 << d;
				return r;
			}
			inline uint32 BornerDemi(uint32 moyenne, uint32 diag) {
				uint32 r = 0;
				for (int32 d = 0; d < 32; d += 8) {
					const int32 m = (int32)((moyenne >> d) & 255u);
					const int32 c = (int32)((diag >> d) & 255u);
					r |= (uint32)Borner(m + (m - c) / 2) << d;
				}
				return r;
			}

			void DefairePrediction(const Transformation &t, int32 h, NkVector<uint32> &image) {
				const int32 w = t.largeur;
				const int32 carreaux = PartsDe(w, t.bits);
				uint32 *px = image.Data();
				for (int32 y = 0; y < h; ++y) {
					uint32 *ligne = px + (int64)y * w;
					const uint32 *modes = t.donnees.Data() + (int64)(y >> t.bits) * carreaux;
					int32 x = 0;
					if (y == 0) {
						ligne[0] = Ajouter(ligne[0], 0xFF000000u);
						for (x = 1; x < w; ++x)
							ligne[x] = Ajouter(ligne[x], ligne[x - 1]);
						continue;
					}
					const uint32 *haut = ligne - w;
					ligne[0] = Ajouter(ligne[0], haut[0]);
					for (x = 1; x < w; ++x) {
						const uint32 g = ligne[x - 1], s = haut[x], sg = haut[x - 1];
						// Au bout de la ligne, « haut droite » est le premier pixel de la ligne
						// en cours : c'est la mémoire qui suit, et c'est la règle.
						const uint32 sd = haut[x + 1];
						uint32 p = 0xFF000000u;
						switch ((modes[x >> t.bits] >> 8) & 15u) {
							case 1: p = g; break;
							case 2: p = s; break;
							case 3: p = sd; break;
							case 4: p = sg; break;
							case 5: p = Moyenne(Moyenne(g, sd), s); break;
							case 6: p = Moyenne(g, sg); break;
							case 7: p = Moyenne(g, s); break;
							case 8: p = Moyenne(sg, s); break;
							case 9: p = Moyenne(s, sd); break;
							case 10: p = Moyenne(Moyenne(g, sg), Moyenne(s, sd)); break;
							case 11: p = Choisir(g, s, sg); break;
							case 12: p = BornerPlein(g, s, sg); break;
							case 13: p = BornerDemi(Moyenne(g, s), sg); break;
							default: break;
						}
						ligne[x] = Ajouter(ligne[x], p);
					}
				}
			}

			inline int32 Part(uint32 facteur, uint32 couleur) {
				return ((int32)(int8)(uint8)facteur * (int32)(int8)(uint8)couleur) >> 5;
			}

			void DefaireCroisement(const Transformation &t, int32 h, NkVector<uint32> &image) {
				const int32 w = t.largeur;
				const int32 carreaux = PartsDe(w, t.bits);
				uint32 *px = image.Data();
				for (int32 y = 0; y < h; ++y) {
					const uint32 *facteurs = t.donnees.Data() + (int64)(y >> t.bits) * carreaux;
					for (int32 x = 0; x < w; ++x, ++px) {
						const uint32 f = facteurs[x >> t.bits];
						const uint32 argb = *px;
						const uint32 vert = (argb >> 8) & 255u;
						const uint32 rouge = (uint32)((int32)((argb >> 16) & 255u) + Part(f, vert)) & 255u;
						const uint32 bleu =
							(uint32)((int32)(argb & 255u) + Part(f >> 8, vert) + Part(f >> 16, rouge)) & 255u;
						*px = (argb & 0xFF00FF00u) | (rouge << 16) | bleu;
					}
				}
			}

			void DefaireVert(NkVector<uint32> &image) {
				for (uint64 i = 0; i < image.Size(); ++i) {
					const uint32 argb = image[i];
					const uint32 vert = (argb >> 8) & 255u;
					const uint32 rb = ((argb & 0x00FF00FFu) + (vert | (vert << 16))) & 0x00FF00FFu;
					image[i] = (argb & 0xFF00FF00u) | rb;
				}
			}

			void DefairePalette(const Transformation &t, int32 h, NkVector<uint32> &image) {
				const int32 w = t.largeur;
				const int32 wSerree = PartsDe(w, t.bits);
				const int32 bitsParPixel = 8 >> t.bits;
				const uint32 masque = (1u << bitsParPixel) - 1u;
				NkVector<uint32> large;
				large.Resize((uint64)w * (uint64)h);
				for (int32 y = 0; y < h; ++y) {
					const uint32 *src = image.Data() + (int64)y * wSerree;
					uint32 *dst = large.Data() + (int64)y * w;
					for (int32 x = 0; x < w; ++x) {
						const uint32 v = (src[x >> t.bits] >> 8) & 255u;
						const uint32 rang = (v >> ((x & ((1 << t.bits) - 1)) * bitsParPixel)) & masque;
						dst[x] = (uint64)rang < t.donnees.Size() ? t.donnees[(uint64)rang] : 0u;
					}
				}
				image = traits::NkMove(large);
			}

			/// Un flux sans perte complet, à partir de ses transformations (l'en-tête de
			/// cinq octets est déjà lu, ou n'existe pas pour la transparence).
			bool LireFlux(LecteurBits &lb, int32 w, int32 h, NkVector<uint32> &image) {
				NkVector<Transformation> transformations;
				uint32 vues = 0;
				int32 largeur = w;
				while (lb.Lire(1)) {
					const int32 type = (int32)lb.Lire(2);
					if (vues & (1u << type)) // chacune sert une fois au plus
						return false;
					vues |= 1u << type;
					Transformation t;
					t.type = type;
					t.largeur = largeur;
					if (type == kPredire || type == kCroiser) {
						t.bits = (int32)lb.Lire(3) + 2;
						if (!LireImage(lb, PartsDe(largeur, t.bits), PartsDe(h, t.bits), false, t.donnees))
							return false;
					} else if (type == kPalette) {
						const int32 n = (int32)lb.Lire(8) + 1;
						t.bits = n > 16 ? 0 : (n > 4 ? 1 : (n > 2 ? 2 : 3));
						if (!LireImage(lb, n, 1, false, t.donnees))
							return false;
						for (uint64 i = 1; i < t.donnees.Size(); ++i) // écrite en différences
							t.donnees[i] = Ajouter(t.donnees[i], t.donnees[i - 1]);
						largeur = PartsDe(largeur, t.bits);
					}
					if (lb.fini)
						return false;
					transformations.PushBack(t);
				}
				if (!LireImage(lb, largeur, h, true, image))
					return false;
				for (uint64 i = transformations.Size(); i > 0; --i) {
					const Transformation &t = transformations[i - 1];
					switch (t.type) {
						case kPredire: DefairePrediction(t, h, image); break;
						case kCroiser: DefaireCroisement(t, h, image); break;
						case kVert: DefaireVert(image); break;
						default: DefairePalette(t, h, image); break;
					}
				}
				return true;
			}

			NkImage LireSansPerte(const uint8 *d, usize n) {
				if (n < 5 || d[0] != 0x2F)
					return NkImage();
				LecteurBits lb;
				lb.Ouvrir(d + 1, n - 1);
				const int32 w = (int32)lb.Lire(14) + 1;
				const int32 h = (int32)lb.Lire(14) + 1;
				const bool alpha = lb.Lire(1) != 0;
				if (lb.Lire(3) != 0 || (uint64)w * (uint64)h > kPixelsMax)
					return NkImage();
				NkVector<uint32> argb;
				if (!LireFlux(lb, w, h, argb))
					return NkImage();
				NkImage img = NkImage::Alloc(w, h, alpha ? NkImagePixelFormat::NK_RGBA32 : NkImagePixelFormat::NK_RGB24);
				if (!img.IsValid())
					return NkImage();
				const uint32 *src = argb.Data();
				for (int32 y = 0; y < h; ++y) {
					uint8 *dst = img.RowPtr(y);
					for (int32 x = 0; x < w; ++x) {
						const uint32 p = *src++;
						*dst++ = (uint8)(p >> 16);
						*dst++ = (uint8)(p >> 8);
						*dst++ = (uint8)p;
						if (alpha)
							*dst++ = (uint8)(p >> 24);
					}
				}
				return img;
			}

			// =================================================================
			//  2. LA TRANSPARENCE D'UNE IMAGE AVEC PERTES
			// =================================================================

			bool LireTransparence(const uint8 *d, usize n, int32 w, int32 h, NkVector<uint8> &plan) {
				if (n < 1)
					return false;
				const int32 methode = d[0] & 3;
				const int32 filtre = (d[0] >> 2) & 3;
				const uint64 total = (uint64)w * (uint64)h;
				if (methode > 1)
					return false;
				plan.Resize(total);
				if (methode == 0) {
					if ((uint64)(n - 1) < total)
						return false;
					for (uint64 i = 0; i < total; ++i)
						plan[i] = d[1 + i];
				} else {
					LecteurBits lb;
					lb.Ouvrir(d + 1, n - 1);
					NkVector<uint32> argb;
					if (!LireFlux(lb, w, h, argb))
						return false;
					for (uint64 i = 0; i < total; ++i)
						plan[i] = (uint8)(argb[i] >> 8); // la transparence voyage dans le vert
				}
				if (filtre == 0)
					return true;
				uint8 *p = plan.Data();
				for (int32 y = 0; y < h; ++y, p += w) {
					const uint8 *haut = y > 0 ? p - w : nullptr;
					if (!haut || filtre == 1) { // depuis la gauche
						uint8 avant = haut ? haut[0] : (uint8)0;
						for (int32 x = 0; x < w; ++x)
							avant = p[x] = (uint8)(p[x] + avant);
					} else if (filtre == 2) { // depuis le haut
						for (int32 x = 0; x < w; ++x)
							p[x] = (uint8)(p[x] + haut[x]);
					} else { // gauche + haut - diagonale
						int32 gauche = haut[0], diag = haut[0];
						for (int32 x = 0; x < w; ++x) {
							const int32 s = haut[x];
							p[x] = (uint8)(p[x] + Borner(gauche + s - diag));
							gauche = p[x];
							diag = s;
						}
					}
				}
				return true;
			}

			// =================================================================
			//  3. L'IMAGE AVEC PERTES
			// =================================================================

			inline int32 Fois(int32 v, int32 coef) {
				return (v * coef) >> 8;
			}
			inline uint8 Vers8(int32 v) {
				return (uint8)((v & ~16383) == 0 ? (v >> 6) : (v < 0 ? 0 : 255));
			}
			inline void EcrireRvb(uint8 *dst, int32 y, int32 u, int32 v) {
				const int32 l = Fois(y, 19077);
				dst[0] = Vers8(l + Fois(v, 26149) - 14234);
				dst[1] = Vers8(l - Fois(u, 6419) - Fois(v, 13320) + 8708);
				dst[2] = Vers8(l + Fois(u, 33050) - 17685);
			}

			/// Une ligne de l'image. `u0`, `v0` : la ligne de couleur la plus proche ;
			/// `u1`, `v1` : l'autre voisine. Chaque pixel mélange ses quatre voisins de
			/// couleur (9, 3, 3, 1 sur 16), avec les arrondis de la référence.
			void EcrireLigne(const uint8 *y, const uint8 *u0, const uint8 *v0, const uint8 *u1, const uint8 *v1, int32 w,
							 int32 canaux, uint8 *dst) {
				int32 pu = u0[0], pv = v0[0], lu = u1[0], lv = v1[0];
				EcrireRvb(dst, y[0], (3 * pu + lu + 2) >> 2, (3 * pv + lv + 2) >> 2);
				const int32 paires = (w - 1) >> 1;
				for (int32 i = 1; i <= paires; ++i) {
					const int32 pu2 = u0[i], pv2 = v0[i], lu2 = u1[i], lv2 = v1[i];
					const int32 su = pu + pu2 + lu + lu2 + 8, sv = pv + pv2 + lv + lv2 + 8;
					// `a` sert le pixel de gauche de la paire, `b` celui de droite.
					const int32 au = (su + 2 * (pu2 + lu)) >> 3, av = (sv + 2 * (pv2 + lv)) >> 3;
					const int32 bu = (su + 2 * (pu + lu2)) >> 3, bv = (sv + 2 * (pv + lv2)) >> 3;
					EcrireRvb(dst + (2 * i - 1) * canaux, y[2 * i - 1], (au + pu) >> 1, (av + pv) >> 1);
					EcrireRvb(dst + 2 * i * canaux, y[2 * i], (bu + pu2) >> 1, (bv + pv2) >> 1);
					pu = pu2;
					pv = pv2;
					lu = lu2;
					lv = lv2;
				}
				if ((w & 1) == 0)
					EcrireRvb(dst + (w - 1) * canaux, y[w - 1], (3 * pu + lu + 2) >> 2, (3 * pv + lv + 2) >> 2);
			}

			NkImage LireAvecPertes(const uint8 *d, usize n, const uint8 *alph, usize tailleAlph) {
				media::NkVp8FrameTag tete;
				if (!media::NkVp8ParseFrameTag(d, n, tete) || !tete.keyFrame || tete.width <= 0 || tete.height <= 0 ||
					(uint64)tete.width * (uint64)tete.height > kPixelsMax)
					return NkImage();
				media::NkVp8Image yuv;
				if (!media::NkVp8DecodeStillImage(d, n, yuv))
					return NkImage();
				const int32 w = yuv.width, h = yuv.height;
				NkVector<uint8> plan;
				if (alph && !LireTransparence(alph, tailleAlph, w, h, plan))
					return NkImage();
				const int32 canaux = alph ? 4 : 3;
				NkImage img = NkImage::Alloc(w, h, alph ? NkImagePixelFormat::NK_RGBA32 : NkImagePixelFormat::NK_RGB24);
				if (!img.IsValid())
					return NkImage();
				const int32 lignesCouleur = (h + 1) >> 1;
				for (int32 y = 0; y < h; ++y) {
					const int32 proche = y >> 1;
					int32 autre = (y & 1) ? proche + 1 : proche - 1;
					if (autre < 0 || autre >= lignesCouleur)
						autre = proche;
					const int64 a = (int64)proche * yuv.uvStride, b = (int64)autre * yuv.uvStride;
					uint8 *dst = img.RowPtr(y);
					EcrireLigne(yuv.Y() + (int64)y * yuv.yStride, yuv.U() + a, yuv.V() + a, yuv.U() + b, yuv.V() + b, w,
								canaux, dst);
					if (alph) {
						const uint8 *src = plan.Data() + (int64)y * w;
						for (int32 x = 0; x < w; ++x)
							dst[x * 4 + 3] = src[x];
					}
				}
				return img;
			}

			// =================================================================
			//  LES MORCEAUX DU FICHIER
			// =================================================================

			inline uint32 Lire32(const uint8 *d) {
				return (uint32)d[0] | ((uint32)d[1] << 8) | ((uint32)d[2] << 16) | ((uint32)d[3] << 24);
			}
			inline bool EstTag(const uint8 *d, const char *nom) {
				return d[0] == (uint8)nom[0] && d[1] == (uint8)nom[1] && d[2] == (uint8)nom[2] && d[3] == (uint8)nom[3];
			}

			/// Parcourt les morceaux dans l'ordre du fichier ; la première image trouvée
			/// gagne, avec la transparence lue juste avant elle.
			NkImage LireMorceaux(const uint8 *d, usize n, int32 profondeur) {
				const uint8 *alph = nullptr;
				usize tailleAlph = 0;
				usize p = 0;
				while (p + 8 <= n) {
					const usize taille = (usize)Lire32(d + p + 4);
					const uint8 *corps = d + p + 8;
					if (taille > n - p - 8)
						return NkImage(); // morceau plus long que le fichier : abîmé
					if (EstTag(d + p, "VP8L"))
						return LireSansPerte(corps, taille);
					if (EstTag(d + p, "VP8 "))
						return LireAvecPertes(corps, taille, alph, tailleAlph);
					if (EstTag(d + p, "ALPH")) {
						alph = corps;
						tailleAlph = taille;
					} else if (EstTag(d + p, "ANMF") && taille > 16 && profondeur == 0) {
						return LireMorceaux(corps + 16, taille - 16, 1);
					}
					p += 8 + taille + (taille & 1);
				}
				return NkImage();
			}

		} // namespace

		NkImage NkWebPLire(const uint8 *donnees, usize taille) noexcept {
			if (!donnees || taille < 20 || !EstTag(donnees, "RIFF") || !EstTag(donnees + 8, "WEBP"))
				return NkImage();
			return LireMorceaux(donnees + 12, taille - 12, 0);
		}

	} // namespace webp
} // namespace nkentseu
