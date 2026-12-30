// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacBitReader.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le lecteur de bits du décodeur AAC-LC, poids fort d'abord, miroir en lecture de NkBitWriter.
 * @ingroup MediaModule
 * @note Il pointe dans un tampon en lecture seule sans le copier ; au-delà de la fin il rend des 0 et continue
 *       d'avancer, pour que Tell et Overrun montrent la surconsommation.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACBITREADER_H__
#define __NKENTSEU_NKMEDIA_NKAACBITREADER_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkAacBitReader
		 * @brief Un lecteur de bits, poids fort d'abord, sur un tampon d'octets.
		 * @ingroup MediaModule
		 */
		struct NkAacBitReader {
			public:
				NkAacBitReader() = default;

				NkAacBitReader(const uint8 *data, usize sizeBytes) {
					Init(data, sizeBytes);
				}

				/**
				 * @fn Init
				 * @brief Place le lecteur au début d'un tampon.
				 * @param data Le tampon ; il doit rester valide pendant la lecture.
				 * @param sizeBytes Sa taille en octets.
				 */
				void Init(const uint8 *data, usize sizeBytes) {
					mData = data;
					mSizeBits = (uint64)sizeBytes * 8u;
					mPos = 0;
				}

				// Lit `n` bits (0..32), MSB en premier. Au-delà de la fin → complète avec des 0.
				/**
				 * @fn ReadBits
				 * @brief Lit n bits, poids fort d'abord.
				 * @param n Le nombre de bits (0 à 32).
				 * @return Leur valeur ; les bits au-delà de la fin valent 0.
				 */
				uint32 ReadBits(int32 n) {
					uint32 v = 0;
					for (int32 i = 0; i < n; ++i)
						v = (v << 1) | ReadBit();
					return v;
				}

				// Lit 1 bit. 0 si hors flux.
				/**
				 * @fn ReadBit
				 * @brief Lit un bit.
				 * @return Le bit ; 0 au-delà de la fin (la position avance quand même).
				 */
				uint32 ReadBit() {
					if (mPos >= mSizeBits) {
						++mPos; // continue à avancer pour que Tell() reflète la surconsommation
						return 0;
					}
					const uint64 byteIdx = mPos >> 3;
					const int32 bitIdx = 7 - (int32)(mPos & 7u); // MSB-first
					++mPos;
					return (uint32)((mData[byteIdx] >> bitIdx) & 1u);
				}

				// Consulte `n` bits sans avancer.
				/**
				 * @fn PeekBits
				 * @brief Consulte n bits sans avancer.
				 * @param n Le nombre de bits (0 à 32).
				 * @return Leur valeur.
				 */
				uint32 PeekBits(int32 n) {
					const uint64 saved = mPos;
					const uint32 v = ReadBits(n);
					mPos = saved;
					return v;
				}

				// Avance de `n` bits (peut dépasser la fin).
				/**
				 * @fn SkipBits
				 * @brief Avance de n bits, au besoin au-delà de la fin.
				 * @param n Le nombre de bits.
				 */
				void SkipBits(int32 n) {
					mPos += (uint64)n;
				}

				// Aligne sur le prochain octet (jette les bits de bourrage).
				/**
				 * @fn ByteAlign
				 * @brief Avance jusqu'au bord d'octet suivant (les bits de bourrage sont jetés).
				 */
				void ByteAlign() {
					if (mPos & 7u)
						mPos = (mPos + 7u) & ~(uint64)7u;
				}

				/**
				 * @fn Tell
				 * @brief La position courante.
				 * @return Le nombre de bits lus ou sautés depuis le début.
				 */
				uint64 Tell() const {
					return mPos;
				}

				/**
				 * @fn BitsLeft
				 * @brief Le nombre de bits restants.
				 * @return Ce nombre ; 0 si la fin est atteinte ou dépassée.
				 */
				uint64 BitsLeft() const {
					return mPos < mSizeBits ? (mSizeBits - mPos) : 0;
				}

				/**
				 * @fn Overrun
				 * @brief Dit si la lecture a dépassé la fin.
				 * @return true si la position est au-delà de la fin.
				 */
				bool Overrun() const {
					return mPos > mSizeBits;
				}

				/**
				 * @fn SelfTest
				 * @brief Vérifie un aller-retour de champs de largeurs variées, PeekBits sans avance, ByteAlign,
				 *        SkipBits, BitsLeft et la lecture au-delà de la fin.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();

			private:
				const uint8 *mData = nullptr;
				uint64 mSizeBits = 0;
				uint64 mPos = 0;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACBITREADER_H__
