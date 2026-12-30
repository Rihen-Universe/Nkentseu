// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltBands.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La disposition des 21 bandes critiques de CELT : la table eband5ms et ses bornes à l'échelle d'une trame.
 * @ingroup MediaModule
 * @note eband5ms est exprimée en unités du plus court MDCT (2,5 ms, 120 échantillons à 48 kHz) ; une trame de
 *       facteur LM (0 à 3 : 120, 240, 480 ou 960 échantillons) multiplie les bornes par 2^LM.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTBANDS_H__
#define __NKENTSEU_NKMEDIA_NKCELTBANDS_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltBands
		 * @brief Les bandes de CELT (mode 48 kHz standard).
		 * @ingroup MediaModule
		 */
		struct NkCeltBands {
			public:
				// Nombre de bandes CELT (mode 48 kHz standard).
				static constexpr int32 kNumBands = 21;

				// Bornes de bandes (22 valeurs → 21 bandes) en « unités MDCT court ».
				// eband5ms[i] = début de la bande i (en multiples de 200 Hz à 48 kHz).
				/**
				 * @fn Eband5ms
				 * @brief Les bornes des bandes en unités du MDCT court (multiples de 200 Hz à 48 kHz).
				 * @return 22 valeurs, soit 21 bandes.
				 */
				static const int16 *Eband5ms(); // pointe sur 22 entrées

				// Remplit `outEdges` (kNumBands+1 entrées) avec les bornes en BINS MDCT
				// pour un facteur de longueur `LM` (0..3). Renvoie le nombre de bandes.
				/**
				 * @fn BandEdges
				 * @brief Les bornes des bandes en bins MDCT pour une longueur de trame.
				 * @param LM Le facteur de longueur (0 à 3).
				 * @param outEdges kNumBands + 1 bornes.
				 * @return Le nombre de bandes.
				 */
				static int32 BandEdges(int32 LM, int32 *outEdges);

				/**
				 * @fn SelfTest
				 * @brief Vérifie 21 bandes aux bornes strictement croissantes, la dernière à 100 x 2^LM.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTBANDS_H__
