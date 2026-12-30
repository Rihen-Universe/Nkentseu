// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkLtp.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La prédiction à long terme de SILK (LTP, RFC 6716 § 4.2.7.6), port fidèle de decode_pitch.c et de la
 *        partie LTP de decode_parameters.c.
 * @ingroup MediaModule
 * @note Retards de pitch par sous-trame (dictionnaires de contour selon la fréquence et la durée), coefficients du
 *       filtre LTP à 5 prises en Q14 (dictionnaires VQ), échelle LTP en Q14. Tables générées depuis la référence,
 *       exactes au bit.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKLTP_H__
#define __NKENTSEU_NKMEDIA_NKSILKLTP_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		// Accès aux tables pitch/LTP (définies dans NkSilkLtpTables.cpp).
		/**
		 * @struct NkSilkLtpTables
		 * @brief L'accès aux tables de pitch et de LTP (NkSilkLtpTables.cpp) ; aucun indice n'est borné.
		 * @ingroup MediaModule
		 */
		struct NkSilkLtpTables {
				// Codebook de contour aplati + taille (colonnes) selon Fs/nb_subfr.
				/**
				 * @fn CbLags
				 * @brief Le dictionnaire de contour, aplati, selon la fréquence et le nombre de sous-trames.
				 * @param Fs_kHz La fréquence interne en kHz.
				 * @param nb_subfr Le nombre de sous-trames.
				 * @param cbk_size Reçoit le nombre de colonnes.
				 * @return Le premier élément du dictionnaire.
				 */
				static const int8 *CbLags(int32 Fs_kHz, int32 nb_subfr, int32 *cbk_size);
				/**
				 * @fn LtpVq
				 * @brief Le dictionnaire VQ des gains LTP d'une périodicité, en Q7, 5 prises par entrée.
				 * @param perIndex La périodicité (0 à 2).
				 * @return Le premier élément du dictionnaire.
				 */
				static const int8 *LtpVq(int32 perIndex); // codebook VQ Q7 (5 taps/entrée)
				/**
				 * @fn LtpVqSize
				 * @brief Le nombre d'entrées du dictionnaire VQ d'une périodicité.
				 * @param perIndex La périodicité (0 à 2).
				 * @return 8, 16 ou 32.
				 */
				static int32 LtpVqSize(int32 perIndex); // 8 / 16 / 32
				/**
				 * @fn LtpScale
				 * @brief Le gain d'échelle LTP d'un indice.
				 * @param idx L'indice (0 à 2).
				 * @return Le gain en Q14.
				 */
				static int16 LtpScale(int32 idx); // gain d'échelle Q14
		};

		/**
		 * @struct NkSilkLtp
		 * @brief Le décodage des paramètres LTP : retards de pitch, coefficients et échelle.
		 * @ingroup MediaModule
		 */
		struct NkSilkLtp {
				static constexpr int32 kLtpOrder = 5;

				/**
				 * @fn DecodePitch
				 * @brief Les retards de pitch de chaque sous-trame (decode_pitch.c).
				 * @param lagIndex L'indice de retard.
				 * @param contourIndex L'indice de contour.
				 * @param pitch_lags Reçoit nb_subfr retards, bornés entre les retards minimal et maximal.
				 * @param Fs_kHz La fréquence interne en kHz.
				 * @param nb_subfr Le nombre de sous-trames.
				 */
				static void DecodePitch(int16 lagIndex, int8 contourIndex, int32 *pitch_lags, int32 Fs_kHz,
										int32 nb_subfr);
				/**
				 * @fn DecodeLtpGains
				 * @brief Les coefficients du filtre LTP de chaque sous-trame.
				 * @param PERIndex La périodicité, qui choisit le dictionnaire.
				 * @param LTPIndex L'indice dans le dictionnaire de chaque sous-trame.
				 * @param LTPCoef_Q14 Reçoit nb_subfr x 5 coefficients en Q14.
				 * @param nb_subfr Le nombre de sous-trames.
				 */
				static void DecodeLtpGains(int8 PERIndex, const int8 *LTPIndex, int16 *LTPCoef_Q14, int32 nb_subfr);
				/**
				 * @fn DecodeLtpScale
				 * @brief Le gain d'échelle LTP d'un indice.
				 * @param scaleIndex L'indice (0 à 2).
				 * @return Le gain en Q14.
				 */
				static int16 DecodeLtpScale(int8 scaleIndex);

				/**
				 * @fn SelfTest
				 * @brief Vérifie les retards (bornes), la taille et les valeurs des dictionnaires LTP, et l'échelle.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKLTP_H__
