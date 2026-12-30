// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltDeemphasis.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La désaccentuation de CELT (celt_decoder.c) : le dernier étage de sortie, qui annule la pré-accentuation
 *        de l'encodage.
 * @ingroup MediaModule
 * @note Filtre récursif à un pôle (intégrateur à fuite), de coefficient 0,85 à 48 kHz ; l'aller-retour
 *       pré-accentuation puis désaccentuation rend le signal d'origine.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTDEEMPHASIS_H__
#define __NKENTSEU_NKMEDIA_NKCELTDEEMPHASIS_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltDeemphasis
		 * @brief La désaccentuation et la pré-accentuation de CELT.
		 * @ingroup MediaModule
		 */
		struct NkCeltDeemphasis {
			public:
				static constexpr float32 kPreemphCoef48k = 0.8500061f;

				// Applique le deemphasis (décodage) : out[n] = in[n] + coef·out[n-1]. `mem` = état (à conserver
				// entre trames), initialisé à 0. Écrit `out` (peut = in).
				/**
				 * @fn Apply
				 * @brief Désaccentue : out[n] = in[n] + coef x out[n-1].
				 * @param in L'entrée.
				 * @param out La sortie ; peut être in.
				 * @param N Le nombre d'échantillons.
				 * @param coef Le coefficient (kPreemphCoef48k à 48 kHz).
				 * @param mem L'état, initialisé à 0 et gardé d'une trame à l'autre.
				 */
				static void Apply(const float32 *in, float32 *out, int32 N, float32 coef, float32 *mem);

				// Pré-emphase (encodage, pour test) : out[n] = in[n] − coef·in[n-1]. `mem` = in[n-1].
				/**
				 * @fn Preemph
				 * @brief Pré-accentue (côté encodage, pour les tests) : out[n] = in[n] - coef x in[n-1].
				 * @param in L'entrée.
				 * @param out La sortie.
				 * @param N Le nombre d'échantillons.
				 * @param coef Le coefficient.
				 * @param mem Le dernier échantillon d'entrée de l'appel précédent.
				 */
				static void Preemph(const float32 *in, float32 *out, int32 N, float32 coef, float32 *mem);

				/**
				 * @fn SelfTest
				 * @brief Vérifie que pré-accentuer puis désaccentuer rend l'entrée, et la réponse impulsionnelle
				 *        géométrique de la désaccentuation.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTDEEMPHASIS_H__
