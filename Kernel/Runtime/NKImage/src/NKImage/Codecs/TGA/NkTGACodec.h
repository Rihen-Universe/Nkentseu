// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKTGACODEC_H__
#define __NKENTSEU_NKIMAGE_NKTGACODEC_H__
/**
 * @File    NkTGACodec.h
 * @Brief   Codec TGA (Truevision TARGA) — lecture + écriture.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * Types supportés en lecture :
 *   Type 1  (color-mapped)       + Type 9  (color-mapped RLE)
 *   Type 2  (true-color)         + Type 10 (true-color RLE)
 *   Type 3  (grayscale)          + Type 11 (grayscale RLE)
 *   15/16 bpp RGB555 → RGB24
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkTGACodec
	 * @brief Codec TGA (Truevision) : décodage et encodage en mémoire.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkTGACodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un TGA. Rend l'image PAR VALEUR ; image INVALIDE si échec.
			 * @param data Contenu complet du fichier TGA, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'image décodée, ou une image INVALIDE.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;
			/**
			 * @fn Encode
			 * @brief Encode une image en TGA non compressé : niveaux de gris (type 3, 8 bits) pour une image à un
			 * canal, couleurs vraies (type 2, 24 ou 32 bits) sinon.
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKTGACODEC_H__
