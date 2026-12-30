// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkH264BitReader.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le lecteur de bits, bit de poids fort d'abord, du décodeur H.264 (le pendant de NkH264BitWriter).
 * @ingroup MediaModule
 * @note Il lit un RBSP déjà débarrassé de ses octets d'émulation (00 00 03). Il fournit la lecture de n bits,
 *       l'Exp-Golomb ue(v) et se(v), et la lecture sans consommer (Peek) qu'exige le décodage des VLC de CAVLC.
 *       Tout est dans l'en-tête.
 * @note Exemple compilé : Docs/exemples/Runtime/NKMedia/exp_golomb.cpp
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264BITREADER_H__
#define __NKENTSEU_NKMEDIA_NKH264BITREADER_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkH264BitReader
		 * @brief Un curseur de lecture bit à bit sur un RBSP H.264 ; au-delà de la fin, les bits lus valent 0.
		 * @ingroup MediaModule
		 */
		struct NkH264BitReader {
				const uint8 *data = nullptr;
				usize sizeBits = 0;
				usize pos = 0; // position courante en bits

				NkH264BitReader() = default;

				NkH264BitReader(const uint8 *d, usize nbytes) : data(d), sizeBits(nbytes * 8), pos(0) {
				}

				/**
				 * @fn Eof
				 * @brief Dit si la lecture a atteint la fin.
				 * @return true si la position est au-delà du dernier bit.
				 */
				bool Eof() const {
					return pos >= sizeBits;
				}

				/**
				 * @fn BitsLeft
				 * @brief Le nombre de bits qui restent à lire.
				 * @return Les bits restants ; 0 en fin de données.
				 */
				usize BitsLeft() const {
					return (pos < sizeBits) ? (sizeBits - pos) : 0;
				}

				// §7.2 more_rbsp_data() : reste-t-il des donnees AVANT le rbsp_stop_one_bit ?
				// Vrai s'il existe un bit a 1 quelque part apres la position courante (le dernier 1
				// du RBSP est le stop bit ; tout ce qui precede est de la vraie donnee).
				/**
				 * @fn MoreRbspData
				 * @brief more_rbsp_data() (§ 7.2) : reste-t-il des données avant le bit d'arrêt du RBSP ?
				 * @return true s'il reste au moins un bit avant le dernier bit à 1.
				 */
				bool MoreRbspData() const {
					if (pos >= sizeBits)
						return false;
					usize last = sizeBits; // position (exclue) du dernier bit a 1
					while (last > pos) {
						const usize p = last - 1;
						if ((data[p >> 3] >> (7 - (p & 7))) & 1u)
							break;
						--last;
					}
					// last-1 = index du stop bit ; il reste de la donnee si pos < last-1.
					return (last > pos + 1);
				}

				/**
				 * @fn U1
				 * @brief Lit un bit.
				 * @return Le bit lu ; 0 en fin de données, sans avancer.
				 */
				uint32 U1() {
					if (pos >= sizeBits)
						return 0;
					const uint32 b = (data[pos >> 3] >> (7 - (pos & 7))) & 1u;
					++pos;
					return b;
				}

				/**
				 * @fn U
				 * @brief Lit n bits, poids fort d'abord.
				 * @param n Le nombre de bits, 32 au plus.
				 * @return La valeur lue.
				 */
				uint32 U(int32 n) {
					uint32 v = 0;
					for (int32 i = 0; i < n; ++i)
						v = (v << 1) | U1();
					return v;
				}

				// Lit sans consommer (jusqu'à 24 bits) — pour matcher les VLC.
				/**
				 * @fn Peek
				 * @brief Lit n bits sans avancer, pour reconnaître un VLC.
				 * @param n Le nombre de bits (24 au plus en pratique).
				 * @return La valeur lue ; les bits au-delà de la fin valent 0.
				 */
				uint32 Peek(int32 n) const {
					uint32 v = 0;
					usize p = pos;
					for (int32 i = 0; i < n; ++i) {
						const uint32 b = (p < sizeBits) ? ((data[p >> 3] >> (7 - (p & 7))) & 1u) : 0u;
						v = (v << 1) | b;
						++p;
					}
					return v;
				}

				/**
				 * @fn Skip
				 * @brief Avance de n bits, sans borne.
				 * @param n Le nombre de bits à sauter.
				 */
				void Skip(int32 n) {
					pos += (usize)n;
				}

				// Exp-Golomb non signé ue(v).
				/**
				 * @fn UE
				 * @brief Lit un Exp-Golomb non signé, ue(v).
				 * @return La valeur lue.
				 * @note Le nombre de zéros de tête n'est pas borné : un flux corrompu de 32 zéros ou plus fait un
				 *       décalage 1u << 32, indéfini en C++ (constat du 24/12/2026, non corrigé).
				 */
				uint32 UE() {
					int32 z = 0;
					while (pos < sizeBits && U1() == 0)
						++z;
					uint32 v = 0;
					for (int32 i = 0; i < z; ++i)
						v = (v << 1) | U1();
					return ((1u << z) - 1u) + v;
				}

				// Exp-Golomb signé se(v).
				/**
				 * @fn SE
				 * @brief Lit un Exp-Golomb signé, se(v).
				 * @return La valeur lue : k impair donne (k + 1) / 2, k pair donne -k / 2.
				 */
				int32 SE() {
					const uint32 k = UE();
					return (k & 1) ? (int32)((k + 1) / 2) : -(int32)(k / 2);
				}
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264BITREADER_H__
