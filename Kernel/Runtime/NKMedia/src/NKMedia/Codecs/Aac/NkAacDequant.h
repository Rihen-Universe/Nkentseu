// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacDequant.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La déquantification AAC-LC (ISO/IEC 14496-3, §4.6.2 et §4.6.3) : du canal lu par NkAacIcs au spectre
 *        flottant, désentrelacé par fenêtre.
 * @ingroup MediaModule
 * @note Étapes : impulsions (fenêtres longues), x = sign(q) |q|^(4/3), facteur d'échelle 2^(0.25 (sf - 100)) par
 *       bande, désentrelacement des groupes de fenêtres courtes.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACDEQUANT_H__
#define __NKENTSEU_NKMEDIA_NKAACDEQUANT_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Aac/NkAacIcs.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkAacDequant
		 * @brief La déquantification d'un canal AAC.
		 * @ingroup MediaModule
		 */
		struct NkAacDequant {
			public:
				// Remplit `specOut` (1024 flottants) avec le spectre déquantifié et remis à
				// l'échelle, désentrelacé par fenêtre. Les bandes intensity/PNS reçoivent 0
				// (traitées par la brique stéréo/bruit).
				/**
				 * @fn Apply
				 * @brief Produit le spectre déquantifié, mis à l'échelle et désentrelacé d'un canal.
				 * @param ics Le canal lu.
				 * @param specOut 1024 flottants ; les bandes d'intensité et PNS reçoivent 0, traitées ensuite par le
				 *        décodeur.
				 */
				static void Apply(const NkAacIcs &ics, float32 *specOut);

				/**
				 * @fn SelfTest
				 * @brief Vérifie la déquantification d'une bande longue synthétique pour deux facteurs d'échelle, et
				 *        les positions du désentrelacement court.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACDEQUANT_H__
