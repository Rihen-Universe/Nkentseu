/**
 * @file NkFunctional.h
 * @brief La fonction de hachage des clés des conteneurs non triés.
 * @description Fournit des foncteurs utilitaires pour le framework Nkentseu, similaires à STL::functional.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONTAINERS_NKFUNCTIONAL_H__
#define __NKENTSEU_NKCONTAINERS_NKFUNCTIONAL_H__

#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	/**
	 * @class NkHash
	 * @brief Fonction de hachage pour les clés dans les conteneurs non triés, similaire à STL::hash.
	 * @tparam T Type de la clé.
	 * @tparam Enable Paramètre réservé aux spécialisations conditionnelles.
	 * @note Les utilisateurs doivent spécialiser cette classe pour leurs types personnalisés.
	 */
	template <typename T, typename Enable = void> struct NkHash {
			/**
			 * @fn operator()
			 * @brief Refusé à la compilation : NkHash doit être spécialisé pour T (static_assert)
			 * @param key La clé (jamais lue : ce gabarit ne compile pas sans spécialisation).
			 * @return Rien d'utilisable : l'instanciation échoue par static_assert.
			 */
			constexpr usize operator()([[maybe_unused]] const T &key) const noexcept {
				// sizeof(T) == 0 est toujours faux pour un type complet, mais dépend
				// de T : Clang n'évalue donc l'assertion qu'à l'instanciation.
				static_assert(sizeof(T) == 0, "NkHash must be specialized for type T");
				return 0;
			}
	};

	/**
	 * @brief Spécialisation générique de NkHash pour TOUS les types entiers natifs.
	 * @note Couvre int/uint 8/16/32/64 sur tous les modèles de données sans trou de
	 *       portabilité (LLP64 Windows, LP64 Linux/Android/macOS/HarmonyOS, ILP32 Web).
	 *       Indispensable car `nkentseu::uint64` vaut `unsigned long long` partout, alors
	 *       que `uint64_t` vaut `unsigned long` en LP64 : des spécialisations par type fixe
	 *       (uint64_t) laissaient `NkHash<unsigned long long>` non défini sur Android/Linux/
	 *       Harmony. Le mélange dépend de la largeur via `sizeof`. `bool` est exclu.
	 * @tparam T Le type entier.
	 */
	template <typename T>
	struct NkHash<T, traits::NkEnableIf_t<traits::NkIsIntegral_v<T> && !traits::NkIsSame_v<T, bool>>> {
			/** @brief Hache un entier en repliant ses bits @param key La clé @return Le hachage */
			constexpr usize operator()(const T &key) const noexcept {
				if constexpr (sizeof(T) <= 4) {
					const uint32_t k = static_cast<uint32_t>(key);
					return static_cast<usize>(k ^ (k >> 16));
				} else {
					const uint64_t k = static_cast<uint64_t>(key);
					return static_cast<usize>(k ^ (k >> 32));
				}
			}
	};

	/**
	 * @brief Spécialisation de NkHash pour float32.
	 */
	template <> struct NkHash<float32> {
			/**
			 * @brief Hache le motif binaire d'un float32
			 * @param key La clé
			 * @return Le hachage (valeurs fixes pour NaN, zéro et infinis)
			 */
			constexpr usize operator()(const float32 &key) const noexcept {
				// Handle NaN and infinities
				if (key != key)
					return 0; // NaN
				if (key == key * 0.0f)
					return key < 0.0f ? 1 : 2; // ±0, ±infinity

				union {
						float32 f;
						uint32_t i;
				} u = {key};

				return NkHash<uint32_t>{}(u.i);
			}
	};

	/**
	 * @brief Spécialisation de NkHash pour float64.
	 */
	template <> struct NkHash<float64> {
			/**
			 * @brief Hache le motif binaire d'un float64
			 * @param key La clé
			 * @return Le hachage (valeurs fixes pour NaN, zéro et infinis)
			 */
			constexpr usize operator()(const float64 &key) const noexcept {
				// Handle NaN and infinities
				if (key != key)
					return 0; // NaN
				if (key == key * 0.0)
					return key < 0.0 ? 1 : 2; // ±0, ±infinity

				union {
						float64 f;
						uint64_t i;
				} u = {key};

				return NkHash<uint64_t>{}(u.i);
			}
	};

	/**
	 * @brief Spécialisation de NkHash pour NkString.
	 * @note Utilise l'algorithme FNV-1a pour un hachage rapide et bien distribué.
	 */
	template <> struct NkHash<NkString> {
			/** @brief Hache le texte d'une chaîne (FNV-1a) @param key La chaîne @return Le hachage */
			usize operator()(const NkString &key) const noexcept {
				constexpr usize fnvPrime = sizeof(usize) == 8 ? 1099511628211ULL : 16777619U;
				constexpr usize fnvOffset = sizeof(usize) == 8 ? 1465739525896755127ULL : 2166136261U;

				usize hash = fnvOffset;
				const char *data = key.Data();
				for (usize i = 0; i < key.Length(); ++i) {
					hash ^= static_cast<usize>(data[i]);
					hash *= fnvPrime;
				}
				return hash;
			}
	};

	/**
	 * @class NkEqual
	 * @brief Prédicat d'égalité pour comparer les clés, similaire à STL::equal_to.
	 * @tparam T Type de la clé.
	 */
	template <typename T> struct NkEqual {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs == @p rhs
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs == rhs.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs == rhs;
			}
	};

	/**
	 * @class NkLess
	 * @brief Comparateur pour un ordre croissant, similaire à STL::less.
	 * @tparam T Type de la clé.
	 */
	template <typename T> struct NkLess {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs < @p rhs
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs < rhs.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs < rhs;
			}
	};

	/**
	 * @class NkGreater
	 * @brief Comparateur pour un ordre décroissant, similaire à STL::greater.
	 * @tparam T Type de la clé.
	 */
	template <typename T> struct NkGreater {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs > @p rhs
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs > rhs.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs > rhs;
			}
	};

	/**
	 * @class NkLessEqual
	 * @brief Comparateur pour un ordre inférieur ou égal, similaire à STL::less_equal.
	 * @tparam T Type de la clé.
	 */
	template <typename T> struct NkLessEqual {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs <= @p rhs
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs <= rhs.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs <= rhs;
			}
	};

	/**
	 * @class NkGreaterEqual
	 * @brief Comparateur pour un ordre supérieur ou égal, similaire à STL::greater_equal.
	 * @tparam T Type de la clé.
	 */
	template <typename T> struct NkGreaterEqual {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs >= @p rhs
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs >= rhs.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs >= rhs;
			}
	};

	/**
	 * @class NkLogicalAnd
	 * @brief Opérateur logique ET, similaire à STL::logical_and.
	 * @tparam T Type des opérandes.
	 */
	template <typename T> struct NkLogicalAnd {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs et @p rhs sont vrais (&&)
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs && rhs ; pas de court-circuit : les deux opérandes sont déjà évalués à l'appel.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs && rhs;
			}
	};

	/**
	 * @class NkLogicalOr
	 * @brief Opérateur logique OU, similaire à STL::logical_or.
	 * @tparam T Type des opérandes.
	 */
	template <typename T> struct NkLogicalOr {
			/**
			 * @fn operator()
			 * @brief Vrai si @p lhs ou @p rhs est vrai (||)
			 * @param lhs L'opérande de gauche.
			 * @param rhs L'opérande de droite.
			 * @return lhs || rhs ; pas de court-circuit : les deux opérandes sont déjà évalués à l'appel.
			 */
			constexpr bool operator()(const T &lhs, const T &rhs) const noexcept {
				return lhs || rhs;
			}
	};

	/**
	 * @class NkLogicalNot
	 * @brief Opérateur logique NON, similaire à STL::logical_not.
	 * @tparam T Type de l'opérande.
	 */
	template <typename T> struct NkLogicalNot {
			/**
			 * @fn operator()
			 * @brief Négation logique de @p value (!)
			 * @param value La valeur à nier.
			 * @return !value.
			 */
			constexpr bool operator()(const T &value) const noexcept {
				return !value;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCONTAINERS_NKFUNCTIONAL_H__
