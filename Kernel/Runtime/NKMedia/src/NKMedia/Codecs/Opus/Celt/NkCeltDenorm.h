// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltDenorm.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La dénormalisation des bandes de CELT (bands.c, denormalise_bands) : chaque forme de norme unité devient
 *        un spectre, multipliée par 2^(E + eMean).
 * @ingroup MediaModule
 * @note C'est l'étape qui précède l'IMDCT.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTDENORM_H__
#define __NKENTSEU_NKMEDIA_NKCELTDENORM_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltDenorm
		 * @brief La dénormalisation des bandes CELT.
		 * @ingroup MediaModule
		 */
		struct NkCeltDenorm {
			public:
				// `X` = formes normalisées concaténées (indexées par bin MDCT, M=1<<LM). `bandLogE` = énergie
				// log2 par bande (coarse+fine). `freq` (taille M*eBands[nbBands]) reçoit le spectre. Dénormalise
				// les bandes [start,end) ; met à zéro le reste. Mono.
				/**
				 * @fn DenormaliseBands
				 * @brief Dénormalise les bandes [start, end) d'un canal et met le reste du spectre à zéro.
				 * @param X Les formes normalisées, concaténées et indexées par bin MDCT.
				 * @param freq Le spectre produit (M x eBands[nbBands] valeurs, M = 1 << LM).
				 * @param bandLogE L'énergie log2 de chaque bande (grossière et fine).
				 * @param start La première bande.
				 * @param end La bande qui suit la dernière.
				 * @param LM Le facteur de longueur (0 à 3).
				 */
				static void DenormaliseBands(const float32 *X, float32 *freq, const float32 *bandLogE, int32 start,
											 int32 end, int32 LM);

				// eMean par bande (table libopus).
				/**
				 * @fn EMean
				 * @brief L'énergie moyenne d'une bande (table eMeans de libopus).
				 * @param band La bande.
				 * @return eMean, en log2.
				 */
				static float32 EMean(int32 band);

				/**
				 * @fn SelfTest
				 * @brief Vérifie que la norme de chaque bande vaut 2^(E + eMean) et que le nombre de bins écrits est
				 *        le bon.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTDENORM_H__
