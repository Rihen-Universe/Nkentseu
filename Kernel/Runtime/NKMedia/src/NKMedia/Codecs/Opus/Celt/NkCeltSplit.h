// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltSplit.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les prérequis de quant_all_bands : la transformée de Haar (haar1) et compute_qn, le nombre de niveaux de
 *        l'angle θ de découpage.
 * @ingroup MediaModule
 * @note La transformée de Haar, orthonormale et involutive, sert au découpage récursif des bandes et au
 *       repliement.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTSPLIT_H__
#define __NKENTSEU_NKMEDIA_NKCELTSPLIT_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltSplit
		 * @brief La transformée de Haar, le nombre de niveaux de θ et les aides en virgule fixe de l'angle.
		 * @ingroup MediaModule
		 */
		struct NkCeltSplit {
			public:
				// Transformée de Haar sur place (bands.c haar1) : paires (a,b) → ((a+b)/√2,(a-b)/√2).
				// `stride` = entrelacement (blocs). Orthonormale et involutive (haar1∘haar1 = identité).
				/**
				 * @fn Haar1
				 * @brief Transformée de Haar sur place (bands.c haar1) : chaque paire (a, b) devient
				 *        ((a + b) / √2, (a - b) / √2).
				 * @param X Les échantillons, transformés sur place.
				 * @param N0 Le nombre d'échantillons par entrelacement.
				 * @param stride L'entrelacement (nombre de blocs).
				 * @note Appliquée deux fois, elle rend le vecteur d'origine.
				 */
				static void Haar1(float32 *X, int32 N0, int32 stride);

				// Nombre de niveaux de quantification de l'angle de split (bands.c compute_qn).
				/**
				 * @fn ComputeQn
				 * @brief Le nombre de niveaux de quantification de l'angle de découpage (bands.c compute_qn).
				 * @param N La dimension de la bande.
				 * @param b Le budget en huitièmes de bit.
				 * @param offset Le décalage de budget.
				 * @param pulseCap Le plafond de pulsations de la bande.
				 * @param stereo Non nul pour le découpage stéréo.
				 * @return 1 si le budget est trop petit, sinon un nombre pair, au plus 256.
				 */
				static int32 ComputeQn(int32 N, int32 b, int32 offset, int32 pulseCap, int32 stereo);

				// Helpers virgule fixe de l'angle θ (RFC 6716, réécrits Nkentseu).
				/**
				 * @fn BitexactCos
				 * @brief Cosinus approché en virgule fixe, exact au bit (bitexact_cos).
				 * @param x L'angle, de 0 à 16384 pour un quart de tour.
				 * @return Le cosinus en Q15, décroissant sur (0, 16384].
				 */
				static int32 BitexactCos(int32 x); // cos approx Q15
				/**
				 * @fn BitexactLog2Tan
				 * @brief log2(isin / icos) en virgule fixe, exact au bit (bitexact_log2tan).
				 * @param isin Le sinus, strictement positif.
				 * @param icos Le cosinus, strictement positif.
				 * @return Le logarithme en Q11 ; 0 si isin égale icos.
				 */
				static int32 BitexactLog2Tan(int32 isin, int32 icos);
				/**
				 * @fn Isqrt32
				 * @brief La racine carrée entière par défaut.
				 * @param val La valeur.
				 * @return La partie entière de √val ; 0 pour 0.
				 */
				static uint32 Isqrt32(uint32 val); // racine entière

				/**
				 * @fn SelfTest
				 * @brief Vérifie que Haar1 conserve la norme et est involutive, la forme de ComputeQn, Isqrt32,
				 *        BitexactCos et BitexactLog2Tan sur des valeurs connues.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTSPLIT_H__
