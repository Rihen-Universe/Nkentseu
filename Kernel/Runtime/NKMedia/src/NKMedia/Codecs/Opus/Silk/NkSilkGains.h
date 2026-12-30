// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkGains.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les gains de sous-trame de SILK (RFC 6716 § 4.2.7.4), port fidèle de decode_indices.c (gains),
 *        gain_quant.c (silk_gains_dequant) et tables_gain.c.
 * @ingroup MediaModule
 * @note Les indices de gain se lisent au codeur à plage (codage indépendant ou conditionnel, avec delta), puis se
 *       déquantifient en gains linéaires Q16 (échelle logarithmique uniforme, hystérésis entre sous-trames).
 *       Aller-retour prouvé par le test intégré.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKGAINS_H__
#define __NKENTSEU_NKMEDIA_NKSILKGAINS_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkSilkGains
		 * @brief La lecture et la déquantification des gains de sous-trame SILK.
		 * @ingroup MediaModule
		 */
		struct NkSilkGains {
				// Codage conditionnel (RFC : condCoding). Valeurs libopus.
				static constexpr int32 kCodeIndependently = 0;
				static constexpr int32 kCodeConditionally = 2;

				// Décode les nb_subfr index de gain depuis le range decoder → ind[].
				// signalType ∈ {0,1,2} (choisit la table du 1er gain en indépendant).
				/**
				 * @fn DecodeIndices
				 * @brief Lit les nb_subfr indices de gain.
				 * @param dec Le décodeur à plage.
				 * @param ind Reçoit les indices.
				 * @param signalType Le type de signal (0, 1 ou 2) : il choisit la table du premier gain en codage
				 *        indépendant.
				 * @param condCoding Le mode de codage (kCodeIndependently ou kCodeConditionally).
				 * @param nb_subfr Le nombre de sous-trames (2 ou 4).
				 */
				static void DecodeIndices(NkOpusRangeDecoder &dec, int8 ind[4], int32 signalType, int32 condCoding,
										  int32 nb_subfr);

				// Déquantifie ind[] → gain_Q16[] (linéaire Q16), en maintenant l'état
				// *prev_ind (hystérésis). conditional = condCoding (0 = indépendant).
				/**
				 * @fn Dequant
				 * @brief Déquantifie les indices en gains linéaires Q16, avec l'hystérésis entre sous-trames.
				 * @param gain_Q16 Reçoit les gains.
				 * @param ind Les indices.
				 * @param prev_ind Le dernier indice, lu puis mis à jour.
				 * @param conditional Le mode de codage (0 pour indépendant).
				 * @param nb_subfr Le nombre de sous-trames.
				 */
				static void Dequant(int32 gain_Q16[4], const int8 ind[4], int8 *prev_ind, int32 conditional,
									int32 nb_subfr);

				/**
				 * @fn SelfTest
				 * @brief Vérifie l'aller-retour des indices de gain par le codeur à plage et leur déquantification.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKGAINS_H__
