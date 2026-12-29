#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file    NkBlockCompress.h
 * @author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief   Compression par blocs BC1, maison : encodage, décodage fidèle au matériel, mesure de la perte.
 * @ingroup NKImage
 *
 *  BC1 code 16 pixels dans 8 octets (8 fois moins qu'un RGBA8) : c'est ce qui rend l'actif texture plus rapide à
 *  charger qu'un PNG. Encodeur simple (boîte englobante avec retrait), pas de qualité de production ; BC1 est avec
 *  perte et sans alpha. (Une phrase ancienne disait que le four ne l'appliquait jamais tout seul : depuis le mode AUTO
 *  du 05/09/2026, il l'applique quand l'image s'y prête.)
 *
 * @note Mesures, ce que vaut cet encodeur, disposition d'un bloc : Docs/reference/fr/NKImage/NkBlockCompress.md
 */

#ifndef NKENTSEU_IMAGE_CORE_NKBLOCKCOMPRESS_H
#define NKENTSEU_IMAGE_CORE_NKBLOCKCOMPRESS_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

#include <cstring>

namespace nkentseu {

	/**
	 * @class NkBlockCompress
	 * @brief Compression par blocs BC1 maison : encodage, décodage fidèle au matériel, et mesure de la perte (PSNR,
	 * écart maximal).
	 *
	 * Classe d'en-tête seul, fonctions statiques sans état : utilisables depuis plusieurs fils en même temps.
	 *
	 * @note Pourquoi la compression par blocs rend l'actif texture payant, ce que vaut cet encodeur, la disposition
	 *       d'un bloc BC1 : Docs/reference/fr/NKImage/NkBlockCompress.md
	 */
	class NkBlockCompress {
		public:
			/**
			 * @brief Taille d'un bloc BC1 en octets : 16 pixels (4 × 4) codés dans 8 octets.
			 */
			static constexpr nk_uint32 kBytesPerBlockBC1 = 8u;

			/**
			 * @fn BC1Size
			 * @brief Donne la taille en octets d'une image compressée en BC1 : ceil(w / 4) × ceil(h / 4) × 8.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @return La taille en octets (0 si w ou h vaut 0).
			 */
			[[nodiscard]] static nk_uint64 BC1Size(nk_uint32 w, nk_uint32 h) noexcept {
				const nk_uint64 bx = (w + 3u) / 4u;
				const nk_uint64 by = (h + 3u) / 4u;
				return bx * by * kBytesPerBlockBC1;
			}

			// ── ENCODAGE ─────────────────────────────────────────────────────
			/**
			 * @fn EncodeBC1
			 * @brief Compresse une image RGBA8 en BC1 (boîte englobante avec retrait) ; l'alpha est IGNORÉ.
			 *
			 * Les blocs de bord d'une image dont les dimensions ne sont pas multiples de 4 sont complétés en repliant
			 * le dernier pixel — pas en noir, qui tirerait la moyenne du bloc et se verrait sur le bord.
			 * @param rgba Pixels source : w × h pixels de 4 octets, lignes serrées (sans bourrage).
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @param out Reçoit les blocs, redimensionné à BC1Size(w, h) octets.
			 */
			static void EncodeBC1(const nk_uint8 *rgba, nk_uint32 w, nk_uint32 h, NkVector<nk_uint8> &out) noexcept {
				const nk_uint32 bx = (w + 3u) / 4u;
				const nk_uint32 by = (h + 3u) / 4u;
				out.Clear();
				out.Resize(nk_size(BC1Size(w, h)));

				for (nk_uint32 by_ = 0; by_ < by; ++by_) {
					for (nk_uint32 bx_ = 0; bx_ < bx; ++bx_) {
						nk_uint8 block[16 * 3]; // RGB seulement
						for (nk_uint32 j = 0; j < 4u; ++j) {
							const nk_uint32 y = Clamp(by_ * 4u + j, h);
							for (nk_uint32 i = 0; i < 4u; ++i) {
								const nk_uint32 x = Clamp(bx_ * 4u + i, w);
								const nk_uint8 *p = rgba + (nk_size(y) * w + x) * 4u;
								nk_uint8 *d = block + (j * 4u + i) * 3u;
								d[0] = p[0];
								d[1] = p[1];
								d[2] = p[2];
							}
						}
						EncodeBlock(block, out.Data() + nk_size(by_ * bx + bx_) * kBytesPerBlockBC1);
					}
				}
			}

			// ── DECODAGE ─────────────────────────────────────────────────────
			/**
			 * @fn DecodeBC1
			 * @brief Décompresse des blocs BC1 en RGBA8, en reproduisant EXACTEMENT ce que fera le matériel.
			 *
			 * C'est cette image-là qu'il faut comparer à l'originale pour juger la perte, pas une approximation.
			 * @param blocks Blocs BC1 : au moins BC1Size(w, h) octets.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @param out Reçoit w × h pixels de 4 octets, lignes serrées, alpha à 255.
			 */
			static void DecodeBC1(const nk_uint8 *blocks, nk_uint32 w, nk_uint32 h, NkVector<nk_uint8> &out) noexcept {
				const nk_uint32 bx = (w + 3u) / 4u;
				const nk_uint32 by = (h + 3u) / 4u;
				out.Clear();
				out.Resize(nk_size(w) * nk_size(h) * 4u);

				for (nk_uint32 by_ = 0; by_ < by; ++by_) {
					for (nk_uint32 bx_ = 0; bx_ < bx; ++bx_) {
						const nk_uint8 *b = blocks + nk_size(by_ * bx + bx_) * kBytesPerBlockBC1;
						const nk_uint16 c0 = nk_uint16(nk_uint16(b[0]) | (nk_uint16(b[1]) << 8));
						const nk_uint16 c1 = nk_uint16(nk_uint16(b[2]) | (nk_uint16(b[3]) << 8));
						nk_uint8 pal[4][3];
						BuildPalette(c0, c1, pal);
						const nk_uint32 idx = nk_uint32(b[4]) | (nk_uint32(b[5]) << 8) | (nk_uint32(b[6]) << 16) |
											  (nk_uint32(b[7]) << 24);
						for (nk_uint32 j = 0; j < 4u; ++j) {
							const nk_uint32 y = by_ * 4u + j;
							if (y >= h)
								break;
							for (nk_uint32 i = 0; i < 4u; ++i) {
								const nk_uint32 x = bx_ * 4u + i;
								if (x >= w)
									break;
								const nk_uint32 k = (idx >> ((j * 4u + i) * 2u)) & 3u;
								nk_uint8 *d = out.Data() + (nk_size(y) * w + x) * 4u;
								d[0] = pal[k][0];
								d[1] = pal[k][1];
								d[2] = pal[k][2];
								d[3] = 255u;
							}
						}
					}
				}
			}

			// ── MESURE DE LA PERTE ───────────────────────────────────────────
			/**
			 * @fn PSNR
			 * @brief Mesure la perte entre deux images RGBA8 par le PSNR = 10 × log10(255² / EQM).
			 *
			 * EQM = erreur quadratique moyenne sur les canaux R, G et B (l'alpha est hors sujet en BC1). C'est la
			 * métrique standard de l'imagerie ; on la CITE plutôt que de dire « ça se ressemble ».
			 * @param a Première image : w × h pixels de 4 octets, lignes serrées.
			 * @param b Seconde image, même disposition.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @return Le PSNR en décibels ; 99.0 si les images sont identiques (EQM nulle) ; 0.0 si l'image est vide.
			 */
			[[nodiscard]] static float64 PSNR(const nk_uint8 *a, const nk_uint8 *b, nk_uint32 w, nk_uint32 h) noexcept {
				float64 sum = 0.0;
				nk_uint64 n = 0;
				for (nk_size i = 0; i < nk_size(w) * nk_size(h); ++i) {
					for (nk_uint32 k = 0; k < 3u; ++k) {
						const float64 d = float64(a[i * 4u + k]) - float64(b[i * 4u + k]);
						sum += d * d;
						++n;
					}
				}
				if (n == 0)
					return 0.0;
				const float64 eqm = sum / float64(n);
				if (eqm <= 0.0)
					return 99.0;
				return 10.0 * Log10(255.0 * 255.0 / eqm);
			}

			/**
			 * @fn MaxDifference
			 * @brief Donne le plus grand écart entre deux images RGBA8 sur un canal R, G ou B.
			 *
			 * Le PSNR est une moyenne : il peut rester bon alors qu'un pixel est très faux. Les deux se lisent
			 * ensemble.
			 * @param a Première image : w × h pixels de 4 octets, lignes serrées.
			 * @param b Seconde image, même disposition.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @return L'écart maximal en niveaux, de 0 à 255.
			 */
			[[nodiscard]] static nk_uint32 MaxDifference(const nk_uint8 *a, const nk_uint8 *b, nk_uint32 w,
														 nk_uint32 h) noexcept {
				nk_uint32 worst = 0;
				for (nk_size i = 0; i < nk_size(w) * nk_size(h); ++i) {
					for (nk_uint32 k = 0; k < 3u; ++k) {
						const nk_uint32 x = nk_uint32(a[i * 4u + k]);
						const nk_uint32 y = nk_uint32(b[i * 4u + k]);
						const nk_uint32 d = (x > y) ? (x - y) : (y - x);
						if (d > worst)
							worst = d;
					}
				}
				return worst;
			}

		private:
			static nk_uint32 Clamp(nk_uint32 v, nk_uint32 max) noexcept {
				return v < max ? v : (max > 0u ? max - 1u : 0u);
			}

			// Logarithme decimal sans <cmath> : serie autour de ln, suffisante
			// pour un rapport de mesure (5 chiffres significatifs).
			static float64 Log10(float64 x) noexcept {
				if (x <= 0.0)
					return 0.0;
				// x = m * 2^e avec m dans [1, 2)
				int e = 0;
				while (x >= 2.0) {
					x *= 0.5;
					++e;
				}
				while (x < 1.0) {
					x *= 2.0;
					--e;
				}
				// ln(m) par atanh : ln(m) = 2 * atanh((m-1)/(m+1))
				const float64 z = (x - 1.0) / (x + 1.0);
				const float64 z2 = z * z;
				float64 term = z, sum = z;
				for (int k = 3; k <= 21; k += 2) {
					term *= z2;
					sum += term / float64(k);
				}
				const float64 ln = 2.0 * sum + float64(e) * 0.6931471805599453; // ln 2
				return ln * 0.4342944819032518;									// 1 / ln 10
			}

			static nk_uint16 To565(nk_uint32 r, nk_uint32 g, nk_uint32 b) noexcept {
				return nk_uint16(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
			}

			// Dequantification EXACTE du materiel : les bits de poids fort sont
			// recopies dans les bits de poids faible (5->8 et 6->8). Une simple
			// multiplication par 8 donnerait 248 au lieu de 255 pour le blanc, et
			// tout le banc mesurerait cette erreur-la au lieu de la compression.
			static void De565(nk_uint16 c, nk_uint8 *rgb) noexcept {
				const nk_uint32 r = (c >> 11) & 31u;
				const nk_uint32 g = (c >> 5) & 63u;
				const nk_uint32 b = c & 31u;
				rgb[0] = nk_uint8((r << 3) | (r >> 2));
				rgb[1] = nk_uint8((g << 2) | (g >> 4));
				rgb[2] = nk_uint8((b << 3) | (b >> 2));
			}

			static void BuildPalette(nk_uint16 c0, nk_uint16 c1, nk_uint8 pal[4][3]) noexcept {
				De565(c0, pal[0]);
				De565(c1, pal[1]);
				if (c0 > c1) {
					// Quatre couleurs : deux interpolees aux tiers.
					for (int k = 0; k < 3; ++k) {
						pal[2][k] = nk_uint8((2u * pal[0][k] + pal[1][k] + 1u) / 3u);
						pal[3][k] = nk_uint8((pal[0][k] + 2u * pal[1][k] + 1u) / 3u);
					}
				} else {
					// Trois couleurs + noir transparent. Cet encodeur ne produit
					// jamais ce mode (il force c0 > c1), mais le DECODEUR doit le
					// connaitre : il sert a relire un bloc venu d'ailleurs.
					for (int k = 0; k < 3; ++k) {
						pal[2][k] = nk_uint8((pal[0][k] + pal[1][k] + 1u) / 2u);
						pal[3][k] = 0u;
					}
				}
			}

			// Un bloc : boite englobante, retrait, quantification, puis choix du
			// plus proche dans la palette REELLE (celle que le materiel calculera).
			static void EncodeBlock(const nk_uint8 *rgb16, nk_uint8 *output) noexcept {
				nk_uint32 mn[3] = {255u, 255u, 255u};
				nk_uint32 mx[3] = {0u, 0u, 0u};
				for (int p = 0; p < 16; ++p) {
					for (int k = 0; k < 3; ++k) {
						const nk_uint32 v = rgb16[p * 3 + k];
						if (v < mn[k])
							mn[k] = v;
						if (v > mx[k])
							mx[k] = v;
					}
				}

				// Retrait de 1/16 de l'etendue : les extremes d'un bloc sont des
				// valeurs isolees ; les garder comme bornes gaspille les deux
				// couleurs interpolees. C'est le « inset » classique.
				for (int k = 0; k < 3; ++k) {
					const nk_uint32 extent = (mx[k] - mn[k]) >> 4;
					mn[k] = (mn[k] + extent <= 255u) ? mn[k] + extent : 255u;
					mx[k] = (mx[k] >= extent) ? mx[k] - extent : 0u;
					if (mn[k] > mx[k]) {
						const nk_uint32 t = mn[k];
						mn[k] = mx[k];
						mx[k] = t;
					}
				}

				nk_uint16 c0 = To565(mx[0], mx[1], mx[2]);
				nk_uint16 c1 = To565(mn[0], mn[1], mn[2]);
				if (c0 < c1) {
					const nk_uint16 t = c0;
					c0 = c1;
					c1 = t;
				}
				if (c0 == c1) {
					// Bloc uni : il faut quand meme c0 > c1 pour rester en mode
					// quatre couleurs (sinon l'indice 3 devient du noir
					// transparent, et un bloc uni deviendrait troue).
					if (c1 > 0u)
						--c1;
					else
						c0 = 1u;
				}

				nk_uint8 pal[4][3];
				BuildPalette(c0, c1, pal);

				nk_uint32 indices = 0u;
				for (int p = 0; p < 16; ++p) {
					const nk_uint8 *px = rgb16 + p * 3;
					nk_uint32 best = 0u;
					nk_uint32 bestDist = 0xFFFFFFFFu;
					for (nk_uint32 k = 0; k < 4u; ++k) {
						const int dr = int(px[0]) - int(pal[k][0]);
						const int dg = int(px[1]) - int(pal[k][1]);
						const int db = int(px[2]) - int(pal[k][2]);
						// Distance ponderee par la sensibilite de l'oeil (les
						// memes poids que la luminance BT.601, en entiers) : a
						// erreur egale, une derive dans le vert se voit plus.
						const nk_uint32 d = nk_uint32(2 * dr * dr + 4 * dg * dg + db * db);
						if (d < bestDist) {
							bestDist = d;
							best = k;
						}
					}
					indices |= (best & 3u) << (nk_uint32(p) * 2u);
				}

				output[0] = nk_uint8(c0 & 0xFFu);
				output[1] = nk_uint8((c0 >> 8) & 0xFFu);
				output[2] = nk_uint8(c1 & 0xFFu);
				output[3] = nk_uint8((c1 >> 8) & 0xFFu);
				output[4] = nk_uint8(indices & 0xFFu);
				output[5] = nk_uint8((indices >> 8) & 0xFFu);
				output[6] = nk_uint8((indices >> 16) & 0xFFu);
				output[7] = nk_uint8((indices >> 24) & 0xFFu);
			}
	};

} // namespace nkentseu

#endif // NKENTSEU_IMAGE_CORE_NKBLOCKCOMPRESS_H
