// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKPPMCODEC_H__
#define __NKENTSEU_NKIMAGE_NKPPMCODEC_H__
/**
 * @File    NkPPMCodec.h
 * @Brief   Codec PPM/PGM/PBM — formats NetPBM P1-P6.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkPPMCodec
	 * @brief Codec Netpbm (PBM, PGM, PPM) : lecture des variantes P1 à P6 en mémoire,
	 *        écriture binaire P5 ou P6 dans un fichier.
	 */
	class NKENTSEU_IMAGE_API NkPPMCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un fichier Netpbm (PBM, PGM ou PPM, variantes P1 à P6) en mémoire.
			 * P1/P4 : bitmap noir/blanc → NK_ImagePixelFormat_Gray_8
			 * P2/P5 : grayscale → NK_ImagePixelFormat_Gray_8
			 * P3/P6 : RGB couleur → NK_ImagePixelFormat_RGB24
			 * @param data Contenu complet du fichier, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'image décodée PAR VALEUR, ou une image INVALIDE en cas d'échec.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;

			/**
			 * @fn Encode
			 * @brief Écrit une image en Netpbm binaire dans un fichier : PGM (P5) pour une image grise, PPM (P6) sinon.
			 * @param img Image à écrire.
			 * @param path Chemin du fichier de sortie (remplacé s'il existe).
			 * @return true si l'image est valide et que le fichier a été écrit.
			 */
			static bool Encode(const NkImage &img, const char *path) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKPPMCODEC_H__
