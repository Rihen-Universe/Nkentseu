// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKBMPCODEC_H__
#define __NKENTSEU_NKIMAGE_NKBMPCODEC_H__
/**
 * @File    NkBMPCodec.h
 * @Brief   Codec BMP — DIB complet (lecture + écriture).
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkBMPCodec
	 * @brief Codec BMP (Windows Bitmap) : décodage et encodage en mémoire.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkBMPCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un buffer BMP en mémoire.
			 * Headers supportés : BITMAPCOREHEADER (12), BITMAPINFOHEADER (40),
			 * BITMAPV4HEADER (108), BITMAPV5HEADER (124).
			 * Bit depths : 1, 2, 4, 8 (indexé), 16, 24, 32 bpp.
			 * Compression : BI_RGB, BI_RLE4, BI_RLE8, BI_BITFIELDS.
			 * @param data Contenu complet du fichier BMP, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'image décodée PAR VALEUR, ou une image INVALIDE en cas d'échec.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;

			/**
			 * @fn Encode
			 * @brief Encode une NkImage en BMP vers un buffer mémoire.
			 * Format de sortie : 24 bpp (RGB) ou 32 bpp (RGBA) avec BITMAPV4HEADER.
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKBMPCODEC_H__
