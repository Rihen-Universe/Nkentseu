/**
 * @file NkVfxLiveness.h
 * @brief Le contrôle de vie : un système s'exécute-t-il vraiment, ou ne fait-il que s'enregistrer ?
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkvfx-controle-de-vie.md
 * @ingroup NKVFX
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKVFX_NKVFXLIVENESS_H__
#define __NKENTSEU_NKVFX_NKVFXLIVENESS_H__

#include "NKTime/NkChrono.h"
// NK_FORCE_INLINE vient de NkFunctions.h : sans lui, un programme qui n'inclut que cet en-tête ne compile pas
// (banc : NKVFX/tests/test_liveness_header.cpp).
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace vfx {

		/**
		 * @typedef NkLivenessTick
		 * @brief Un tick opaque : l'hôte fait UNE image (ou un appel) à la résolution demandée.
		 * @param ctx Le contexte de l'hôte, passé tel quel par NkMeasureLiveness.
		 * @param resolution La résolution de cet appel (par exemple le nombre de colonnes d'une grille).
		 * @note Il ne rend rien : seul compte le temps qu'il y passe.
		 */
		typedef void (*NkLivenessTick)(void *ctx, uint32 resolution);

		/**
		 * @struct NkLivenessReport
		 * @brief Le rapport d'une mesure de vie : les deux résolutions, leurs médianes et leur rapport.
		 */
		struct NkLivenessReport {
				uint32 resLow = 0, resHigh = 0; ///< les deux résolutions mesurées
				float64 usLow = 0.0;			///< médiane, en microsecondes, à resLow
				float64 usHigh = 0.0;			///< médiane, en microsecondes, à resHigh
				float64 ratio = 0.0;			///< usHigh / usLow ; 0 si usLow est nul (rien mesuré)
				uint32 samples = 0;				///< échantillons retenus (32 au plus ; 0 si rien n'a été mesuré)
		};

		namespace detail {
			// Médiane sans STL : tri par insertion sur un petit tableau. Les
			// échantillons sont peu nombreux par construction (≤ 32).
			NK_FORCE_INLINE float64 NkMedian(float64 *v, uint32 n) noexcept {
				for (uint32 i = 1; i < n; ++i) {
					const float64 x = v[i];
					uint32 j = i;
					while (j > 0 && v[j - 1] > x) {
						v[j] = v[j - 1];
						--j;
					}
					v[j] = x;
				}
				if (n == 0)
					return 0.0;
				return (n & 1u) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
			}

			/// @brief Chronomètre `count` ticks consécutifs et rend le temps moyen d'un tick, en microsecondes.
			NK_FORCE_INLINE float64 NkTimeTicks(NkLivenessTick tick, void *ctx, uint32 res, uint32 count) noexcept {
				NkChrono timer;
				for (uint32 k = 0; k < count; ++k)
					tick(ctx, res);
				return timer.Elapsed().ToMicroseconds() / (float64)(count == 0u ? 1u : count);
			}
		} // namespace detail

		/**
		 * @fn NkMeasureLiveness
		 * @brief Mesure le temps d'un tick à deux résolutions, en alternant, et rend le rapport des médianes.
		 * @param tick Le tick à chronométrer ; nul : rapport vide.
		 * @param ctx Le contexte passé à chaque appel de `tick`.
		 * @param resLow La résolution basse.
		 * @param resHigh La résolution haute.
		 * @param samples Le nombre d'échantillons par résolution, borné à 32 ; zéro : rapport vide.
		 * @param ticksPerSample Les ticks consécutifs chronométrés par échantillon (zéro vaut 1).
		 * @return Le rapport : médianes en microsecondes par tick, et `ratio` = usHigh / usLow.
		 * @note Un tick de chauffe à chaque résolution précède la mesure. Le seuil de jugement appartient à l'appelant.
		 */
		inline NkLivenessReport NkMeasureLiveness(NkLivenessTick tick, void *ctx, uint32 resLow, uint32 resHigh,
												  uint32 samples, uint32 ticksPerSample) noexcept {
			NkLivenessReport r;
			r.resLow = resLow;
			r.resHigh = resHigh;
			if (tick == nullptr || samples == 0u)
				return r;
			if (samples > 32u)
				samples = 32u;
			if (ticksPerSample == 0u)
				ticksPerSample = 1u;

			tick(ctx, resLow);
			tick(ctx, resHigh);

			float64 low[32], high[32];
			for (uint32 s = 0; s < samples; ++s) {
				low[s] = detail::NkTimeTicks(tick, ctx, resLow, ticksPerSample);
				high[s] = detail::NkTimeTicks(tick, ctx, resHigh, ticksPerSample);
			}
			r.samples = samples;
			r.usLow = detail::NkMedian(low, samples);
			r.usHigh = detail::NkMedian(high, samples);
			r.ratio = (r.usLow > 0.0) ? (r.usHigh / r.usLow) : 0.0;
			return r;
		}

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFX_NKVFXLIVENESS_H__
