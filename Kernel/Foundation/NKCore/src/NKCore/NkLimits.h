// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLimits.h
// =============================================================================
// Description :
//   Limites numériques portables sans dépendance à <limits>.
//
// Caractéristiques :
//  - Template NkNumericLimits<T> inspiré de std::numeric_limits
//  - Spécialisations pour types entiers signés/non-signés (8/16/32/64 bits)
//  - Spécialisations pour flottants (float32/float64) avec valeurs IEEE 754
//  - Constantes constexpr pour évaluation compile-time
//  - Accès aux valeurs spéciales : min, max, epsilon, infinity, NaN
//  - Métadonnées : digits, radix, exponent ranges pour calculs génériques
//  - Intégration avec NkTypes.h pour les alias de types nk_*
//
// Intégration :
//  - Utilise NKCore/NkTypes.h pour les définitions de types fondamentaux
//  - Utilise NKCore/NkExport.h pour les macros d'export si nécessaire
//  - Compatible C++11+ avec support constexpr complet
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkLimits.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkNumericLimits : les bornes de chaque type numérique, sans <limits>.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/types_et_limites.cpp
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/limites.cpp (les fragments de a_compiler/NkLimits.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkLimits.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKLIMITS_H_INCLUDED
#define NKENTSEU_CORE_NKLIMITS_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des modules de base pour les types et exports.

#include "NkTypes.h"
#include "NkExport.h"

// -------------------------------------------------------------------------
// SECTION 2 : ESPACE DE NOMS PRINCIPAL
// -------------------------------------------------------------------------
// Déclaration de l'espace de noms principal nkentseu.

namespace nkentseu {

	// ====================================================================
	// SECTION 3 : TEMPLATE GÉNÉRIQUE NKNUMERICLIMITS
	// ====================================================================
	// Définition du template de base avec spécialisations partielles.

	/**
	 * @defgroup NumericLimitsTemplates Templates de Limites Numériques
	 * @brief Template générique et spécialisations pour limites des types
	 * @ingroup CoreUtilities
	 *
	 * Ce système fournit un accès portable aux propriétés et limites
	 * des types numériques, sans dépendre de la bibliothèque standard.
	 * Inspiré de std::numeric_limits mais adapté aux types nk_* du framework.
	 *
	 * @note
	 *   - is_specialized = false pour le template générique (non spécialisé)
	 *   - is_specialized = true pour les spécialisations supportées
	 *   - Toutes les méthodes constexpr sont évaluables à la compilation
	 *   - Les flottants ont des méthodes non-constexpr pour infinity/NaN (bit-level)
	 *
	 * @example
	 * @code
	 * // Utilisation générique avec template
	 * template <typename T>
	 * T ClampToRange(T value) {
	 *     static_assert(nkentseu::NkNumericLimits<T>::is_specialized,
	 *                   "Type not supported by NkNumericLimits");
	 *     return nkentseu::NkClamp(value,
	 *         nkentseu::NkNumericLimits<T>::min(),
	 *         nkentseu::NkNumericLimits<T>::max());
	 * }
	 *
	 * // Accès direct aux limites
	 * auto minInt32 = nkentseu::NkNumericLimits<nk_int32>::min();  // -2147483648
	 * auto maxUint64 = nkentseu::NkNumericLimits<nk_uint64>::max(); // 18446744073709551615
	 * auto floatEpsilon = nkentseu::NkNumericLimits<nk_float32>::epsilon(); // ~1.19e-7
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Template générique pour limites numériques (non spécialisé par défaut)
	 * @tparam T Type numérique pour lequel obtenir les limites
	 * @ingroup NumericLimitsTemplates
	 *
	 * Ce template de base indique que le type T n'est pas supporté
	 * (is_specialized = false). Les types supportés ont des spécialisations
	 * explicites définies plus bas dans ce fichier.
	 *
	 * @note
	 *   Utiliser static_assert avec is_specialized pour vérifier le support
	 *   d'un type dans du code générique.
	 */
	template <typename T> struct NkNumericLimits {
			/** @brief Indique si ce type a une spécialisation définie */
			static constexpr nk_bool is_specialized = false;
	};

	/** @} */ // End of NumericLimitsTemplates

	// ====================================================================
	// SECTION 4 : SPÉCIALISATIONS POUR TYPES ENTIERS 8 BITS
	// ====================================================================
	// Limites et propriétés pour nk_int8 et nk_uint8.

	/**
	 * @brief Spécialisation pour nk_int8 (entier signé 8 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [-128, 127]
	 *   - digits = 7 (bits de valeur, hors bit de signe)
	 *   - digits10 = 2 (chiffres décimaux garantis sans perte)
	 */
	template <> struct NkNumericLimits<nk_int8> {
			/** @brief Ce type est spécialisé */
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			/** @brief Type signé */
			static constexpr nk_bool is_signed = true; ///< Le type porte un signe.
			/** @brief Type entier (non flottant) */
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable
			 * @return NKENTSEU_INT8_MIN (-128)
			 */
			static constexpr nk_int8 min() noexcept {
				return NKENTSEU_INT8_MIN;
			}

			/**
			 * @brief Valeur maximale représentable
			 * @return NKENTSEU_INT8_MAX (127)
			 */
			static constexpr nk_int8 max() noexcept {
				return NKENTSEU_INT8_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour les entiers signés)
			 * @return Même valeur que min()
			 */
			static constexpr nk_int8 lowest() noexcept {
				return min();
			}

			/** @brief Nombre de bits non-signes dans la représentation (7 pour int8) */
			static constexpr nk_int32 digits = 7;
			/** @brief Nombre de chiffres décimaux représentables sans perte */
			static constexpr nk_int32 digits10 = 2;
	};

	/**
	 * @brief Spécialisation pour nk_uint8 (entier non-signé 8 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [0, 255]
	 *   - digits = 8 (tous les bits sont de valeur)
	 *   - digits10 = 2 (255 tient sur 3 chiffres mais 2 sont garantis)
	 */
	template <> struct NkNumericLimits<nk_uint8> {
			/** @brief Ce type est spécialisé */
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			/** @brief Type non-signé */
			static constexpr nk_bool is_signed = false; ///< Le type est non signé.
			/** @brief Type entier (non flottant) */
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable
			 * @return 0
			 */
			static constexpr nk_uint8 min() noexcept {
				return 0;
			}

			/**
			 * @brief Valeur maximale représentable
			 * @return NKENTSEU_UINT8_MAX (255)
			 */
			static constexpr nk_uint8 max() noexcept {
				return NKENTSEU_UINT8_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour les non-signés)
			 * @return Même valeur que min()
			 */
			static constexpr nk_uint8 lowest() noexcept {
				return min();
			}

			/** @brief Nombre de bits de valeur (8 pour uint8) */
			static constexpr nk_int32 digits = 8;
			/** @brief Nombre de chiffres décimaux représentables sans perte */
			static constexpr nk_int32 digits10 = 2;
	};

	// ====================================================================
	// SECTION 5 : SPÉCIALISATIONS POUR TYPES ENTIERS 16 BITS
	// ====================================================================
	// Limites et propriétés pour nk_int16 et nk_uint16.

	/**
	 * @brief Spécialisation pour nk_int16 (entier signé 16 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [-32768, 32767]
	 *   - digits = 15, digits10 = 4
	 */
	template <> struct NkNumericLimits<nk_int16> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = true; ///< Le type porte un signe.
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable : -32 768.
			 * @return NKENTSEU_INT16_MIN.
			 */
			static constexpr nk_int16 min() noexcept {
				return NKENTSEU_INT16_MIN;
			}

			/**
			 * @brief Valeur maximale représentable : 32 767.
			 * @return NKENTSEU_INT16_MAX.
			 */
			static constexpr nk_int16 max() noexcept {
				return NKENTSEU_INT16_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour un entier).
			 * @return Même valeur que min().
			 */
			static constexpr nk_int16 lowest() noexcept {
				return min();
			}

			static constexpr nk_int32 digits = 15; ///< Bits de valeur, signe exclu.
			static constexpr nk_int32 digits10 = 4; ///< Chiffres décimaux conservés sans perte.
	};

	/**
	 * @brief Spécialisation pour nk_uint16 (entier non-signé 16 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [0, 65535]
	 *   - digits = 16, digits10 = 4
	 */
	template <> struct NkNumericLimits<nk_uint16> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = false; ///< Le type est non signé.
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable : 0.
			 * @return 0.
			 */
			static constexpr nk_uint16 min() noexcept {
				return 0;
			}

			/**
			 * @brief Valeur maximale représentable : 65 535.
			 * @return NKENTSEU_UINT16_MAX.
			 */
			static constexpr nk_uint16 max() noexcept {
				return NKENTSEU_UINT16_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour un entier).
			 * @return Même valeur que min().
			 */
			static constexpr nk_uint16 lowest() noexcept {
				return min();
			}

			static constexpr nk_int32 digits = 16; ///< Bits de valeur.
			static constexpr nk_int32 digits10 = 4; ///< Chiffres décimaux conservés sans perte.
	};

	// ====================================================================
	// SECTION 6 : SPÉCIALISATIONS POUR TYPES ENTIERS 32 BITS
	// ====================================================================
	// Limites et propriétés pour nk_int32 et nk_uint32.

	/**
	 * @brief Spécialisation pour nk_int32 (entier signé 32 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [-2147483648, 2147483647]
	 *   - digits = 31, digits10 = 9
	 */
	template <> struct NkNumericLimits<nk_int32> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = true; ///< Le type porte un signe.
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable : -2 147 483 648.
			 * @return NKENTSEU_INT32_MIN.
			 */
			static constexpr nk_int32 min() noexcept {
				return NKENTSEU_INT32_MIN;
			}

			/**
			 * @brief Valeur maximale représentable : 2 147 483 647.
			 * @return NKENTSEU_INT32_MAX.
			 */
			static constexpr nk_int32 max() noexcept {
				return NKENTSEU_INT32_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour un entier).
			 * @return Même valeur que min().
			 */
			static constexpr nk_int32 lowest() noexcept {
				return min();
			}

			static constexpr nk_int32 digits = 31; ///< Bits de valeur, signe exclu.
			static constexpr nk_int32 digits10 = 9; ///< Chiffres décimaux conservés sans perte.
	};

	/**
	 * @brief Spécialisation pour nk_uint32 (entier non-signé 32 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [0, 4294967295]
	 *   - digits = 32, digits10 = 9
	 */
	template <> struct NkNumericLimits<nk_uint32> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = false; ///< Le type est non signé.
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable : 0.
			 * @return 0.
			 */
			static constexpr nk_uint32 min() noexcept {
				return 0;
			}

			/**
			 * @brief Valeur maximale représentable : 4 294 967 295.
			 * @return NKENTSEU_UINT32_MAX.
			 */
			static constexpr nk_uint32 max() noexcept {
				return NKENTSEU_UINT32_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour un entier).
			 * @return Même valeur que min().
			 */
			static constexpr nk_uint32 lowest() noexcept {
				return min();
			}

			static constexpr nk_int32 digits = 32; ///< Bits de valeur.
			static constexpr nk_int32 digits10 = 9; ///< Chiffres décimaux conservés sans perte.
	};

	// ====================================================================
	// SECTION 7 : SPÉCIALISATIONS POUR TYPES ENTIERS 64 BITS
	// ====================================================================
	// Limites et propriétés pour nk_int64 et nk_uint64.

	/**
	 * @brief Spécialisation pour nk_int64 (entier signé 64 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [-9223372036854775808, 9223372036854775807]
	 *   - digits = 63, digits10 = 18
	 */
	template <> struct NkNumericLimits<nk_int64> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = true; ///< Le type porte un signe.
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable : -2^63.
			 * @return NKENTSEU_INT64_MIN.
			 */
			static constexpr nk_int64 min() noexcept {
				return NKENTSEU_INT64_MIN;
			}

			/**
			 * @brief Valeur maximale représentable : 2^63 - 1.
			 * @return NKENTSEU_INT64_MAX.
			 */
			static constexpr nk_int64 max() noexcept {
				return NKENTSEU_INT64_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour un entier).
			 * @return Même valeur que min().
			 */
			static constexpr nk_int64 lowest() noexcept {
				return min();
			}

			static constexpr nk_int32 digits = 63; ///< Bits de valeur, signe exclu.
			static constexpr nk_int32 digits10 = 18; ///< Chiffres décimaux conservés sans perte.
	};

	/**
	 * @brief Spécialisation pour nk_uint64 (entier non-signé 64 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Plage : [0, 18446744073709551615]
	 *   - digits = 64, digits10 = 19
	 */
	template <> struct NkNumericLimits<nk_uint64> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = false; ///< Le type est non signé.
			static constexpr nk_bool is_integer = true; ///< Le type est un entier.

			/**
			 * @brief Valeur minimale représentable : 0.
			 * @return 0.
			 */
			static constexpr nk_uint64 min() noexcept {
				return 0;
			}

			/**
			 * @brief Valeur maximale représentable : 2^64 - 1.
			 * @return NKENTSEU_UINT64_MAX.
			 */
			static constexpr nk_uint64 max() noexcept {
				return NKENTSEU_UINT64_MAX;
			}

			/**
			 * @brief Plus petite valeur (identique à min() pour un entier).
			 * @return Même valeur que min().
			 */
			static constexpr nk_uint64 lowest() noexcept {
				return min();
			}

			static constexpr nk_int32 digits = 64; ///< Bits de valeur.
			static constexpr nk_int32 digits10 = 19; ///< Chiffres décimaux conservés sans perte.
	};

	// ====================================================================
	// SECTION 8 : SPÉCIALISATIONS POUR TYPES FLOTTANTS
	// ====================================================================
	// Limites IEEE 754 pour nk_float32 et nk_float64.

	/**
	 * @brief Spécialisation pour nk_float32 (flottant simple précision 32 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Format IEEE 754 binary32
	 *   - digits = 24 bits de mantisse (23 explicites + 1 implicite)
	 *   - digits10 = 6 chiffres décimaux de précision garantie
	 *   - max_digits10 = 9 pour round-trip decimal → float → decimal sans perte
	 *   - radix = 2 (représentation binaire)
	 *
	 * @warning
	 *   Les méthodes infinity() et quiet_NaN() ne sont pas constexpr car elles
	 *   nécessitent une manipulation bit-level via union (non constexpr en C++11).
	 *   En C++20+, ces méthodes pourraient être rendues constexpr avec std::bit_cast.
	 *
	 * @example
	 * @code
	 * // Comparaison flottante avec epsilon
	 * bool FloatEqual(nk_float32 a, nk_float32 b) {
	 *     using Limits = nkentseu::NkNumericLimits<nk_float32>;
	 *     return nkentseu::NkAbs(a - b) < Limits::epsilon();
	 * }
	 *
	 * // Détection de valeurs spéciales
	 * nk_float32 inf = nkentseu::NkNumericLimits<nk_float32>::infinity();
	 * if (x >= inf) { /\* x est infini *\/ }
	 *
	 * nk_float32 nan = nkentseu::NkNumericLimits<nk_float32>::quiet_NaN();
	 * if (x != x) { /\* x est NaN (seul NaN n'est pas égal à lui-même) *\/ }
	 * @endcode
	 */
	template <> struct NkNumericLimits<nk_float32> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = true; ///< Le type porte un signe.
			static constexpr nk_bool is_integer = false; ///< Le type n'est pas un entier.
			static constexpr nk_bool is_exact =
				false; ///< Les flottants ne représentent pas toutes les valeurs exactement

			/**
			 * @brief Plus petite valeur normalisée positive
			 * @return ~1.175494e-38f (2^-126)
			 */
			static constexpr nk_float32 min() noexcept {
				return NKENTSEU_FLOAT32_MIN;
			}

			/**
			 * @brief Plus grande valeur finie représentable
			 * @return ~3.402823e+38f ((2-2^-23) × 2^127)
			 */
			static constexpr nk_float32 max() noexcept {
				return NKENTSEU_FLOAT32_MAX;
			}

			/**
			 * @brief Plus petite valeur (négative) représentable
			 * @return -max()
			 */
			static constexpr nk_float32 lowest() noexcept {
				return -NKENTSEU_FLOAT32_MAX;
			}

			/**
			 * @brief Epsilon machine : différence entre 1.0 et la prochaine valeur représentable
			 * @return ~1.192093e-07f (2^-23)
			 * @note Utile pour les comparaisons flottantes avec tolérance
			 */
			static constexpr nk_float32 epsilon() noexcept {
				return 1.192092896e-07f;
			}

			/**
			 * @brief Infini positif (IEEE 754)
			 * @return Valeur représentant +∞
			 * @note Représentation bit-level : exposant 0xFF, mantisse 0
			 */
			static nk_float32 infinity() noexcept;

			/**
			 * @brief NaN silencieux (Not-a-Number)
			 * @return Valeur NaN qui ne lève pas d'exception
			 * @note Représentation bit-level : exposant 0xFF, mantisse != 0, bit de silence = 1
			 */
			static nk_float32 quiet_NaN() noexcept;

			// Métadonnées IEEE 754 binary32
			static constexpr nk_int32 digits = 24;		///< Bits de mantisse (23 stockés + 1 implicite)
			static constexpr nk_int32 digits10 = 6;		///< Chiffres décimaux de précision garantie
			static constexpr nk_int32 max_digits10 = 9; ///< Chiffres pour round-trip decimal sans perte

			static constexpr nk_int32 radix = 2;			///< Base de représentation (binaire)
			static constexpr nk_int32 min_exponent = -125;	///< Exposant binaire minimum pour valeurs normalisées
			static constexpr nk_int32 max_exponent = 128;	///< Exposant binaire maximum
			static constexpr nk_int32 min_exponent10 = -37; ///< Exposant décimal minimum approximatif
			static constexpr nk_int32 max_exponent10 = 38;	///< Exposant décimal maximum approximatif
	};

	/**
	 * @brief Spécialisation pour nk_float64 (flottant double précision 64 bits)
	 * @ingroup NumericLimitsTemplates
	 *
	 * @note
	 *   - Format IEEE 754 binary64
	 *   - digits = 53 bits de mantisse (52 explicites + 1 implicite)
	 *   - digits10 = 15 chiffres décimaux de précision garantie
	 *   - max_digits10 = 17 pour round-trip sans perte
	 *
	 * @warning
	 *   Mêmes limitations constexpr que nk_float32 pour infinity()/quiet_NaN().
	 */
	template <> struct NkNumericLimits<nk_float64> {
			static constexpr nk_bool is_specialized = true; ///< Les limites de ce type sont définies.
			static constexpr nk_bool is_signed = true; ///< Le type porte un signe.
			static constexpr nk_bool is_integer = false; ///< Le type n'est pas un entier.
			static constexpr nk_bool is_exact = false; ///< Toutes les valeurs ne sont pas représentables exactement.

			/**
			 * @brief Plus petite valeur normalisée positive : ~2,225074e-308 (2^-1022). Ce n'est PAS la plus négative.
			 * @return NKENTSEU_FLOAT64_MIN.
			 */
			static constexpr nk_float64 min() noexcept {
				return NKENTSEU_FLOAT64_MIN;
			}

			/**
			 * @brief Plus grande valeur finie : ~1,797693e+308.
			 * @return NKENTSEU_FLOAT64_MAX.
			 */
			static constexpr nk_float64 max() noexcept {
				return NKENTSEU_FLOAT64_MAX;
			}

			/**
			 * @brief Plus petite valeur finie (la plus négative) : -max().
			 * @return -NKENTSEU_FLOAT64_MAX.
			 */
			static constexpr nk_float64 lowest() noexcept {
				return -NKENTSEU_FLOAT64_MAX;
			}

			/**
			 * @brief Écart entre 1.0 et le double suivant : 2^-52.
			 * @return 2.2204460492503131e-16.
			 */
			static constexpr nk_float64 epsilon() noexcept {
				return 2.2204460492503131e-16; ///< 2^-52
			}

			/**
			 * @brief L'infini positif (non constexpr : construit bit à bit, voir NkLimits.cpp).
			 * @return +infini en nk_float64.
			 */
			static nk_float64 infinity() noexcept;

			/**
			 * @brief Un NaN silencieux (non constexpr : construit bit à bit, voir NkLimits.cpp).
			 * @return Un NaN silencieux en nk_float64.
			 */
			static nk_float64 quiet_NaN() noexcept;

			static constexpr nk_int32 digits = 53; ///< Bits de mantisse, le bit implicite compris.
			static constexpr nk_int32 digits10 = 15; ///< Chiffres décimaux conservés sans perte.
			static constexpr nk_int32 max_digits10 = 17; ///< Chiffres à écrire pour relire la même valeur.

			static constexpr nk_int32 radix = 2;			 ///< Base de représentation (binaire).
			static constexpr nk_int32 min_exponent = -1021;	 ///< Plus petit exposant binaire d'un nombre normalisé.
			static constexpr nk_int32 max_exponent = 1024;	 ///< Plus grand exposant binaire d'un nombre fini.
			static constexpr nk_int32 min_exponent10 = -307; ///< Plus petit exposant décimal normalisé.
			static constexpr nk_int32 max_exponent10 = 308;	 ///< Plus grand exposant décimal fini.
	};

	/** @} */ // End of NumericLimitsTemplates

} // namespace nkentseu

#endif // NKENTSEU_CORE_NKLIMITS_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================