// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacTns.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le Temporal Noise Shaping d'AAC-LC (ISO/IEC 14496-3, §4.6.9) : un filtre tout-pôle appliqué au spectre
 *        déquantifié, par fenêtre et par filtre.
 * @ingroup MediaModule
 * @note Il remodèle l'enveloppe temporelle du bruit de quantification. Les paramètres sont lus par NkAacIcs ; ici
 *       ils deviennent des coefficients LPC et le spectre est filtré sur place.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACTNS_H__
#define __NKENTSEU_NKMEDIA_NKAACTNS_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Aac/NkAacIcs.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkAacTns
		 * @brief L'application du TNS à un canal.
		 * @ingroup MediaModule
		 */
		struct NkAacTns {
			public:
				// Applique le TNS en place sur `spec` (spectre déquantifié désentrelacé, 1024).
				// `sfIndex` = sampling_frequency_index (pour la limite de bandes TNS).
				/**
				 * @fn Apply
				 * @brief Applique le TNS sur place ; ne fait rien si le canal n'en porte pas.
				 * @param ics Le canal lu, avec ses données TNS.
				 * @param sfIndex Le sampling_frequency_index, qui borne les bandes TNS.
				 * @param spec Les 1024 valeurs du spectre déquantifié et désentrelacé.
				 */
				static void Apply(const NkAacIcs &ics, int32 sfIndex, float32 *spec);

				/**
				 * @fn SelfTest
				 * @brief Vérifie la réponse d'un filtre d'ordre 1 à une impulsion, le décodage d'un coefficient, et
				 *        un spectre inchangé sans TNS.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACTNS_H__
