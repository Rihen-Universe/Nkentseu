/**
 * @file NkSilkSynthesis.h
 * @brief Le cœur de traitement du signal de SILK (RFC 6716 § 4.2.7.9), port fidèle de decode_core.c et de
 *        LPC_analysis_filter.c.
 * @ingroup MediaModule
 * @note Des paramètres décodés (excitation, gains, LPC, LTP, retards de pitch) au PCM : reconstruction de
 *       l'excitation (décalage et signe par graine LCG), prédiction à long terme (trames voisées), filtre de
 *       synthèse LPC, mise à l'échelle par le gain. L'état persiste entre trames (mémoire LTP, état LPC,
 *       historique de sortie pour le reblanchiment).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKSYNTHESIS_H__
#define __NKENTSEU_NKMEDIA_NKSILKSYNTHESIS_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		// État du décodeur SILK (buffers persistants + config de trame).
		/**
		 * @struct NkSilkDecoderState
		 * @brief L'état du décodeur SILK : configuration de trame et tampons persistants.
		 * @ingroup MediaModule
		 */
		struct NkSilkDecoderState {
				static constexpr int32 kMaxLpcOrder = 16; ///< Ordre maximal du filtre de prédiction linéaire.
				static constexpr int32 kMaxSubfrLength = 80;   ///< 16 kHz × 5 ms
				static constexpr int32 kMaxFrameLength = 320;  ///< 16 kHz × 20 ms
				static constexpr int32 kMaxLtpMemLength = 320; ///< 16 kHz × 20 ms

				/// @brief Fréquence en kHz, nombre de sous-trames et ordre de prédiction linéaire.
				int32 Fs_kHz = 16, nb_subfr = 4, LPC_order = 16;
				/// @brief Longueurs d'une sous-trame, d'une trame et de la mémoire à long terme.
				int32 subfr_length = 80, frame_length = 320, ltp_mem_length = 320;
				/// @brief Gain précédent (Q16), type de signal précédent, retard précédent et nombre de trames perdues.
				int32 prev_gain_Q16 = 65536, prevSignalType = 0, lagPrev = 100, lossCnt = 0;
				/// @brief Indices de la trame courante.
				int32 signalType = 0, quantOffsetType = 0, NLSFInterpCoef_Q2 = 4, Seed = 0;
				/// @brief Buffers persistants.
				int32 exc_Q14[kMaxFrameLength];
				int32 sLPC_Q14_buf[kMaxLpcOrder]; ///< Mémoire du filtre de synthèse (Q14).
				int16 outBuf[kMaxLtpMemLength + kMaxFrameLength]; ///< Sorties passées, pour la prédiction à long terme.

				/**
				 * @fn Configure
				 * @brief Fixe la configuration (longueurs de sous-trame, de trame et de mémoire LTP), puis remet
				 *        l'état à zéro.
				 * @param fs_kHz La fréquence interne en kHz.
				 * @param nbSubfr Le nombre de sous-trames.
				 * @param lpcOrder L'ordre LPC.
				 */
				void Configure(int32 fs_kHz, int32 nbSubfr, int32 lpcOrder);
				/**
				 * @fn Reset
				 * @brief Remet à zéro les tampons et l'état entre trames (gain précédent 65536, retard 100).
				 */
				void Reset();
		};

		/**
		 * @struct NkSilkSynthesis
		 * @brief La synthèse d'une trame SILK à partir des paramètres décodés.
		 * @ingroup MediaModule
		 */
		struct NkSilkSynthesis {
				static constexpr int32 kLtpOrder = 5; ///< Nombre de coefficients du filtre à long terme.

				// Cœur : produit xq[frame_length] à partir des paramètres décodés.
				//   PredCoef_Q12[2][order] : LPC des 2 demi-trames.
				//   LTPCoef_Q14[nb_subfr*5], Gains_Q16[nb_subfr], pitchL[nb_subfr].
				/**
				 * @fn DecodeCore
				 * @brief silk_decode_core : produit frame_length échantillons à partir des paramètres décodés.
				 * @param s L'état du décodeur, lu puis mis à jour.
				 * @param PredCoef_Q12 Les LPC des deux demi-trames, en Q12.
				 * @param LTPCoef_Q14 Les nb_subfr x 5 coefficients LTP, en Q14.
				 * @param Gains_Q16 Les nb_subfr gains, en Q16.
				 * @param pitchL Les nb_subfr retards de pitch.
				 * @param LTP_scale_Q14 L'échelle LTP, en Q14.
				 * @param pulses Les frame_length pulsations d'excitation.
				 * @param xq Reçoit les frame_length échantillons.
				 */
				static void DecodeCore(NkSilkDecoderState &s, const int16 PredCoef_Q12[2][16], const int16 *LTPCoef_Q14,
									   const int32 *Gains_Q16, const int32 *pitchL, int32 LTP_scale_Q14,
									   const int16 *pulses, int16 *xq);

				/**
				 * @fn SelfTest
				 * @brief Vérifie un cas analytique (trame non voisée, LPC nul : la sortie vaut l'excitation mise
				 *        à l'échelle, recalculée à part) et le déterminisme (deux exécutions, même sortie).
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKSYNTHESIS_H__
