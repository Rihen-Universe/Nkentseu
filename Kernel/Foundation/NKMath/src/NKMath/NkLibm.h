// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLibm.h
// =============================================================================
// Description :
//   Les fonctions mathématiques de base, écrites pour Nkentseu, sans la bibliothèque mathématique standard.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// =============================================================================
// NKMath/NkLibm.h
// Les fonctions mathématiques de base, écrites pour Nkentseu, sans <math.h>.
//
// Rodolf (22/10/2026) : « penses-tu que tu pourras aussi faire de même pour la
// bibliothèque mathématique, avec sin, cos, etc. ? » (après NkSortie, qui
// remplace fputs et printf).
//
// Trois familles, trois façons de faire aussi bien que la libm :
//  1. EXACTES, par manipulation des bits ou par une instruction du processeur :
//     Fabs, Copysign, Trunc, Floor, Ceil, Round, Sqrt. Résultat identique à la
//     libm, au bit près.
//  2. sin, cos, tan : réduction de l'angle modulo pi/2, puis un polynôme sur
//     [-pi/4, pi/4]. Les noyaux et la réduction moyenne suivent fdlibm (Sun,
//     1993) par musl ; leur avis de licence est recopié dans NkLibm.cpp. Pour
//     les très grands angles (au-delà de 2^20 * pi/2), réduction EXACTE de
//     Payne et Hanek, écrite ici avec des entiers de 128 bits, sur 1 472 bits de
//     2/pi CALCULÉS en entiers exacts (formule de Machin), pas recopiés.
//  3. exp et log : réduction par ln 2, puis l'approximation de fdlibm.
//
// Les versions float32 passent par le calcul float64 : précision au moins égale
// à celle de sinf, expf... de la libm.
//
// Le banc contre la libm (écart en ULP, valeurs spéciales, temps) :
// NKMath/bancs/banc_libm.cpp.
//
// DATE : 2026-10-22
// LICENCE : Proprietary - All Rights Reserved (see LICENSE) ; les parties issues
//           de fdlibm gardent leur avis (voir NkLibm.cpp)
// =============================================================================
/**
 * @file NkLibm.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Fonctions mathématiques de base (sin, cos, sqrt...) écrites pour Nkentseu, sans <math.h>.
 * @ingroup NKMath
 */

#pragma once
#ifndef NK_MATH_NKLIBM_H_INCLUDED
#define NK_MATH_NKLIBM_H_INCLUDED

#include "NKCore/NkTypes.h"
#include "NKMath/NkMathApi.h"

namespace nkentseu {
	namespace math {
		namespace libm {

			// ── 1. Exactes, EN LIGNE ici : comme les fonctions intégrées du
			// compilateur (fabs, sqrt), elles ne coûtent pas d'appel. ───────
			namespace detail {
				union NkWord {
						float64 f;
						uint64 u;
				};

				inline uint64 Bits(float64 x) noexcept {
					NkWord m;
					m.f = x;
					return m.u;
				}

				inline float64 DeBits(uint64 u) noexcept {
					NkWord m;
					m.u = u;
					return m.f;
				}
			} // namespace detail

			/**
			 * @brief Valeur absolue de `x` ; exacte, par masquage du bit de signe.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : valeur absolue de `x`
			 */
			inline float64 Fabs(float64 x) noexcept {
				return detail::DeBits(detail::Bits(x) & 0x7FFFFFFFFFFFFFFFull);
			}

			/**
			 * @brief Valeur absolue de `x` avec le signe de `sign` ; exact, par manipulation des bits.
			 * @param x Argument réel de la fonction
			 * @param sign Valeur dont on prend le signe
			 * @return La valeur calculée : valeur absolue de `x` avec le signe de `sign`
			 */
			inline float64 Copysign(float64 x, float64 sign) noexcept {
				return detail::DeBits((detail::Bits(x) & 0x7FFFFFFFFFFFFFFFull) |
									  (detail::Bits(sign) & 0x8000000000000000ull));
			}

			/**
			 * @brief Partie entière de `x` (arrondi vers zéro) ; exacte.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : partie entière de `x` (arrondi vers zéro)
			 */
			inline float64 Trunc(float64 x) noexcept {
				// |x| < 2^52 : la conversion vers un entier de 64 bits tronque, en une
				// instruction (cvttsd2si), et l'aller-retour est exact. Au-delà, x est
				// déjà entier (ou infini, ou NaN). Copysign garde le zéro négatif.
				if (Fabs(x) < 4503599627370496.0)
					return Copysign((float64)(int64)x, x);
				return x;
			}

			/**
			 * @brief Floor, Ceil, Round SANS BRANCHEMENT : la comparaison devient 0 ou 1
			 * (mesuré le 22/10 : avec un « ? : », Ceil et Round coûtaient trois fois
			 * la libm sur des valeurs au hasard, le processeur se trompant de branche).
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : floor, Ceil, Round SANS BRANCHEMENT
			 */
			inline float64 Floor(float64 x) noexcept {
				const float64 t = Trunc(x);
				return t - (float64)(t > x); // seul un négatif non entier descend ; -0 reste -0
			}

			/**
			 * @brief Plus petit entier supérieur ou égal à `x` ; exact, sans branchement.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : plus petit entier supérieur ou égal à `x`
			 */
			inline float64 Ceil(float64 x) noexcept {
				const float64 t = Trunc(x);
				return Copysign(t + (float64)(t < x), x); // Copysign : ceil(-0,5) = -0
			}

			/**
			 * @brief Entier le plus proche de `x` ; la moitié s'éloigne de zéro, comme `round()`.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : entier le plus proche de `x`
			 */
			inline float64 Round(float64 x) noexcept { // la moitié s'éloigne de zéro, comme round()
				const float64 t = Trunc(x);
				// x - t est exact (t est x sans ses bits de fraction) : pas le piège
				// de floor(x + 0,5), faux pour 0,49999999999999994.
				return t + Copysign((float64)(Fabs(x - t) >= 0.5), x);
			}

			/**
			 * @brief Racine carrée de `x`, float64 ; instruction du processeur, résultat identique à la libm au bit
			 * près.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : racine carrée de `x`, float64
			 */
			NKENTSEU_MATH_API float64 Sqrt(float64 x) noexcept;
			/**
			 * @brief Racine carrée de `x`, float32 ; calculée en float64 puis ramenée.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : racine carrée de `x`, float32
			 */
			NKENTSEU_MATH_API float32 Sqrt(float32 x) noexcept;

			/**
			 * @brief Sinus de `x`, en radians.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : sinus de `x`, en radians
			 */
			NKENTSEU_MATH_API float64 Sin(float64 x) noexcept;
			/**
			 * @brief Cosinus de `x` (radians), float64 ; réduction modulo pi/2 puis polynôme (méthode fdlibm).
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : cosinus de `x` (radians), float64
			 */
			NKENTSEU_MATH_API float64 Cos(float64 x) noexcept;
			/**
			 * @brief Tangente de `x` (radians), float64 ; réduction modulo pi/2 puis polynôme (méthode fdlibm).
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : tangente de `x` (radians), float64
			 */
			NKENTSEU_MATH_API float64 Tan(float64 x) noexcept;
			/**
			 * @brief Sinus de `x` (radians), float32 ; calculé en float64 puis ramené.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : sinus de `x` (radians), float32
			 */
			NKENTSEU_MATH_API float32 Sin(float32 x) noexcept;
			/**
			 * @brief Cosinus de `x` (radians), float32 ; calculé en float64 puis ramené.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : cosinus de `x` (radians), float32
			 */
			NKENTSEU_MATH_API float32 Cos(float32 x) noexcept;
			/**
			 * @brief Tangente de `x` (radians), float32 ; calculée en float64 puis ramenée.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : tangente de `x` (radians), float32
			 */
			NKENTSEU_MATH_API float32 Tan(float32 x) noexcept;

			/**
			 * @brief Exponentielle de `x`.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : exponentielle de `x`
			 */
			NKENTSEU_MATH_API float64 Exp(float64 x) noexcept;
			/**
			 * @brief Logarithme népérien de `x`, float64 ; réduction par ln 2 puis approximation de fdlibm.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : logarithme népérien de `x`, float64
			 */
			NKENTSEU_MATH_API float64 Log(float64 x) noexcept;
			/**
			 * @brief Exponentielle de `x`, float32 ; calculée en float64 puis ramenée.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : exponentielle de `x`, float32
			 */
			NKENTSEU_MATH_API float32 Exp(float32 x) noexcept;
			/**
			 * @brief Logarithme népérien de `x`, float32 ; calculé en float64 puis ramené.
			 * @param x Argument réel de la fonction
			 * @return La valeur calculée : logarithme népérien de `x`, float32
			 */
			NKENTSEU_MATH_API float32 Log(float32 x) noexcept;

			/**
			 * @brief x * 2^n, sans perte tant que le résultat est représentable.
			 * @param x Valeur à multiplier
			 * @param n Exposant de la puissance de 2 (résultat : x * 2^n)
			 * @return Le résultat de x * 2^n
			 */
			NKENTSEU_MATH_API float64 Scalbn(float64 x, int32 n) noexcept;

		} // namespace libm
	} // namespace math
} // namespace nkentseu

#endif // NK_MATH_NKLIBM_H_INCLUDED
