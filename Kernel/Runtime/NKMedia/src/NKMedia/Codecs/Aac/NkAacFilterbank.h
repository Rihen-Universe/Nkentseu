// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAacFilterbank.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le banc de filtres de synthèse AAC-LC (ISO/IEC 14496-3, §4.6.11) : IMDCT, fenêtrage et
 *        recouvrement-addition.
 * @ingroup MediaModule
 * @note Gère les quatre séquences de fenêtre (ONLY_LONG, LONG_START, EIGHT_SHORT, LONG_STOP) et les deux formes
 *       (sinus, KBD), courante et précédente ; l'état de recouvrement est gardé par canal.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACFILTERBANK_H__
#define __NKENTSEU_NKMEDIA_NKAACFILTERBANK_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkAacFilterbank
		 * @brief Le banc de filtres de synthèse d'un canal, avec son recouvrement.
		 * @ingroup MediaModule
		 */
		struct NkAacFilterbank {
			public:
				// Réinitialise l'état de recouvrement (démarrage / changement de canal).
				/**
				 * @fn Reset
				 * @brief Remet le recouvrement à zéro (début de flux, changement de canal).
				 */
				void Reset();

				// Une trame : `freqIn` (1024 coefficients fréquentiels déquantifiés, désentrelacés)
				// → `timeOut` (1024 échantillons temporels). Met à jour le recouvrement interne.
				// `windowSequence` 0..3, `windowShape`/`windowShapePrev` 0=sine 1=KBD.
				/**
				 * @fn Process
				 * @brief Transforme le spectre d'une trame en 1024 échantillons et met à jour le recouvrement.
				 * @param freqIn Les 1024 coefficients déquantifiés et désentrelacés.
				 * @param windowSequence La séquence de fenêtre (0 à 3).
				 * @param windowShape La forme courante : 0 = sinus, 1 = KBD.
				 * @param windowShapePrev La forme de la trame précédente.
				 * @param timeOut Les 1024 échantillons produits.
				 */
				void Process(const float32 *freqIn, int32 windowSequence, int32 windowShape, int32 windowShapePrev,
							 float32 *timeOut);

				/**
				 * @fn SelfTest
				 * @brief Vérifie la reconstruction parfaite (TDAC) d'un signal passé par MDCT directe puis par le
				 *        banc, sur quatre trames longues qui se recouvrent.
				 * @return true si la trame du milieu reconstruit l'entrée.
				 */
				static bool SelfTest();

			private:
				float32 mOverlap[1024] = {0};
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACFILTERBANK_H__
