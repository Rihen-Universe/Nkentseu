// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltRate.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La conversion entre bits et pulsations de CELT (rate.c), le cœur de l'allocation.
 * @ingroup MediaModule
 * @note Coder K pulsations sur N dimensions coûte environ log2(V(N,K)) bits ; l'allocation répartit un budget
 *       par bande et en tire K. Le coût est compté en huitièmes de bit (BITRES), en virgule fixe exacte au bit
 *       (log2 par carrés successifs, RFC 6716), donc compatible avec les autres décodeurs. S'appuie sur
 *       NkCeltPvq::V.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTRATE_H__
#define __NKENTSEU_NKMEDIA_NKCELTRATE_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltRate
		 * @brief Le coût en bits des pulsations, et le cache d'indices get_pulses de la RFC 6716.
		 * @ingroup MediaModule
		 */
		struct NkCeltRate {
			public:
				static constexpr int32 kBitRes = 3; // résolution : 1 bit = 8 unités (1<<3)

				// Coût (unités BITRES) pour coder K pulses sur N dimensions = Log2Frac(V(N,K)).
				/**
				 * @fn PulsesToBits
				 * @brief Le coût de K pulsations sur N dimensions, Log2Frac(V(N, K)).
				 * @param N La dimension.
				 * @param K Le nombre de pulsations.
				 * @return Le coût en huitièmes de bit ; 0 si K <= 0, si N < 1 ou si V(N, K) <= 1.
				 */
				static int32 PulsesToBits(int32 N, int32 K);
				// Nombre max de pulses K tel que PulsesToBits(N,K) ≤ budget (unités BITRES).
				/**
				 * @fn BitsToPulses
				 * @brief Le plus grand K dont le coût tient dans le budget.
				 * @param N La dimension.
				 * @param budget Le budget en huitièmes de bit.
				 * @return K, au plus 512 et arrêté avant que V(N, K) déborde 31 bits ; 0 si budget <= 0 ou N < 1.
				 */
				static int32 BitsToPulses(int32 N, int32 budget);

				// --- Cache de pulses (structure d'index get_pulses, RFC 6716) ---
				// V(N,K) tient-il dans 32 bits ? (tables maxN/maxK du format).
				/**
				 * @fn FitsIn32
				 * @brief Dit si V(N, K) tient dans 32 bits, d'après les tables maxN et maxK du format.
				 * @param N La dimension.
				 * @param K Le nombre de pulsations.
				 * @return true si la valeur tient.
				 */
				static bool FitsIn32(int32 N, int32 K);
				// Mapping index→pulses réels : get_pulses(q).
				/**
				 * @fn GetPulses
				 * @brief Le nombre réel de pulsations d'un indice de cache, get_pulses(q).
				 * @param q L'indice de cache.
				 * @return q si q < 8, sinon (8 + (q & 7)) << ((q >> 3) - 1).
				 */
				static int32 GetPulses(int32 q);
				// Index de cache `q` (0..count) dont le coût tient dans `bits` (recherche dichotomique).
				/**
				 * @fn Bits2Pulses
				 * @brief L'indice de cache dont le coût est le plus proche du budget (recherche dichotomique,
				 *        arrondi au plus proche comme bits2pulses).
				 * @param N La dimension.
				 * @param bits Le budget en huitièmes de bit.
				 * @return L'indice q, entre 0 et le nombre d'entrées du cache.
				 * @note Vérifié au 24/12/2026 : l'indice rendu peut coûter un peu plus que bits ; le commentaire
				 *       ci-dessus (« tient dans ») est donc approximatif.
				 */
				static int32 Bits2Pulses(int32 N, int32 bits);
				// Coût (unités BITRES) de l'index de cache `q`.
				/**
				 * @fn Pulses2Bits
				 * @brief Le coût d'un indice de cache.
				 * @param N La dimension.
				 * @param q L'indice de cache.
				 * @return Le coût en huitièmes de bit ; 0 si q vaut 0.
				 */
				static int32 Pulses2Bits(int32 N, int32 q);

				/**
				 * @fn SelfTest
				 * @brief Vérifie la croissance du coût, l'aller-retour entre bits et pulsations, la cohérence du
				 *        budget et quelques valeurs connues du cache.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTRATE_H__
