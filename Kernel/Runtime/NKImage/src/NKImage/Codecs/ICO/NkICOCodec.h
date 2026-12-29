// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKICOCODEC_H__
#define __NKENTSEU_NKIMAGE_NKICOCODEC_H__
/**
 * @File    NkICOCodec.h
 * @Brief   Codec ICO/CUR — lecture seule, sélectionne la plus grande image.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * Supporte les embeds PNG et BMP DIB dans les fichiers ICO/CUR.
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkICOCodec
	 * @brief Codec ICO et CUR : lecture seule, en mémoire.
	 * @note Garde l'entrée de plus grande résolution ; elle peut être un PNG ou un BMP DIB.
	 */
	class NKENTSEU_IMAGE_API NkICOCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un fichier ICO ou CUR en mémoire, en retenant l'entrée de plus grande résolution (PNG ou
			 * BMP DIB).
			 * @param data Contenu complet du fichier, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'image décodée PAR VALEUR ; en cas d'échec elle est INVALIDE (IsValid()==false), jamais nullptr.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKICOCODEC_H__
