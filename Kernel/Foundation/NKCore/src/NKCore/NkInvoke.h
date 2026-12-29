// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkInvoke.h
// =============================================================================
// Description :
//   Implémentation portable de std::invoke avec détection compile-time.
//
// Caractéristiques :
//  - Fonction NkInvoke() inspirée de std::invoke (C++17) pour appel uniforme
//  - Support des fonctions libres, pointeurs de fonction, lambdas, functors
//  - Support des pointeurs de membre (fonctions et données) avec résolution d'objet
//  - Helper detail::NkInvokeObject() pour normalisation référence/pointeur
//  - Alias NkInvokeResult_t pour déduction du type de retour
//  - Trait NkIsInvocable<F, Args...> pour vérification compile-time
//  - Variable template NkIsInvocable_v pour syntaxe concise C++17+
//  - Intégration avec NkTraits.h pour NkEnableIf_t, NkForward, etc.
//
// Intégration :
//  - Utilise NKCore/NkTraits.h pour les utilitaires de métaprogrammation
//  - Utilise <type_traits> pour std::is_member_function_pointer_v, etc.
//  - Compatible C++14+ avec support constexpr et noexcept propagation
//  - Header-only : aucune implémentation .cpp requise
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkInvoke.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkInvoke : appeler n'importe quel appelable (fonction, membre, foncteur) de la même façon, comme
 *        std::invoke, sans la bibliothèque standard.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/invoquer.cpp (les fragments de a_compiler/NkInvoke.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkInvoke.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKINVOKE_H_INCLUDED
#define NKENTSEU_CORE_NKINVOKE_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des modules de traits et des en-têtes standards.

#include "NkTraits.h"

// -------------------------------------------------------------------------
// SECTION 2 : ESPACE DE NOMS PRINCIPAL
// -------------------------------------------------------------------------
// Déclaration de l'espace de noms principal nkentseu.

namespace nkentseu {

	// ====================================================================
	// SECTION 3 : NAMESPACE DETAIL - HELPERS INTERNES
	// ====================================================================
	// Fonctions utilitaires non destinées à un usage direct par l'utilisateur.

	/**
	 * @defgroup InvokeDetailHelpers Helpers Internes pour NkInvoke
	 * @brief Fonctions de support pour la résolution d'objets dans NkInvoke
	 * @ingroup InvokeUtilities
	 * @internal
	 *
	 * Ces fonctions normalisent l'accès à un objet qu'il soit passé
	 * par référence ou par pointeur, facilitant l'implémentation des
	 * surcharges de NkInvoke pour les pointeurs de membre.
	 *
	 * @note
	 *   - Ne pas utiliser directement : API interne sujette à changement
	 *   - Toutes les fonctions sont constexpr et noexcept pour optimisation
	 *   - La surcharge const préserve la constance de l'objet d'origine
	 */
	/** @{ */

	namespace detail {

		/**
		 * @brief Retourne la référence vers un objet passé par référence
		 * @tparam T Type de l'objet (déduit automatiquement)
		 * @param object Référence vers l'objet à retourner
		 * @return Référence vers l'objet (identité)
		 * @ingroup InvokeDetailHelpers
		 */
		template <typename T> constexpr T &NkInvokeObject(T &object) noexcept {
			return object;
		}

		/**
		 * @brief Déréférence un pointeur vers un objet non-const
		 * @tparam T Type pointé (déduit automatiquement)
		 * @param object Pointeur vers l'objet à déréférencer
		 * @return Référence non-const vers l'objet pointé
		 * @warning Comportement indéfini si object est nullptr
		 * @ingroup InvokeDetailHelpers
		 */
		template <typename T> constexpr T &NkInvokeObject(T *object) noexcept {
			return *object;
		}

		/**
		 * @brief Déréférence un pointeur vers un objet const
		 * @tparam T Type pointé (déduit automatiquement)
		 * @param object Pointeur const vers l'objet à déréférencer
		 * @return Référence const vers l'objet pointé
		 * @warning Comportement indéfini si object est nullptr
		 * @ingroup InvokeDetailHelpers
		 */
		template <typename T> constexpr const T &NkInvokeObject(const T *object) noexcept {
			return *object;
		}

	} // namespace detail

	/** @} */ // End of InvokeDetailHelpers

	// ====================================================================
	// SECTION 4 : FONCTION NKINVOKE - SURCHARGES PRINCIPALES
	// ====================================================================
	// Implémentation de l'appel uniforme pour différents types d'invocables.

	/**
	 * @defgroup NkInvokeFunction Fonction d'Invocation Uniforme
	 * @brief Surcharge de NkInvoke pour différents types d'appelables
	 * @ingroup InvokeUtilities
	 *
	 * NkInvoke fournit une interface unique pour appeler :
	 *   - Fonctions libres, pointeurs de fonction, lambdas, functors
	 *   - Pointeurs de membre fonction avec objet ou pointeur d'objet
	 *   - Pointeurs de membre données avec objet ou pointeur d'objet
	 *
	 * @note
	 *   - Inspiré de std::invoke (C++17) mais portable C++14+
	 *   - Utilise SFINAE via NkEnableIf_t pour sélectionner la bonne surcharge
	 *   - Propagation noexcept : l'appel est noexcept si l'appel sous-jacent l'est
	 *   - Perfect forwarding via NkForward pour préserver les catégories de valeur
	 *
	 * @warning
	 *   Pour les pointeurs de membre, l'objet doit être valide (non-null).
	 *   Aucun check runtime n'est effectué : comportement indéfini sinon.
	 *
	 * @example
	 * @code
	 * // Appel de fonction libre
	 * int Add(int a, int b) { return a + b; }
	 * auto result = nkentseu::NkInvoke(Add, 3, 4);  // result == 7
	 *
	 * // Appel de lambda avec capture
	 * auto lambda = [factor = 2](int x) { return x * factor; };
	 * auto doubled = nkentseu::NkInvoke(lambda, 5);  // doubled == 10
	 *
	 * // Appel de méthode membre via pointeur d'objet
	 * class Calculator {
	 * public:
	 *     int Multiply(int x, int y) { return x * y; }
	 * };
	 * Calculator calc;
	 * auto product = nkentseu::NkInvoke(&Calculator::Multiply, &calc, 6, 7);
	 * // product == 42
	 *
	 * // Accès à un membre de données via référence
	 * struct Point { int x = 10, y = 20; };
	 * Point p;
	 * auto& xRef = nkentseu::NkInvoke(&Point::x, p);  // xRef == p.x
	 * xRef = 100;  // Modifie p.x
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Appel d'un callable non-membre (fonction, lambda, functor)
	 * @tparam F Type du callable (déduit)
	 * @tparam Args Types des arguments (variadiques, déduits)
	 * @param function Callable à invoquer
	 * @param args Arguments à forwarder au callable
	 * @return Résultat de l'appel, forwardé avec decltype(auto)
	 * @note
	 *   - Activé uniquement si F n'est PAS un pointeur de membre (fonction ou objet)
	 *   - noexcept conditionnel : propagé depuis l'appel sous-jacent
	 *   - Utilise NkForward pour perfect forwarding des arguments
	 * @ingroup NkInvokeFunction
	 */
	template <typename F, typename... Args,
			  typename traits::NkEnableIf_t<!traits::NkIsMemberFunctionPointer_v<traits::NkRemoveReference_t<F>> &&
												!traits::NkIsMemberObjectPointer_v<traits::NkRemoveReference_t<F>>,
											int> = 0>
	constexpr auto
	NkInvoke(F &&function,
			 Args &&...args) noexcept(noexcept(traits::NkForward<F>(function)(traits::NkForward<Args>(args)...)))
		-> decltype(traits::NkForward<F>(function)(traits::NkForward<Args>(args)...)) {
		return traits::NkForward<F>(function)(traits::NkForward<Args>(args)...);
	}

	/**
	 * @brief Appel d'un pointeur de membre fonction avec objet cible
	 * @tparam MemFn Type du pointeur de membre fonction (déduit)
	 * @tparam Obj Type de l'objet cible (référence ou pointeur, déduit)
	 * @tparam Args Types des arguments de la méthode (variadiques, déduits)
	 * @param memberFunction Pointeur de membre fonction à invoquer
	 * @param object Objet ou pointeur vers l'objet sur lequel appeler
	 * @param args Arguments à forwarder à la méthode membre
	 * @return Résultat de l'appel de la méthode, forwardé avec decltype(auto)
	 * @note
	 *   - Activé uniquement si MemFn EST un pointeur de membre fonction
	 *   - Utilise detail::NkInvokeObject pour normaliser objet/pointeur
	 *   - noexcept conditionnel : propagé depuis l'appel de méthode sous-jacent
	 * @ingroup NkInvokeFunction
	 */
	template <
		typename MemFn, typename Obj, typename... Args,
		typename traits::NkEnableIf_t<traits::NkIsMemberFunctionPointer_v<traits::NkRemoveReference_t<MemFn>>, int> = 0>
	constexpr auto NkInvoke(MemFn &&memberFunction, Obj &&object,
							Args &&...args) noexcept(noexcept((detail::NkInvokeObject(traits::NkForward<Obj>(object)).*
															   memberFunction)(traits::NkForward<Args>(args)...)))
		-> decltype((detail::NkInvokeObject(traits::NkForward<Obj>(object)).*
					 memberFunction)(traits::NkForward<Args>(args)...)) {
		return (detail::NkInvokeObject(traits::NkForward<Obj>(object)).*
				memberFunction)(traits::NkForward<Args>(args)...);
	}

	/**
	 * @brief Accès à un pointeur de membre objet (donnée) avec objet cible
	 * @tparam MemObj Type du pointeur de membre objet (déduit)
	 * @tparam Obj Type de l'objet cible (référence ou pointeur, déduit)
	 * @param memberObject Pointeur de membre objet à accéder
	 * @param object Objet ou pointeur vers l'objet contenant le membre
	 * @return Référence vers le membre de données accédé
	 * @note
	 *   - Activé uniquement si MemObj EST un pointeur de membre objet (donnée)
	 *   - Retourne une référence : permet lecture et modification du membre
	 *   - noexcept garanti : l'accès à un membre ne peut pas lever d'exception
	 * @ingroup NkInvokeFunction
	 */
	template <
		typename MemObj, typename Obj,
		typename traits::NkEnableIf_t<traits::NkIsMemberObjectPointer_v<traits::NkRemoveReference_t<MemObj>>, int> = 0>
	constexpr auto
	NkInvoke(MemObj &&memberObject,
			 Obj &&object) noexcept(noexcept(detail::NkInvokeObject(traits::NkForward<Obj>(object)).*memberObject))
		-> decltype(detail::NkInvokeObject(traits::NkForward<Obj>(object)).*memberObject) {
		return detail::NkInvokeObject(traits::NkForward<Obj>(object)).*memberObject;
	}

	/** @} */ // End of NkInvokeFunction

	// ====================================================================
	// SECTION 5 : ALIAS ET TRAITS ASSOCIÉS
	// ====================================================================
	// Utilitaires pour déduction de type et vérification compile-time.

	/**
	 * @defgroup InvokeTraits Traits et Alias pour NkInvoke
	 * @brief Utilitaires de métaprogrammation associés à NkInvoke
	 * @ingroup InvokeUtilities
	 *
	 * Ces composants facilitent l'écriture de code générique utilisant NkInvoke :
	 *   - NkInvokeResult_t : déduit le type de retour d'un appel NkInvoke
	 *   - NkIsInvocable : vérifie compile-time si un appel est valide
	 *   - NkIsInvocable_v : variable template pour syntaxe concise (C++17+)
	 *
	 * @note
	 *   - Basé sur le pattern SFINAE avec fonctions Test() surchargées
	 *   - Utilise traits::NkDeclval pour simulation d'instances sans construction
	 *   - Compatible avec les expressions noexcept et decltype(auto)
	 *
	 * @example
	 * @code
	 * // Déduction du type de retour d'un appel
	 * template <typename F, typename... Args>
	 * void Wrapper(F&& f, Args&&... args) {
	 *     using Result = nkentseu::NkInvokeResult_t<F, Args...>;
	 *     Result r = nkentseu::NkInvoke(f, args...);
	 *     // ... utilisation de r ...
	 * }
	 *
	 * // Vérification compile-time avant appel
	 * template <typename F, typename... Args>
	 * constexpr bool CanCall = nkentseu::NkIsInvocable_v<F, Args...>;
	 *
	 * static_assert(CanCall<decltype(&MyClass::Method), MyClass*, int>,
	 *               "Method signature mismatch");
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Alias pour le type de retour de NkInvoke<F, Args...>
	 * @tparam F Type du callable
	 * @tparam Args Types des arguments
	 * @ingroup InvokeTraits
	 *
	 * @note
	 *   - Utilise decltype + NkInvoke + traits::NkDeclval pour déduction sans évaluation
	 *   - Résultat : type exact retourné par l'appel (avec références, cv-qualifiers)
	 *   - Utile dans les templates pour déclarer des variables ou return type
	 */
	template <typename F, typename... Args>
	using NkInvokeResult_t = decltype(NkInvoke(traits::NkDeclval<F>(), traits::NkDeclval<Args>()...));

	/**
	 * @brief Trait compile-time pour vérifier si F est invocable avec Args...
	 * @tparam F Type du callable à tester
	 * @tparam Args Types des arguments à tester
	 * @ingroup InvokeTraits
	 *
	 * Ce trait utilise SFINAE pour détecter si l'expression
	 * NkInvoke(declval<F>(), declval<Args>()...) est bien formée.
	 *
	 * @note
	 *   - value = true si l'appel est valide, false sinon
	 *   - Ne vérifie PAS les exceptions : uniquement la validité syntaxique
	 *   - Utilise le pattern classique Test(int) / Test(...) pour SFINAE
	 *
	 * @warning
	 *   Ce trait peut échouer à compiler si F ou Args contiennent des types
	 *   incomplets. Assurez-vous que tous les types sont complets au point d'usage.
	 */
	template <typename F, typename... Args> class NkIsInvocable {
		private:
			// Surcharge sélectionnée si NkInvoke<F, Args...> est bien formé
			// F et Args sont repassés en paramètres du modèle de fonction : sans cela l'expression ne dépend d'aucun
			// paramètre de la fonction et son échec serait une erreur dure au lieu d'écarter la surcharge.
			template <typename G, typename... A>
			static auto Test(int)
				-> decltype(NkInvoke(traits::NkDeclval<G>(), traits::NkDeclval<A>()...), traits::NkTrueType{});

			// Fallback sélectionné si la surcharge principale est SFINAE-out
			template <typename G, typename... A> static auto Test(...) -> traits::NkFalseType;

		public:
			/** @brief true si F est invocable avec Args..., false sinon */
			static constexpr nk_bool value = decltype(Test<F, Args...>(0))::value;
	};

	/**
	 * @brief Variable template pour NkIsInvocable (syntaxe concise C++17+)
	 * @tparam F Type du callable
	 * @tparam Args Types des arguments
	 * @ingroup InvokeTraits
	 *
	 * @note
	 *   - Équivalent à NkIsInvocable<F, Args...>::value
	 *   - Nécessite C++17 pour les variable templates
	 *   - Pour C++14, utiliser NkIsInvocable<F, Args...>::value directement
	 *
	 * @example
	 * @code
	 * // C++17+ : syntaxe concise
	 * if constexpr (nkentseu::NkIsInvocable_v<F, int, std::string>) {
	 *     // F peut être appelé avec (int, std::string)
	 * }
	 *
	 * // C++14 : syntaxe classique
	 * typedef nkentseu::NkIsInvocable<F, int, std::string> Trait;
	 * if (Trait::value) { /\* ... *\/ }
	 * @endcode
	 */
	template <typename F, typename... Args> inline constexpr nk_bool NkIsInvocable_v = NkIsInvocable<F, Args...>::value;

	/** @} */ // End of InvokeTraits

} // namespace nkentseu

#endif // NKENTSEU_CORE_NKINVOKE_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================