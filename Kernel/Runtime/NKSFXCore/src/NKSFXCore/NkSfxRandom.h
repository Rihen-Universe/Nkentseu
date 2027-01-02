/**
 * @file NkSfxRandom.h
 * @brief Le hasard à graine des sons : la même graine rend la même suite, sur toutes les machines.
 * @details SplitMix64 : du calcul entier seulement, un état de huit octets, et une fonction de mélange qui sert aussi à
 *          tirer une valeur par son rang (sans état), ce que les ondulations en boucle exigent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXRANDOM_H__
#define __NKENTSEU_NKSFXCORE_NKSFXRANDOM_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace sfx {

		/// @brief Mélange les bits d'un entier : deux entrées voisines rendent deux sorties sans rapport visible.
		/// @param x L'entier à mélanger.
		/// @return L'entier mélangé.
		inline uint64 NkSfxMix(uint64 x) noexcept {
			x = (x ^ (x >> 30u)) * 0xBF58476D1CE4E5B9ull;
			x = (x ^ (x >> 27u)) * 0x94D049BB133111EBull;
			return x ^ (x >> 31u);
		}

		/// @brief Une graine faite de deux autres.
		/// @param a La première graine.
		/// @param b La seconde graine, ou un rang.
		/// @return La graine combinée ; échanger a et b en donne une autre.
		inline uint64 NkSfxCombine(uint64 a, uint64 b) noexcept {
			return NkSfxMix(a * 0x9E3779B97F4A7C15ull + NkSfxMix(b + 0x632BE59BD9B4E019ull));
		}

		/// @brief Une suite de nombres au hasard, entièrement fixée par sa graine.
		class NkSfxRandom {
			public:
				/// @brief Ouvre une suite.
				/// @param seed La graine.
				explicit NkSfxRandom(uint64 seed) noexcept : mState(seed) {
				}

				/// @brief Le tirage suivant, sur 64 bits.
				/// @return Un entier tiré uniformément.
				uint64 Next() noexcept {
					mState += 0x9E3779B97F4A7C15ull;
					return NkSfxMix(mState);
				}

				/// @brief Un réel tiré uniformément dans [0, 1[.
				/// @return Le tirage, sur 24 bits (tous exacts en float32).
				float32 Unit() noexcept {
					return static_cast<float32>(Next() >> 40u) * (1.f / 16777216.f);
				}

				/// @brief Un réel tiré uniformément dans [-1, 1[.
				/// @return Le tirage.
				float32 Signed() noexcept {
					return Unit() * 2.f - 1.f;
				}

			private:
				uint64 mState = 0u; ///< l'état de la suite
		};

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXRANDOM_H__
