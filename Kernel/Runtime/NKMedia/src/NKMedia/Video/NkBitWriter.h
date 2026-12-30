// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkBitWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Écriture de bits, bit de poids fort d'abord, pour les codecs vidéo de la famille MPEG (codes VLC, Huffman).
 * @ingroup MediaModule
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKBITWRITER_H__
#define __NKENTSEU_NKMEDIA_NKBITWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkBitWriter
		 * @brief Accumule des bits, bit de poids fort d'abord, dans un tampon d'octets qui grandit.
		 * @ingroup MediaModule
		 */
		struct NkBitWriter {
			public:
				/**
				 * @fn PutBits
				 * @brief Écrit les n bits de poids faible de value, le plus fort d'abord.
				 * @param value La valeur dont on écrit les bits.
				 * @param n Nombre de bits, de 0 à 32.
				 */
				void PutBits(uint32 value, int32 n) {
					for (int32 i = n - 1; i >= 0; --i) {
						mAcc = (uint8)((mAcc << 1) | ((value >> i) & 1u));
						if (++mNbits == 8) {
							mBytes.PushBack(mAcc);
							mAcc = 0;
							mNbits = 0;
						}
					}
				}

				/**
				 * @fn AlignByteZero
				 * @brief Complète l'octet en cours par des bits à 0 (avant un code de début).
				 */
				void AlignByteZero() {
					while (mNbits != 0)
						PutBits(0, 1);
				}

				/**
				 * @fn PutStartCode
				 * @brief Aligne sur l'octet, puis écrit un code de début de 32 bits : 00 00 01 et code.
				 * @param code Le dernier octet du code de début.
				 */
				void PutStartCode(uint8 code) {
					AlignByteZero();
					mBytes.PushBack(0x00);
					mBytes.PushBack(0x00);
					mBytes.PushBack(0x01);
					mBytes.PushBack(code);
				}

				/**
				 * @fn Data
				 * @brief Donne les octets complets écrits jusqu'ici (sans l'octet en cours).
				 * @return Un pointeur dans le tampon, valable jusqu'à la prochaine écriture ou Clear.
				 */
				const uint8 *Data() const {
					return mBytes.Data();
				}

				/**
				 * @fn Size
				 * @brief Donne le nombre d'octets complets écrits.
				 * @return La taille du tampon, en octets.
				 */
				usize Size() const {
					return (usize)mBytes.Size();
				}

				/**
				 * @fn BitPos
				 * @brief Donne le nombre de bits déjà posés dans l'octet en cours.
				 * @return Une valeur de 0 à 7 ; 0 quand l'écriture est alignée sur l'octet.
				 */
				int32 BitPos() const {
					return mNbits;
				}

				/**
				 * @fn Clear
				 * @brief Vide le tampon et l'octet en cours.
				 */
				void Clear() {
					mBytes.Clear();
					mAcc = 0;
					mNbits = 0;
				}

			private:
				NkVector<uint8> mBytes;
				uint8 mAcc = 0;
				int32 mNbits = 0;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKBITWRITER_H__
