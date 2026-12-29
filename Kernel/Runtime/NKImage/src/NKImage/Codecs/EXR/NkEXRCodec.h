/**
 * @file NkEXRCodec.h
 * @brief Codec OpenEXR (.exr) production-ready, from scratch.
 * @format OpenEXR 1.x scanline single-part (le plus repandu).
 *         Magic : 0x762F3101 little-endian (versions ILM Industrial Light & Magic).
 *         Attributs typiques : channels (chlist), compression, dataWindow,
 *         displayWindow, lineOrder, pixelAspectRatio, screenWindowCenter,
 *         screenWindowWidth.
 * @support Lecture  :
 *             - Pixel types  : HALF (16-bit float IEEE-754), FLOAT (32-bit float),
 *                              UINT (32-bit, converti en float).
 *             - Compressions : NONE, RLE, ZIPS (per-scanline zlib),
 *                              ZIP (16-scanline blocks zlib) -> 100% fonctionnels.
 *                              PIZ (wavelet + Huffman) -> BETA, decode structurellement
 *                                correct mais corruption residuelle (a finaliser v1).
 *             - Layouts      : R/G/B/A (alpha optionnel), Y/RY/BY (luminance/chroma
 *                              converti en RGB), Z (depth retourne en grayscale).
 *             - Orientation  : lineOrder INCREASING_Y et DECREASING_Y.
 *           Lecture non-supportee (retourne une image INVALIDE avec log clair) :
 *             - PXR24, B44, B44A, DWAA, DWAB : lossy, ~5% des EXR en circulation.
 *               Workaround pour l'utilisateur : "oiiotool input.exr --compression zip
 *               -o output.exr" pour reconvertir en compression standard.
 *             - Tiles (TILE_* flag dans version) : niveaux mip/multipart non supportes.
 *             - Multipart EXR 2.0 : un seul "part" lu, les autres ignores.
 *
 *           Ecriture : Encode() écrit du scanline single-part, compression NONE, canaux
 *                      FLOAT 32 bits R/G/B[/A] (les entrées 8 bits sont converties en [0,1]).
 *                      (Ce paragraphe disait « non implémentée dans v0 » : périmé.)
 *
 *          @Pixel_output
 *           - 3 canaux (R/G/B ou Y/RY/BY)  -> NK_ImagePixelFormat_RGB96_F   (3 * float32)
 *           - 4 canaux (R/G/B/A)           -> NK_ImagePixelFormat_RGBA128_F (4 * float32)
 *           - 1 canal  (Y ou Z seul)       -> NK_ImagePixelFormat_RGB96_F  (R=G=B=valeur)
 *
 *           Le caller peut ensuite passer le NkImage a NkHDRCodec::ConvertToTexture()
 *           pour obtenir un RGBA8 tone-mappe (Reinhard + gamma).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKEXRCODEC_H__
#define __NKENTSEU_NKIMAGE_NKEXRCODEC_H__
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkEXRCodec
	 * @brief Codec OpenEXR : décodage des fichiers scanline single-part, encodage en flottants 32 bits sans
	 * compression.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkEXRCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un buffer EXR en NkImage RGB96F ou RGBA128F.
			 * @param data  Buffer EXR complet (en-tête + table des décalages + blocs), lu pendant l'appel seulement.
			 * @param size  Taille du buffer en octets.
			 * @return      L'image PAR VALEUR (elle se libère toute seule). En cas
			 *              de format invalide / compression non supportée, l'image
			 *              rendue est INVALIDE (IsValid()==false).
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;

			/**
			 * @fn Encode
			 * @brief Encode une NkImage en EXR (scanline single-part, compression NONE, canaux
			 * FLOAT 32-bit R/G/B[/A]). Les entrées 8-bit sont converties en float [0,1].
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi, false sinon.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKEXRCODEC_H__
