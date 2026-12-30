// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkH264BitWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'écrivain de bits H.264 (ISO/IEC 14496-10) : bit de poids fort d'abord, Exp-Golomb, unités NAL en
 *        Annex-B avec prévention d'émulation.
 * @ingroup MediaModule
 * @note Base de l'encodeur H.264 écrit sans ffmpeg. Les unités NAL commencent par 00 00 00 01 ; un 0x03 est
 *       inséré après deux 0x00 suivis d'un octet <= 0x03. Algorithmes réécrits à la sauce Nkentseu (référence
 *       lue : minih264 de lieff, norme H.264).
 * @note Exemple compilé : Docs/exemples/Runtime/NKMedia/exp_golomb.cpp
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264BITWRITER_H__
#define __NKENTSEU_NKMEDIA_NKH264BITWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		// Écrit les bits d'un RBSP (Raw Byte Sequence Payload), puis encapsule en NAL.
		/**
		 * @struct NkH264BitWriter
		 * @brief Écrit les bits d'un RBSP (Raw Byte Sequence Payload), puis l'encapsule en unité NAL.
		 * @ingroup MediaModule
		 */
		struct NkH264BitWriter {
			public:
				/**
				 * @fn Clear
				 * @brief Vide le RBSP et l'octet en cours.
				 */
				void Clear() {
					mRbsp.Clear();
					mAcc = 0;
					mNbits = 0;
				}

				// n bits (0..32) de `value`, MSB en premier.
				/**
				 * @fn PutBits
				 * @brief Écrit les n bits de poids faible d'une valeur, poids fort d'abord.
				 * @param value La valeur.
				 * @param n Le nombre de bits, de 0 à 32.
				 */
				void PutBits(uint32 value, int32 n) {
					for (int32 i = n - 1; i >= 0; --i) {
						mAcc = (uint8)((mAcc << 1) | ((value >> i) & 1u));
						if (++mNbits == 8) {
							mRbsp.PushBack(mAcc);
							mAcc = 0;
							mNbits = 0;
						}
					}
				}

				/**
				 * @fn PutFlag
				 * @brief Écrit un drapeau d'un bit.
				 * @param b Non nul pour écrire 1.
				 */
				void PutFlag(int32 b) {
					PutBits(b ? 1u : 0u, 1);
				}

				// ue(v) — Exp-Golomb non signé (§9.1) : size = ilog2(val+1)+1 ; émet 2*size-1 bits de val+1.
				/**
				 * @fn Ue
				 * @brief Écrit un Exp-Golomb non signé, ue(v) (§ 9.1) : 2 x size - 1 bits de val + 1.
				 * @param val La valeur.
				 * @note Vérifié au 24/12/2026 : au-delà de 65534, le code dépasse 32 bits et PutBits décale de 32
				 *       ou plus (indéfini en C++) ; 0xFFFFFFFF n'écrit rien. Constat non corrigé.
				 */
				void Ue(uint32 val) {
					uint32 v = val + 1;
					int32 size = 0;
					uint32 t = v;
					while (t) {
						++size;
						t >>= 1;
					}
					PutBits(v, 2 * size - 1);
				}

				// se(v) — Exp-Golomb signé : 0→0, 1→1, -1→2, 2→3, -2→4…
				/**
				 * @fn Se
				 * @brief Écrit un Exp-Golomb signé, se(v) : 0 donne 0, 1 donne 1, -1 donne 2, 2 donne 3, etc.
				 * @param val La valeur.
				 */
				void Se(int32 val) {
					uint32 u = (val <= 0) ? (uint32)(-2 * val) : (uint32)(2 * val - 1);
					Ue(u);
				}

				// Copie les octets bruts (bit-packés MSB-first, dernier octet aligné à gauche) SANS
				// encapsulation NAL ni anti-émulation — utile pour tester/relire directement les bits.
				/**
				 * @fn Finalize
				 * @brief Copie les octets écrits, dernier octet complété par des 0, sans NAL ni anti-émulation ;
				 *        utile pour relire les bits dans un test.
				 * @param out Vidé puis rempli des octets.
				 * @note L'écrivain n'est pas vidé.
				 */
				void Finalize(NkVector<uint8> &out) {
					out.Clear();
					for (uint64 i = 0; i < mRbsp.Size(); ++i)
						out.PushBack(mRbsp[i]);
					if (mNbits != 0)
						out.PushBack((uint8)(mAcc << (8 - mNbits)));
				}

				// rbsp_trailing_bits : bit '1' puis remplissage '0' jusqu'à l'octet.
				/**
				 * @fn TrailingBits
				 * @brief Écrit rbsp_trailing_bits : un bit 1 puis des 0 jusqu'à la fin de l'octet.
				 */
				void TrailingBits() {
					PutBits(1, 1);
					while (mNbits != 0)
						PutBits(0, 1);
				}

				// Termine le RBSP (aligne) et l'ENCAPSULE en NAL Annex-B dans `out` :
				// start code 00 00 00 01 + (nal_ref_idc<<5 | nal_unit_type) + RBSP avec anti-émulation.
				/**
				 * @fn EmitNal
				 * @brief Aligne le RBSP, l'ajoute à out en unité NAL Annex-B, puis vide l'écrivain.
				 * @param out Reçoit, à la suite, le code de départ, l'octet d'en-tête et le RBSP avec anti-émulation.
				 * @param nalRefIdc nal_ref_idc (2 bits).
				 * @param nalUnitType nal_unit_type (5 bits).
				 * @note Le RBSP des slices, SPS et PPS doit déjà finir par TrailingBits.
				 */
				void EmitNal(NkVector<uint8> &out, int32 nalRefIdc, int32 nalUnitType) {
					// Aligne (le RBSP doit déjà finir sur TrailingBits pour les slices/SPS/PPS).
					if (mNbits != 0) {
						mRbsp.PushBack((uint8)(mAcc << (8 - mNbits)));
						mAcc = 0;
						mNbits = 0;
					}
					out.PushBack(0x00);
					out.PushBack(0x00);
					out.PushBack(0x00);
					out.PushBack(0x01);
					out.PushBack((uint8)(((nalRefIdc & 3) << 5) | (nalUnitType & 0x1F)));
					// Anti-émulation : insérer 0x03 après deux 0x00 consécutifs suivis de <=0x03.
					int32 zeros = 0;
					for (uint64 i = 0; i < mRbsp.Size(); ++i) {
						const uint8 b = mRbsp[i];
						if (zeros >= 2 && b <= 0x03) {
							out.PushBack(0x03);
							zeros = 0;
						}
						out.PushBack(b);
						zeros = (b == 0x00) ? (zeros + 1) : 0;
					}
					Clear();
				}

			private:
				NkVector<uint8> mRbsp;
				uint8 mAcc = 0;
				int32 mNbits = 0;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264BITWRITER_H__
