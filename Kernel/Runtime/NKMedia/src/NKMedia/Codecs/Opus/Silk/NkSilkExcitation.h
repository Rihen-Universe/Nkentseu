// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkExcitation.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'excitation de SILK, le signal résiduel (RFC 6716 § 4.2.7.8), port fidèle de decode_pulses.c,
 *        shell_coder.c et code_signs.c.
 * @ingroup MediaModule
 * @note Niveau de débit, nombre de pulsations par bloc de 16 (avec extension des bits de poids faible), décodage
 *       shell (arbre binaire de découpages) des amplitudes, bits de poids faible, puis signes. Tables générées
 *       depuis la référence, exactes au bit ; aller-retour prouvé.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKEXCITATION_H__
#define __NKENTSEU_NKMEDIA_NKSILKEXCITATION_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		// Tables (définies dans NkSilkExcitationTables.cpp, générées depuis libopus).
		extern const uint8 kSilk_rate_levels_iCDF[2][9];
		extern const uint8 kSilk_pulses_per_block_iCDF[10][18];
		extern const uint8 kSilk_shell_code_table0[152];
		extern const uint8 kSilk_shell_code_table1[152];
		extern const uint8 kSilk_shell_code_table2[152];
		extern const uint8 kSilk_shell_code_table3[152];
		extern const uint8 kSilk_shell_code_table_offsets[17];
		extern const uint8 kSilk_sign_iCDF[42];
		extern const uint8 kSilk_lsb_iCDF[2];

		/**
		 * @struct NkSilkExcitation
		 * @brief Le décodage du signal d'excitation SILK.
		 * @ingroup MediaModule
		 */
		struct NkSilkExcitation {
				static constexpr int32 kShellFrameLen = 16;

				// Décode le signal d'excitation (pulses signés) d'une trame SILK.
				/**
				 * @fn DecodePulses
				 * @brief Décode le signal d'excitation (pulsations signées) d'une trame SILK.
				 * @param dec Le décodeur à plage.
				 * @param pulses Reçoit les pulsations, frame_length arrondi au bloc de 16 supérieur.
				 * @param signalType Le type de signal (0 inactif, 1 non voisé, 2 voisé).
				 * @param quantOffsetType Le type de décalage de quantification (0 ou 1).
				 * @param frame_length La longueur de la trame en échantillons.
				 */
				static void DecodePulses(NkOpusRangeDecoder &dec, int16 *pulses, int32 signalType,
										 int32 quantOffsetType, int32 frame_length);

				/**
				 * @fn SelfTest
				 * @brief Encode une excitation signée comme decode_pulses l'attend, la décode et vérifie
				 *        l'identité, pour deux classes de signal et deux décalages.
				 * @return true si l'aller-retour est exact.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKEXCITATION_H__
