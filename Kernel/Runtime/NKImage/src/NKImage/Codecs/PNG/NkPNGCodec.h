// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKPNGCODEC_H__
#define __NKENTSEU_NKIMAGE_NKPNGCODEC_H__
/**
 * @File    NkPNGCodec.h
 * @Brief   Codec PNG — décodage et encodage RFC 2083.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @class NkPNGCodec
	 * @brief Codec PNG (RFC 2083) : lecture et écriture en mémoire.
	 * @note La table CRC du PNG est calculée à la compilation et vit en lecture seule (25/12/2026) :
	 *       décoder ou encoder depuis plusieurs fils ne demande plus de premier appel préalable.
	 */
	class NKENTSEU_IMAGE_API NkPNGCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode un buffer PNG en mémoire.
			 * @param data  Pointeur vers les données brutes du fichier PNG.
			 * @param size  Taille en octets.
			 * @return L'image décodée PAR VALEUR (se libère toute seule), ou une
			 *         image INVALIDE (IsValid()==false) en cas d'échec.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;

			/**
			 * @fn Encode
			 * @brief Encode une NkImage en PNG vers un buffer mémoire.
			 * @param img     Image source (tout format de pixel entier).
			 * @param out     Buffer de sortie alloué via l'allocateur NKMemory
			 *                (nkentseu::memory::NkAlloc). L'appelant DOIT le
			 *                libérer avec `nkentseu::memory::NkFree(out)`.
			 *                NE PAS utiliser `std::free` / `delete[]` :
			 *                l'allocateur custom n'est pas compatible avec le
			 *                heap CRT et un free CRT cause une heap corruption
			 *                (crash c0000374 sur Windows).
			 * @param outSize Taille du buffer de sortie.
			 * @return true si succès.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKPNGCODEC_H__
