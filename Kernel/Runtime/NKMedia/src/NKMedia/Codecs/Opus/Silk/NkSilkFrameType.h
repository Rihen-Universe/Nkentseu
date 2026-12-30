// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkSilkFrameType.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'en-tête d'une trame SILK (RFC 6716 § 4.2.7.3 et § 4.2.7.5.1), port fidèle de decode_indices.c.
 * @ingroup MediaModule
 * @note Le type de trame (signalType inactif, non voisé ou voisé, et quantOffsetType, par la table avec ou sans
 *       activité vocale), le facteur d'interpolation NLSF (trames de 20 ms) et la graine LCG de l'excitation.
 *       Fournit aussi l'interpolation NLSF de decode_parameters.c. Aller-retour prouvé.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKSILKFRAMETYPE_H__
#define __NKENTSEU_NKMEDIA_NKSILKFRAMETYPE_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkSilkFrameType
		 * @brief Le décodage de l'en-tête d'une trame SILK et l'interpolation NLSF.
		 * @ingroup MediaModule
		 */
		struct NkSilkFrameType {
				// Décode signalType {0,1,2} + quantOffsetType {0,1} selon le flag VAD.
				/**
				 * @fn DecodeType
				 * @brief Décode le type de trame selon le drapeau d'activité vocale.
				 * @param dec Le décodeur à plage.
				 * @param vadFlag Non nul si la trame est active : signalType vaut alors 1 ou 2, sinon 0.
				 * @param signalType Reçoit 0 (inactif), 1 (non voisé) ou 2 (voisé).
				 * @param quantOffsetType Reçoit 0 ou 1.
				 */
				static void DecodeType(NkOpusRangeDecoder &dec, int32 vadFlag, int32 *signalType,
									   int32 *quantOffsetType);

				// Facteur d'interpolation NLSF Q2 (0..4). nb_subfr==4 → décodé, sinon 4.
				/**
				 * @fn DecodeNlsfInterpFactor
				 * @brief Le facteur d'interpolation NLSF, en Q2.
				 * @param dec Le décodeur à plage.
				 * @param nb_subfr Le nombre de sous-trames.
				 * @return Le facteur décodé (0 à 4) si nb_subfr vaut 4 ; sinon 4, sans lecture.
				 */
				static int32 DecodeNlsfInterpFactor(NkOpusRangeDecoder &dec, int32 nb_subfr);

				// Graine LCG de l'excitation (0..3).
				/**
				 * @fn DecodeSeed
				 * @brief La graine LCG de l'excitation.
				 * @param dec Le décodeur à plage.
				 * @return La graine, de 0 à 3.
				 */
				static int32 DecodeSeed(NkOpusRangeDecoder &dec);

				// Interpolation NLSF : xi = x0 + (ifact_Q2 * (x1 - x0)) >> 2. [d]
				/**
				 * @fn InterpolateNlsf
				 * @brief Interpolation NLSF : xi = x0 + (ifact_Q2 x (x1 - x0)) >> 2.
				 * @param xi Reçoit les d valeurs interpolées.
				 * @param x0 Les NLSF de la trame précédente.
				 * @param x1 Les NLSF de la trame courante.
				 * @param ifact_Q2 Le facteur, de 0 (x0) à 4 (x1).
				 * @param d L'ordre (nombre de valeurs).
				 */
				static void InterpolateNlsf(int16 *xi, const int16 *x0, const int16 *x1, int32 ifact_Q2, int32 d);

				/**
				 * @fn SelfTest
				 * @brief Vérifie l'aller-retour du type, du facteur et de la graine, et l'interpolation aux points
				 *        0, 2 et 4.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKSILKFRAMETYPE_H__
