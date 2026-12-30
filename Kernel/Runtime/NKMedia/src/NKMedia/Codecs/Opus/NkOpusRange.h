/**
 * @file NkOpusRange.h
 * @brief Le codeur entropique d'Opus (RFC 6716, §4.1) : le décodeur, et l'encodeur qui sert aux allers-retours de
 *        vérification.
 * @ingroup MediaModule
 * @note Logique de libopus (entdec.c, entenc.c), réécrite. Les noms de champs suivent ceux de la référence.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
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
				const uint8 *buf = nullptr; ///< Le tampon lu.
				uint32 storage = 0; ///< Taille du tampon.
				uint32 offs = 0; ///< Position de lecture depuis le début.
				uint32 end_offs = 0; ///< Octets bruts lus depuis la fin.
				uint32 end_window = 0; ///< Fenêtre des bits bruts lus depuis la fin.
				int32 nend_bits = 0; ///< Bits disponibles dans cette fenêtre.
				int32 nbits_total = 0; ///< Total des bits consommés.
				uint32 val = 0; ///< Valeur courante du décodeur arithmétique.
				uint32 rng = 0; ///< Taille de l'intervalle courant.
				uint32 ext = 0; ///< Facteur d'échelle du dernier symbole décodé.
				int32 rem = 0; ///< Dernier octet lu, pas encore consommé en entier.
				int32 error = 0; ///< Non nul si une erreur de décodage est apparue.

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

		// Encodeur entropique (range encoder) : pour les tests d'aller-retour.
		/**
		 * @struct NkOpusRangeEncoder
		 * @brief Le codeur à plage (ec_enc), qui sert aux allers-retours de vérification.
		 * @ingroup MediaModule
		 * @note error passe à -1 si le tampon est trop petit.
		 */
		struct NkOpusRangeEncoder {
				uint8 *buf = nullptr; ///< Le tampon écrit.
				uint32 storage = 0; ///< Taille du tampon.
				uint32 offs = 0; ///< Position d'écriture depuis le début.
				uint32 end_offs = 0; ///< Octets bruts écrits depuis la fin.
				uint32 end_window = 0; ///< Fenêtre des bits bruts en attente.
				int32 nend_bits = 0; ///< Bits occupés dans cette fenêtre.
				int32 nbits_total = 0; ///< Total des bits écrits.
				uint32 val = 0; ///< Borne basse de l'intervalle courant.
				uint32 rng = 0; ///< Taille de l'intervalle courant.
				uint32 ext = 0; ///< Nombre d'octets 0xFF en attente de propagation de retenue.
				int32 rem = 0; ///< Octet en attente de retenue (-1 : aucun).
				int32 error = 0; ///< Non nul si le tampon a débordé.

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
