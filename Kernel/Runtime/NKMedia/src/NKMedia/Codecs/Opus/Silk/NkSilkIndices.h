// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkIndices.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Tous les indices d'une trame SILK (RFC 6716 § 4.2.7), port fidèle de decode_indices.c et de
 *        decoder_set_fs.c (choix des tables selon la fréquence).
 * @ingroup MediaModule
 * @note Ordre exact du flux : type de trame, gains, NLSF, facteur d'interpolation, puis, si la trame est voisée,
 *       retard de pitch, contour, gains LTP et échelle, enfin la graine. Aller-retour prouvé.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKINDICES_H__
#define __NKENTSEU_NKMEDIA_NKSILKINDICES_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"
#include "NkSilkNlsf.h" // NkSilkNlsfCB + codebooks

namespace nkentseu {
	namespace media {

		// Tables d'index (définies dans NkSilkIndicesTables.cpp, générées depuis libopus).
		extern const uint8 kSilk_pitch_lag_iCDF[32];
		extern const uint8 kSilk_pitch_delta_iCDF[21];
		extern const uint8 kSilk_pitch_contour_iCDF[34];
		extern const uint8 kSilk_pitch_contour_NB_iCDF[11];
		extern const uint8 kSilk_pitch_contour_10_ms_iCDF[12];
		extern const uint8 kSilk_pitch_contour_10_ms_NB_iCDF[3];
		extern const uint8 kSilk_LTP_per_index_iCDF[3];
		extern const uint8 kSilk_LTP_gain_iCDF_0[8];
		extern const uint8 kSilk_LTP_gain_iCDF_1[16];
		extern const uint8 kSilk_LTP_gain_iCDF_2[32];
		extern const uint8 *const kSilk_LTP_gain_iCDF_ptrs[3];
		extern const uint8 kSilk_LTPscale_iCDF[3];
		extern const uint8 kSilk_uniform4_iCDF[4];
		extern const uint8 kSilk_uniform6_iCDF[6];
		extern const uint8 kSilk_uniform8_iCDF[8];

		// Tous les index décodés d'une trame SILK.
		/**
		 * @struct NkSilkIndicesData
		 * @brief Tous les indices décodés d'une trame SILK.
		 * @ingroup MediaModule
		 */
		struct NkSilkIndicesData {
				int32 signalType = 0, quantOffsetType = 0;
				int8 GainsIndices[4] = {0, 0, 0, 0};
				int8 NLSFIndices[17] = {0};
				int32 NLSFInterpCoef_Q2 = 4;
				int16 lagIndex = 0;
				int8 contourIndex = 0;
				int8 PERIndex = 0;
				int8 LTPIndex[4] = {0, 0, 0, 0};
				int8 LTP_scaleIndex = 0;
				int32 Seed = 0;
		};

		// État inter-trames pour le codage delta du lag (decode_indices.c).
		/**
		 * @struct NkSilkIndicesState
		 * @brief L'état gardé d'une trame à l'autre pour le codage delta du retard de pitch.
		 * @ingroup MediaModule
		 */
		struct NkSilkIndicesState {
				int32 ec_prevSignalType = 0;
				int32 ec_prevLagIndex = 0;
		};

		// Config de trame (tables sélectionnées selon Fs/nb_subfr — decoder_set_fs.c).
		/**
		 * @struct NkSilkFrameConfig
		 * @brief La configuration de trame : les tables choisies selon la fréquence et le nombre de sous-trames.
		 * @ingroup MediaModule
		 */
		struct NkSilkFrameConfig {
				int32 Fs_kHz = 16, nb_subfr = 4, LPC_order = 16;
				const NkSilkNlsfCB *nlsfCB = nullptr;
				const uint8 *pitch_contour_iCDF = nullptr;
				const uint8 *pitch_lag_low_bits_iCDF = nullptr;
				/**
				 * @fn Set
				 * @brief Choisit l'ordre LPC, le dictionnaire NLSF et les tables de pitch (decoder_set_fs.c).
				 * @param fs_kHz La fréquence interne en kHz (8, 12 ou 16).
				 * @param nbSubfr Le nombre de sous-trames (2 ou 4).
				 */
				void Set(int32 fs_kHz, int32 nbSubfr);
		};

		/**
		 * @struct NkSilkIndices
		 * @brief La lecture de tous les indices d'une trame SILK, dans l'ordre du flux.
		 * @ingroup MediaModule
		 */
		struct NkSilkIndices {
				static constexpr int32 kCodeIndependently = 0;
				// Side stéréo après une période mid-only : gains absolus mais LTP_scaleIndex
				// forcé à 0 (l'état LTP est bien défini). Les comparaisons `== kCode...`
				// existantes donnent naturellement ce comportement (ni indép, ni cond).
				static constexpr int32 kCodeIndependentlyNoLtpScaling = 1;
				static constexpr int32 kCodeConditionally = 2;
				static constexpr int32 kTypeVoiced = 2;

				/**
				 * @fn DecodeIndices
				 * @brief Lit tous les indices d'une trame.
				 * @param dec Le décodeur à plage.
				 * @param ix Reçoit les indices.
				 * @param st L'état entre trames, lu puis mis à jour.
				 * @param cfg La configuration de trame.
				 * @param vadFlag Le drapeau d'activité vocale.
				 * @param condCoding Le mode de codage (kCodeIndependently, kCodeIndependentlyNoLtpScaling ou
				 *        kCodeConditionally).
				 */
				static void DecodeIndices(NkOpusRangeDecoder &dec, NkSilkIndicesData &ix, NkSilkIndicesState &st,
										  const NkSilkFrameConfig &cfg, int32 vadFlag, int32 condCoding);

				/**
				 * @fn SelfTest
				 * @brief Encode des indices dans l'ordre du flux, les relit et vérifie l'identité.
				 * @return true si l'aller-retour est exact.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKINDICES_H__
