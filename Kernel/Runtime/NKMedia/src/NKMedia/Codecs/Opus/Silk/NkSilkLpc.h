/**
 * @file NkSilkLpc.h
 * @brief Les calculs LPC de SILK (RFC 6716), port fidèle de bwexpander_32.c, LPC_fit.c, LPC_inv_pred_gain.c et
 *        NLSF2A.c.
 * @ingroup MediaModule
 * @note NLSF2A passe des NLSF Q15 aux coefficients LPC a_Q12 (filtre de blanchiment monique) par la table cosinus,
 *       la convolution polynomiale, l'ajustement et l'expansion de bande jusqu'à stabilité. Socle de la brique
 *       NLSF.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKLPC_H__
#define __NKENTSEU_NKMEDIA_NKSILKLPC_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkSilkLpc
		 * @brief Les outils LPC de SILK : expansion de bande, ajustement, stabilité, NLSF vers LPC.
		 * @ingroup MediaModule
		 */
		struct NkSilkLpc {
				static constexpr int32 kMaxOrderLpc = 24; ///< SILK_MAX_ORDER_LPC

				// Expansion de bande d'un filtre AR (sans le 1 de tête), chirp en Q16.
				/**
				 * @fn Bwexpander32
				 * @brief Expansion de bande d'un filtre AR (silk_bwexpander_32), sans le 1 de tête.
				 * @param ar Les d coefficients, modifiés sur place.
				 * @param d L'ordre.
				 * @param chirp_Q16 Le facteur d'expansion, en Q16.
				 */
				static void Bwexpander32(int32 *ar, int32 d, int32 chirp_Q16);

				// Ajuste les coefficients LPC (domaine QIN) en int16 (domaine QOUT),
				// bornant l'amplitude max pour tenir dans int16 (expansion si besoin).
				/**
				 * @fn LpcFit
				 * @brief Ramène des coefficients LPC du domaine QIN en int16 du domaine QOUT (silk_LPC_fit), avec
				 *        expansion de bande si un coefficient déborde.
				 * @param a_QOUT Reçoit les d coefficients.
				 * @param a_QIN Les coefficients d'entrée, modifiés si une expansion est nécessaire.
				 * @param QOUT Le format de sortie.
				 * @param QIN Le format d'entrée.
				 * @param d L'ordre.
				 */
				static void LpcFit(int16 *a_QOUT, int32 *a_QIN, int32 QOUT, int32 QIN, int32 d);

				// Gain de prédiction inverse (Q30) ; 0 si le filtre est instable.
				/**
				 * @fn LpcInversePredGain
				 * @brief Le gain de prédiction inverse (silk_LPC_inverse_pred_gain), test de stabilité.
				 * @param A_Q12 Les coefficients LPC en Q12.
				 * @param order L'ordre.
				 * @return Le gain en Q30 ; 0 si le filtre est instable.
				 */
				static int32 LpcInversePredGain(const int16 *A_Q12, int32 order);

				// NLSF (Q15, [d]) → coefficients LPC a_Q12 (monique, [d]). d = 10 ou 16.
				/**
				 * @fn Nlsf2a
				 * @brief Passe des NLSF aux coefficients LPC moniques (silk_NLSF2A).
				 * @param a_Q12 Reçoit les d coefficients en Q12.
				 * @param NLSF Les d NLSF en Q15.
				 * @param d L'ordre, 10 ou 16.
				 */
				static void Nlsf2a(int16 *a_Q12, const int16 *NLSF, int32 d);

				/**
				 * @fn SelfTest
				 * @brief Vérifie qu'un filtre trivialement instable donne un gain nul, et que des NLSF ordonnés et
				 *        régulièrement espacés donnent un filtre stable pour d = 10 et d = 16 (tout le chemin de
				 *        NLSF2A).
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKLPC_H__
