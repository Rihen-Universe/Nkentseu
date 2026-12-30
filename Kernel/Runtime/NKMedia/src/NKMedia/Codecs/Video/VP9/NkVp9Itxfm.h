// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkVp9Itxfm.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les transformées inverses normatives du décodeur VP9 : iDCT 4, 8, 16 et 32, iADST 4, 8 et 16 (hybrides par
 *        type), iWHT 4x4 sans perte.
 * @ingroup MediaModule
 * @note Logique de vpx_dsp/inv_txfm.c et vp9/common/vp9_idct.c, réécrite (aucun code importé). Arithmétique entière
 *       exacte : constantes cospi et sinpi en Q14, arrondi dct_const_round_shift, résultats intermédiaires en int16
 *       (repli normatif). Chaque fonction *Add ajoute le résidu au bloc prédit, borné à 0..255.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVP9ITXFM_H__
#define __NKENTSEU_NKMEDIA_NKVP9ITXFM_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkVp9Itxfm
		 * @brief Les transformées inverses VP9, qui ajoutent le résidu à un bloc prédit.
		 * @ingroup MediaModule
		 */
		struct NkVp9Itxfm {
			public:
				// txType : 0=DCT_DCT, 1=ADST_DCT, 2=DCT_ADST, 3=ADST_ADST.
				/**
				 * @fn Iht4x4Add
				 * @brief Transformée hybride inverse 4x4, ajoutée au bloc prédit.
				 * @param input Les 16 coefficients déquantifiés, ligne par ligne.
				 * @param dest Le bloc prédit, modifié sur place (borné à 0..255).
				 * @param stride Le pas d'une ligne de dest, en octets.
				 * @param txType 0 = DCT_DCT, 1 = ADST_DCT (ADST vertical), 2 = DCT_ADST (ADST horizontal),
				 *        3 = ADST_ADST.
				 */
				static void Iht4x4Add(const int16 *input, uint8 *dest, int32 stride, int32 txType);
				/**
				 * @fn Iht8x8Add
				 * @brief Transformée hybride inverse 8x8, ajoutée au bloc prédit.
				 * @param input Les 64 coefficients déquantifiés, ligne par ligne.
				 * @param dest Le bloc prédit, modifié sur place (borné à 0..255).
				 * @param stride Le pas d'une ligne de dest, en octets.
				 * @param txType Le type, comme pour Iht4x4Add (0 à 3).
				 */
				static void Iht8x8Add(const int16 *input, uint8 *dest, int32 stride, int32 txType);
				/**
				 * @fn Iht16x16Add
				 * @brief Transformée hybride inverse 16x16, ajoutée au bloc prédit.
				 * @param input Les 256 coefficients déquantifiés, ligne par ligne.
				 * @param dest Le bloc prédit, modifié sur place (borné à 0..255).
				 * @param stride Le pas d'une ligne de dest, en octets.
				 * @param txType Le type, comme pour Iht4x4Add (0 à 3).
				 */
				static void Iht16x16Add(const int16 *input, uint8 *dest, int32 stride, int32 txType);
				/**
				 * @fn Idct32x32Add
				 * @brief DCT inverse 32x32 (le seul type à cette taille), ajoutée au bloc prédit.
				 * @param input Les 1024 coefficients déquantifiés, ligne par ligne.
				 * @param dest Le bloc prédit, modifié sur place (borné à 0..255).
				 * @param stride Le pas d'une ligne de dest, en octets.
				 */
				static void Idct32x32Add(const int16 *input, uint8 *dest, int32 stride);
				// Lossless (WHT 4x4, coefficients pré-décalés de 2).
				/**
				 * @fn Iwht4x4Add
				 * @brief Transformée de Walsh-Hadamard inverse 4x4 du mode sans perte, ajoutée au bloc prédit.
				 * @param input Les 16 coefficients, pré-décalés de 2 bits (UNIT_QUANT_SHIFT) : la fonction les décale
				 *        à droite de 2.
				 * @param dest Le bloc prédit, modifié sur place (borné à 0..255).
				 * @param stride Le pas d'une ligne de dest, en octets.
				 */
				static void Iwht4x4Add(const int16 *input, uint8 *dest, int32 stride);

				/**
				 * @fn SelfTest
				 * @brief Vérifie deux cas connus : un DC pur en iDCT 4x4 (sortie constante calculée par la formule
				 *        normative) et un DC en iWHT (chaque pixel augmente de 1).
				 * @return true si les deux cas donnent la valeur attendue.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVP9ITXFM_H__
