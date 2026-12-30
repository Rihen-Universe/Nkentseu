// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltPvq.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le PVQ de CELT (cwrs.c) : un vecteur de K pulsations signées sur N dimensions, numéroté de façon
 *        combinatoire dans [0, V(N,K)).
 * @ingroup MediaModule
 * @note Chaque bande code ainsi sa forme spectrale. L'aller-retour vecteur, indice, vecteur est prouvé par le
 *       test intégré.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTPVQ_H__
#define __NKENTSEU_NKMEDIA_NKCELTPVQ_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltPvq
		 * @brief Le comptage et le codage des vecteurs de pulsations (CWRS).
		 * @ingroup MediaModule
		 */
		struct NkCeltPvq {
			public:
				// Nombre de vecteurs de pulses de dimension n avec k pulses (V(n,k)).
				/**
				 * @fn V
				 * @brief Le nombre de vecteurs de dimension n portant k pulsations, V(n, k).
				 * @param n La dimension.
				 * @param k Le nombre de pulsations.
				 * @return V(n, k) ; 1 si k vaut 0 ; 0 si n vaut 0 avec k > 0, si un argument est négatif ou si k
				 *         dépasse la table interne (200).
				 */
				static uint32 V(int32 n, int32 k);

				// Décode un vecteur de pulses `y` (n dimensions, k pulses) depuis le range decoder.
				/**
				 * @fn DecodePulses
				 * @brief Décode un vecteur de pulsations depuis le décodeur à plage.
				 * @param dec Le décodeur à plage.
				 * @param y Reçoit les n composantes.
				 * @param n La dimension ; rien n'est lu si n < 2.
				 * @param k Le nombre de pulsations ; rien n'est lu si k <= 0.
				 */
				static void DecodePulses(NkOpusRangeDecoder &dec, int32 *y, int32 n, int32 k);
				// Encode un vecteur de pulses `y` (n, k) dans le range encoder.
				/**
				 * @fn EncodePulses
				 * @brief Encode un vecteur de pulsations dans le codeur à plage.
				 * @param enc Le codeur à plage.
				 * @param y Les n composantes.
				 * @param n La dimension ; rien n'est écrit si n < 2.
				 * @param k Le nombre de pulsations ; rien n'est écrit si k <= 0.
				 */
				static void EncodePulses(NkOpusRangeEncoder &enc, const int32 *y, int32 n, int32 k);

				/**
				 * @fn SelfTest
				 * @brief Vérifie des valeurs connues de V(n, k), l'aller-retour vecteur, indice, vecteur et
				 *        l'aller-retour par le codeur à plage.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTPVQ_H__
