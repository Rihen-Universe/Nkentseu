/**
 * @file NkSilkDecoder.h
 * @brief L'assemblage d'une trame SILK (RFC 6716 § 4.2.7), port fidèle de decode_frame.c et decode_parameters.c.
 * @ingroup MediaModule
 * @note Enchaîne decode_indices, decode_pulses, decode_parameters (gains, NLSF vers LPC, interpolation, pitch et
 *       LTP) et decode_core (synthèse), puis met outBuf à jour. Détient tout l'état persistant du décodeur SILK
 *       mono.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKDECODER_H__
#define __NKENTSEU_NKMEDIA_NKSILKDECODER_H__

#include "NkSilkSynthesis.h" // NkSilkDecoderState
#include "NkSilkIndices.h"	 // NkSilkIndicesData / State / FrameConfig
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkSilkDecoder
		 * @brief Le décodeur SILK mono : état persistant et contrôle décodé de la trame courante.
		 * @ingroup MediaModule
		 */
		struct NkSilkDecoder {
				// État persistant.
				NkSilkDecoderState core;	///< buffers de synthèse (LTP mem, état LPC, outBuf)
				NkSilkIndicesState ixState; ///< ec_prevSignalType / ec_prevLagIndex
				NkSilkFrameConfig cfg;		///< tables selon Fs
				NkSilkIndicesData ix;		///< index de la trame courante
				int8 LastGainIndex = 10; ///< Indice du dernier gain décodé.
				int16 prevNLSF_Q15[16] = {0}; ///< NLSF de la trame précédente (Q15).
				/// @brief Vrai tant qu'aucune trame n'a été décodée depuis la remise à zéro.
				int32 first_frame_after_reset = 1;

				/// @brief Contrôle décodé (par trame).
				int16 PredCoef_Q12[2][16] = {{0}};
				/// @brief Coefficients de prédiction à long terme des quatre sous-trames (Q14).
				int16 LTPCoef_Q14[4 * 5] = {0};
				int32 Gains_Q16[4] = {0}; ///< Gains des sous-trames (Q16).
				int32 pitchL[4] = {0}; ///< Retards de ton des sous-trames.
				int32 LTP_scale_Q14 = 0; ///< Facteur d'échelle de la prédiction à long terme (Q14).

				/**
				 * @fn Init
				 * @brief Configure le décodeur et remet son état à zéro.
				 * @param fs_kHz La fréquence interne en kHz (8, 12 ou 16).
				 * @param nb_subfr Le nombre de sous-trames (2 pour 10 ms, 4 pour 20 ms).
				 */
				void Init(int32 fs_kHz, int32 nb_subfr);
				/**
				 * @fn DecodeParameters
				 * @brief silk_decode_parameters : déquantifie les gains, passe des NLSF aux LPC (avec
				 *        interpolation) et lit le pitch et le LTP depuis les indices de la trame.
				 * @param condCoding Le mode de codage de libopus (0 indépendant, 1 indépendant sans échelle LTP,
				 *        2 conditionnel).
				 */
				void DecodeParameters(int32 condCoding);
				// Décode une trame SILK complète depuis le range decoder → PCM interne.
				/**
				 * @fn DecodeFrame
				 * @brief Décode une trame SILK complète en PCM à la fréquence interne (chemin normal, sans PLC ni
				 *        CNG).
				 * @param dec Le décodeur à plage.
				 * @param pOut Reçoit frame_length échantillons.
				 * @param vadFlag Le drapeau d'activité vocale de la trame.
				 * @param condCoding Le mode de codage (voir DecodeParameters).
				 */
				void DecodeFrame(NkOpusRangeDecoder &dec, int16 *pOut, int32 vadFlag, int32 condCoding);

				/**
				 * @fn SelfTest
				 * @brief Vérifie decode_parameters (gains positifs, LPC stable, pitch borné) et le décodage d'une
				 *        trame.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKDECODER_H__
