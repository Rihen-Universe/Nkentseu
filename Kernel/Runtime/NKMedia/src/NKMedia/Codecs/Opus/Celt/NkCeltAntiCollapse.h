// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltAntiCollapse.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'anti-effondrement de CELT (bands.c, anti_collapse) : une bande sans aucune impulsion sur un bloc court
 *        reçoit un bruit pseudo-aléatoire calibré, puis est renormalisée.
 * @ingroup MediaModule
 * @note Sans lui, le silence spectral de ces blocs créerait des artefacts.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTANTICOLLAPSE_H__
#define __NKENTSEU_NKMEDIA_NKCELTANTICOLLAPSE_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltAntiCollapse
		 * @brief L'anti-effondrement des bandes CELT.
		 * @ingroup MediaModule
		 */
		struct NkCeltAntiCollapse {
			public:
				// LCG d'Opus (celt_lcg_rand).
				/**
				 * @fn LcgRand
				 * @brief Le générateur congruentiel d'Opus (celt_lcg_rand).
				 * @param seed La graine courante.
				 * @return La graine suivante.
				 */
				static uint32 LcgRand(uint32 seed);
				// Renormalise `X` (N éléments) à la norme `gain`.
				/**
				 * @fn RenormaliseVector
				 * @brief Ramène un vecteur à une norme donnée.
				 * @param X Le vecteur, modifié sur place.
				 * @param N Son nombre d'éléments.
				 * @param gain La norme visée.
				 */
				static void RenormaliseVector(float32 *X, int32 N, float32 gain);

				// Anti-collapse d'une bande. `X` pointe le début de la bande (N0<<LM éléments, entrelacés par bloc).
				// `collapseMask` = bits des blocs non effondrés. `logE`/`prev1`/`prev2` = énergies (dB). `pulses`
				// = pulses alloués. Renvoie la graine LCG mise à jour.
				/**
				 * @fn ApplyBand
				 * @brief Applique l'anti-effondrement à une bande.
				 * @param X Le début de la bande : N0 << LM éléments, entrelacés par bloc.
				 * @param N0 La largeur de la bande pour un bloc.
				 * @param LM Le facteur de longueur de trame (0 à 3).
				 * @param collapseMask Un bit par bloc non effondré.
				 * @param logE L'énergie de la bande, en dB.
				 * @param prev1 L'énergie de la trame précédente.
				 * @param prev2 L'énergie de la trame d'avant.
				 * @param pulses Le nombre d'impulsions allouées à la bande.
				 * @param seed La graine du générateur.
				 * @return La graine mise à jour.
				 */
				static uint32 ApplyBand(float32 *X, int32 N0, int32 LM, uint32 collapseMask, float32 logE,
										float32 prev1, float32 prev2, int32 pulses, uint32 seed);

				/**
				 * @fn SelfTest
				 * @brief Vérifie le générateur, la renormalisation, le remplissage d'une bande effondrée et une bande
				 *        pleine laissée intacte.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTANTICOLLAPSE_H__
