// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkOpusRange.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le codeur entropique d'Opus (RFC 6716, §4.1) : le décodeur, et l'encodeur qui sert aux allers-retours de
 *        vérification.
 * @ingroup MediaModule
 * @note Logique de libopus (entdec.c, entenc.c), réécrite. Les noms de champs suivent ceux de la référence.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKOPUSRANGE_H__
#define __NKENTSEU_NKMEDIA_NKOPUSRANGE_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		// Décodeur entropique (range decoder).
		/**
		 * @struct NkOpusRangeDecoder
		 * @brief Le décodeur à plage (ec_dec) : symboles par fréquences cumulées, bits à probabilité 2^-logp, tables
		 *        icdf, bits bruts lus depuis la fin du tampon, entiers uniformes.
		 * @ingroup MediaModule
		 */
		struct NkOpusRangeDecoder {
				const uint8 *buf = nullptr;
				uint32 storage = 0;
				uint32 offs = 0;
				uint32 end_offs = 0;
				uint32 end_window = 0;
				int32 nend_bits = 0;
				int32 nbits_total = 0;
				uint32 val = 0;
				uint32 rng = 0;
				uint32 ext = 0;
				int32 rem = 0;
				int32 error = 0;

				/**
				 * @fn Init
				 * @brief Démarre le décodage d'un tampon (ec_dec_init).
				 * @param buffer Les octets codés ; ils doivent rester valides pendant le décodage.
				 * @param storageBytes Leur nombre.
				 */
				void Init(const uint8 *buffer, uint32 storageBytes);
				/**
				 * @fn Decode
				 * @brief Première moitié du décodage d'un symbole de fréquence totale ft (ec_decode) ; appeler Update
				 *        ensuite.
				 * @param ft La fréquence totale.
				 * @return La fréquence cumulée fs où tombe le symbole.
				 */
				uint32 Decode(uint32 ft); // renvoie fs (cf. RFC), puis appeler Update
				/**
				 * @fn DecodeBin
				 * @brief Comme Decode, avec une fréquence totale de 2^bits (ec_decode_bin).
				 * @param bits Le logarithme en base 2 de la fréquence totale.
				 * @return La fréquence cumulée fs ; appeler Update ensuite.
				 */
				uint32 DecodeBin(uint32 bits); // ft = 1<<bits
				/**
				 * @fn Update
				 * @brief Seconde moitié du décodage d'un symbole (ec_dec_update).
				 * @param fl La fréquence cumulée basse du symbole retenu.
				 * @param fh Sa fréquence cumulée haute.
				 * @param ft La fréquence totale.
				 */
				void Update(uint32 fl, uint32 fh, uint32 ft);
				/**
				 * @fn DecodeBitLogp
				 * @brief Décode un bit qui vaut 1 avec la probabilité 2^-logp (ec_dec_bit_logp).
				 * @param logp L'exposant de la probabilité.
				 * @return Le bit (0 ou 1).
				 */
				int32 DecodeBitLogp(uint32 logp); // 1 bit avec proba 2^-logp
				/**
				 * @fn DecodeIcdf
				 * @brief Décode un symbole d'après une table icdf (ec_dec_icdf).
				 * @param icdf La table de fréquences cumulées inverses, décroissante et terminée par 0.
				 * @param ftb Le logarithme en base 2 de la fréquence totale.
				 * @return L'indice du symbole.
				 */
				int32 DecodeIcdf(const uint8 *icdf, uint32 ftb);
				/**
				 * @fn DecodeBits
				 * @brief Lit des bits bruts depuis la fin du tampon (ec_dec_bits).
				 * @param bits Leur nombre.
				 * @return Leur valeur.
				 */
				uint32 DecodeBits(uint32 bits); // bits bruts (depuis la fin du buffer)
				/**
				 * @fn DecodeUint
				 * @brief Décode un entier uniforme dans [0, ft) (ec_dec_uint).
				 * @param ft La borne exclue.
				 * @return L'entier ; ft - 1 si la valeur lue dépasse la borne, et error passe alors à 1.
				 */
				uint32 DecodeUint(uint32 ft); // entier uniforme [0, ft)
				/**
				 * @fn Tell
				 * @brief Le nombre de bits consommés (ec_tell).
				 * @return nbits_total - ilog(rng).
				 */
				int32 Tell() const; // bits consommés (ec_tell) = nbits_total - ilog(rng)
				/**
				 * @fn TellFrac
				 * @brief Le nombre de bits consommés, en huitièmes de bit (ec_tell_frac).
				 * @return Ce nombre.
				 */
				uint32 TellFrac() const; // bits consommés en 1/8 de bit (ec_tell_frac, BITRES=3)
		};

		// Encodeur entropique (range encoder) — pour les tests d'aller-retour.
		/**
		 * @struct NkOpusRangeEncoder
		 * @brief Le codeur à plage (ec_enc), qui sert aux allers-retours de vérification.
		 * @ingroup MediaModule
		 * @note error passe à -1 si le tampon est trop petit.
		 */
		struct NkOpusRangeEncoder {
				uint8 *buf = nullptr;
				uint32 storage = 0;
				uint32 offs = 0;
				uint32 end_offs = 0;
				uint32 end_window = 0;
				int32 nend_bits = 0;
				int32 nbits_total = 0;
				uint32 val = 0;
				uint32 rng = 0;
				uint32 ext = 0;
				int32 rem = 0;
				int32 error = 0;

				/**
				 * @fn Init
				 * @brief Démarre le codage dans un tampon (ec_enc_init).
				 * @param buffer Le tampon de sortie.
				 * @param sizeBytes Sa taille.
				 */
				void Init(uint8 *buffer, uint32 sizeBytes);
				/**
				 * @fn Encode
				 * @brief Code un symbole d'intervalle [fl, fh) sur une fréquence totale ft (ec_encode).
				 * @param fl La fréquence cumulée basse.
				 * @param fh La fréquence cumulée haute.
				 * @param ft La fréquence totale.
				 */
				void Encode(uint32 fl, uint32 fh, uint32 ft);
				/**
				 * @fn EncodeBin
				 * @brief Comme Encode, avec une fréquence totale de 2^bits (ec_encode_bin).
				 * @param fl La fréquence cumulée basse.
				 * @param fh La fréquence cumulée haute.
				 * @param bits Le logarithme en base 2 de la fréquence totale.
				 */
				void EncodeBin(uint32 fl, uint32 fh, uint32 bits);
				/**
				 * @fn EncodeBitLogp
				 * @brief Code un bit de probabilité 2^-logp d'être à 1 (ec_enc_bit_logp).
				 * @param v Le bit.
				 * @param logp L'exposant de la probabilité.
				 */
				void EncodeBitLogp(int32 v, uint32 logp);
				/**
				 * @fn EncodeIcdf
				 * @brief Code un symbole d'après une table icdf (ec_enc_icdf).
				 * @param s L'indice du symbole.
				 * @param icdf La table de fréquences cumulées inverses.
				 * @param ftb Le logarithme en base 2 de la fréquence totale.
				 */
				void EncodeIcdf(int32 s, const uint8 *icdf, uint32 ftb);
				/**
				 * @fn EncodeBits
				 * @brief Écrit des bits bruts, rangés depuis la fin du tampon (ec_enc_bits).
				 * @param fl La valeur.
				 * @param bits Le nombre de bits.
				 */
				void EncodeBits(uint32 fl, uint32 bits);
				/**
				 * @fn EncodeUint
				 * @brief Code un entier uniforme dans [0, ft) (ec_enc_uint).
				 * @param fl L'entier.
				 * @param ft La borne exclue.
				 */
				void EncodeUint(uint32 fl, uint32 ft);
				/**
				 * @fn Done
				 * @brief Termine le flux : vide les bits en attente et met à zéro l'espace libre entre les deux flux
				 *        (ec_enc_done).
				 */
				void Done();

				/**
				 * @fn RangeBytes
				 * @brief Le nombre d'octets écrits, aux deux bouts du tampon.
				 * @return offs + end_offs.
				 */
				uint32 RangeBytes() const {
					return offs + end_offs;
				}
		};

		/**
		 * @struct NkOpusRange
		 * @brief Le point d'entrée de la vérification du codeur à plage.
		 * @ingroup MediaModule
		 */
		struct NkOpusRange {
				/**
				 * @fn SelfTest
				 * @brief Code puis décode une séquence de symboles icdf, de bits bruts et d'entiers uniformes.
				 * @return true si l'aller-retour rend la séquence à l'identique.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKOPUSRANGE_H__
