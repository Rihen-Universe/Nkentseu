// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltAlloc.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'allocation des bits de CELT (rate.c) : la table band_allocation, la bissection sur la qualité et
 *        l'interpolation fine par bande.
 * @ingroup MediaModule
 * @note Partie déterministe de clt_compute_allocation : la ligne de qualité la plus haute qui tient dans le budget
 *       donne les vecteurs bits1 et bits2, les seuils et l'inclinaison, entrée de l'interpolation fine
 *       (interp_bits2pulses).
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTALLOC_H__
#define __NKENTSEU_NKMEDIA_NKCELTALLOC_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltAlloc
		 * @brief L'allocation des bits de CELT entre les bandes.
		 * @ingroup MediaModule
		 * @note Les nombres de bits sont en huitièmes de bit (BITRES = 3).
		 */
		struct NkCeltAlloc {
			public:
				static constexpr int32 kNumQuality = 11; // lignes de band_allocation
				static constexpr int32 kNumBands = 21;
				static constexpr int32 kBitRes = 3;

				// Table d'allocation par bande et par niveau de qualité (libopus).
				/**
				 * @fn BandAllocation
				 * @brief La table d'allocation par niveau de qualité et par bande (libopus).
				 * @return 11 x 21 octets, une ligne par niveau de qualité.
				 */
				static const uint8 *BandAllocation(); // 11*21 octets

				// Sélectionne la ligne de qualité `lo` (la plus haute tenant dans `total`) et construit
				// `bits1`/`bits2` (unités BITRES) + `thresh`/`trimOffset` pour les bandes [start,end).
				// `offsets` = boosts dynalloc (peut être nullptr = 0). `cap` = plafond par bande.
				// Renvoie la ligne `lo` retenue.
				/**
				 * @fn BuildInterp
				 * @brief Choisit la ligne de qualité la plus haute qui tient dans le budget et construit les vecteurs
				 *        d'interpolation des bandes [start, end).
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param offsets Les renforts dynalloc par bande ; nullptr pour aucun.
				 * @param cap Le plafond de chaque bande.
				 * @param allocTrim L'inclinaison de l'allocation entre basses et hautes bandes.
				 * @param total Le budget total.
				 * @param C Le nombre de canaux.
				 * @param LM Le facteur de longueur de trame (0 à 3).
				 * @param bits1 Les bits de la ligne retenue, par bande.
				 * @param bits2 Les bits de la ligne suivante, par bande.
				 * @param thresh Le seuil minimal de chaque bande.
				 * @param trimOffset Le décalage dû à l'inclinaison, par bande.
				 * @return La ligne de qualité retenue.
				 */
				static int32 BuildInterp(int32 start, int32 end, const int32 *offsets, const int32 *cap,
										 int32 allocTrim, int32 total, int32 C, int32 LM, int32 *bits1, int32 *bits2,
										 int32 *thresh, int32 *trimOffset);

				// Interpolation FINE (interp_bits2pulses, bissection ALLOC_STEPS=6) : à partir de bits1/bits2 et
				// du budget `total`, produit le nombre de bits alloué à chaque bande dans `bits` (unités BITRES).
				// Renvoie la somme allouée (psum ≤ total). C = canaux. (Sans les drapeaux ec skip/intensity :
				// partie déterministe ; le split pulses/énergie fine + drapeaux = orchestration.)
				/**
				 * @fn InterpFine
				 * @brief L'interpolation fine (interp_bits2pulses, 6 pas de bissection) : les bits de chaque bande
				 *        entre bits1 et bits2, sous le budget.
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param bits1 Les bits de la ligne retenue, par bande.
				 * @param bits2 Les bits de la ligne suivante, par bande.
				 * @param thresh Le seuil minimal de chaque bande.
				 * @param cap Le plafond de chaque bande.
				 * @param total Le budget total.
				 * @param C Le nombre de canaux.
				 * @param bits Les bits alloués à chaque bande.
				 * @return La somme allouée, au plus total.
				 * @note Sans les drapeaux de saut et d'intensité lus dans le flux : cette partie reste
				 *       à l'orchestration du décodeur.
				 */
				static int32 InterpFine(int32 start, int32 end, const int32 *bits1, const int32 *bits2,
										const int32 *thresh, const int32 *cap, int32 total, int32 C, int32 *bits);

				/**
				 * @fn SelfTest
				 * @brief Vérifie que la qualité croît avec le budget, que l'inclinaison favorise les basses bandes, et
				 *        que l'interpolation fine reste sous le budget et croît avec lui.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTALLOC_H__
