// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacTables.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les tables du format AAC-LC (ISO/IEC 14496-3) : fréquences indexées, bornes des bandes de facteurs
 *        d'échelle (fenêtres longues et courtes), fenêtres sinus et KBD calculées.
 * @ingroup MediaModule
 * @note Ce sont des données du standard, nécessaires à l'interopérabilité, pas du code importé.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACTABLES_H__
#define __NKENTSEU_NKMEDIA_NKAACTABLES_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkAacTables
		 * @brief L'accès aux tables AAC-LC.
		 * @ingroup MediaModule
		 */
		struct NkAacTables {
			public:
				// sampling_frequency_index (0..11) → Hz. 0 hors plage.
				/**
				 * @fn SampleRate
				 * @brief La fréquence d'un sampling_frequency_index.
				 * @param index L'indice (0 à 11).
				 * @return La fréquence en Hz ; 0 hors plage.
				 */
				static int32 SampleRate(int32 index);
				// Hz → sampling_frequency_index (0..11), -1 si inconnu.
				/**
				 * @fn SampleRateIndex
				 * @brief Le sampling_frequency_index d'une fréquence.
				 * @param hz La fréquence en Hz.
				 * @return L'indice (0 à 11) ; -1 si la fréquence n'est pas dans la table.
				 */
				static int32 SampleRateIndex(int32 hz);

				// Fenêtre LONGUE (1024) : offsets de bande [0..num_swb] terminant à 1024.
				/**
				 * @fn SwbOffsetLong
				 * @brief Les bornes des bandes d'une fenêtre longue (1024 coefficients).
				 * @param sfIndex Le sampling_frequency_index.
				 * @return NumSwbLong + 1 bornes, de 0 à 1024 ; hors plage, la table de l'indice 3 (48 kHz).
				 */
				static const uint16 *SwbOffsetLong(int32 sfIndex);
				/**
				 * @fn NumSwbLong
				 * @brief Le nombre de bandes d'une fenêtre longue.
				 * @param sfIndex Le sampling_frequency_index.
				 * @return Ce nombre ; 0 hors plage.
				 */
				static int32 NumSwbLong(int32 sfIndex);
				// Fenêtre COURTE (128) : offsets de bande [0..num_swb] terminant à 128.
				/**
				 * @fn SwbOffsetShort
				 * @brief Les bornes des bandes d'une fenêtre courte (128 coefficients).
				 * @param sfIndex Le sampling_frequency_index.
				 * @return NumSwbShort + 1 bornes, de 0 à 128 ; hors plage, la table de l'indice 3 (48 kHz).
				 */
				static const uint16 *SwbOffsetShort(int32 sfIndex);
				/**
				 * @fn NumSwbShort
				 * @brief Le nombre de bandes d'une fenêtre courte.
				 * @param sfIndex Le sampling_frequency_index.
				 * @return Ce nombre ; 0 hors plage.
				 */
				static int32 NumSwbShort(int32 sfIndex);

				// Remplit `out` (n valeurs) avec la fenêtre d'analyse. `kbd` : true = KBD
				// (alpha=4 long / 6 court), false = sine. n = 2048 (long) ou 256 (court).
				/**
				 * @fn BuildWindow
				 * @brief Calcule une fenêtre d'analyse et de synthèse.
				 * @param out Les n valeurs de la fenêtre.
				 * @param n 2048 (fenêtre longue) ou 256 (fenêtre courte).
				 * @param kbd true pour KBD (alpha 4 en long, 6 en court), false pour sinus.
				 */
				static void BuildWindow(float32 *out, int32 n, bool kbd);

				/**
				 * @fn SelfTest
				 * @brief Vérifie l'aller-retour fréquence et indice, la forme des bornes de bandes et la propriété de
				 *        Princen-Bradley des fenêtres sinus et KBD.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACTABLES_H__
