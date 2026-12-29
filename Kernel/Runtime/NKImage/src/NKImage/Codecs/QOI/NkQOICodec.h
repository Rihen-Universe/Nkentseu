// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKQOICODEC_H__
#define __NKENTSEU_NKIMAGE_NKQOICODEC_H__
/**
 * @file    NkQOICodec.h
 * @author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief   Codec QOI (« Quite OK Image ») : format sans perte, simple et rapide, en lecture et en écriture.
 * @ingroup NKImage
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {
	/**
	 * @class NkQOICodec
	 * @brief Codec QOI : décodage et encodage en mémoire.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkQOICodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un QOI. Rend l'image PAR VALEUR ; image INVALIDE si échec.
			 * @param d Contenu complet du fichier QOI, lu pendant l'appel seulement.
			 * @param s Taille de `d` en octets.
			 * @return L'image décodée (RGB24 ou RGBA32 selon l'en-tête), ou une image INVALIDE.
			 */
			static NkImage Decode(const uint8 *d, usize s) noexcept;
			/**
			 * @fn Encode
			 * @brief Encode une image en QOI dans un tampon mémoire ; une image à 1 ou 2 canaux est d'abord convertie
			 * en RGBA32.
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 * @note Une image en flottants (RGB96_F, RGBA128_F) est convertie en RGB24 ou RGBA32 (25/12/2026 ;
			 *       avant, ses octets étaient lus tels quels comme des uint8).
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;
	};
} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKQOICODEC_H__
