// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAssertHandler.h
// =============================================================================
// Description :
//   Gestionnaire global d'assertions avec callback personnalisable.
//
// Caractéristiques :
//  - Classe statique NkAssertHandler pour gestion centralisée des assertions
//  - Callback configurables via NkAssertCallback (fonction pointeur)
//  - Callback par défaut avec comportement debug/release adaptatif
//  - Méthode HandleAssertion() pour invocation uniforme depuis les macros
//  - Export NKENTSEU_CORE_API pour compatibilité DLL/shared libraries
//  - Thread-safe : accès au callback protégé (à implémenter dans le .cpp)
//
// Intégration :
//  - Utilise NKCore/Assert/NkAssertion.h pour NkAssertionInfo et NkAssertAction
//  - Utilise NKCore/NkCoreExport.h pour macro d'export NKENTSEU_CORE_API
//  - Utilise NKCore/NkTypes.h pour types fondamentaux portables
//  - Conçu pour être appelé par les macros NK_ASSERT() du framework
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkAssertHandler.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le gestionnaire global des assertions échouées, avec un rappel que l'application peut remplacer.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/assertions.cpp (les fragments de
 * a_compiler/NkAssertHandler.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkAssertHandler.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKASSERTHANDLER_H_INCLUDED
#define NKENTSEU_CORE_NKASSERTHANDLER_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des modules requis pour les types et l'export.

#include "NkAssertion.h"
#include "NKCore/NkCoreExport.h"
#include "NKCore/NkTypes.h"

// -------------------------------------------------------------------------
// SECTION 2 : ESPACE DE NOMS PRINCIPAL
// -------------------------------------------------------------------------
// Déclaration de l'espace de noms principal nkentseu.

namespace nkentseu {

	// ====================================================================
	// SECTION 3 : TYPE DE CALLBACK POUR ASSERTIONS
	// ====================================================================
	// Définition du type de fonction pour handlers personnalisés.

	/**
	 * @defgroup AssertHandlerTypes Types pour Gestion d'Assertions
	 * @brief Types et callbacks pour système d'assertions extensible
	 * @ingroup AssertUtilities
	 *
	 * Ces types permettent de personnaliser le comportement du système
	 * d'assertions sans modifier le code des macros NK_ASSERT().
	 *
	 * @note
	 *   - NkAssertCallback : signature standard pour tout handler personnalisé
	 *   - Le callback reçoit une référence const à NkAssertionInfo (lecture seule)
	 *   - Le retour NkAssertAction contrôle le flux post-échec
	 *
	 * @example
	 * @code
	 * // Handler personnalisé avec logging vers fichier
	 * nkentseu::NkAssertAction FileLoggerCallback(const nkentseu::NkAssertionInfo& info) {
	 *     FILE* log = fopen("assertions.log", "a");
	 *     if (log) {
	 *         fprintf(log, "[%s:%d] %s failed: %s\n",
	 *             info.file, info.line, info.function, info.expression);
	 *         fclose(log);
	 *     }
	 *     // Retourner l'action par défaut pour le reste du traitement
	 *     return nkentseu::NkAssertHandler::DefaultCallback(info);
	 * }
	 *
	 * // Enregistrement du handler au démarrage de l'application
	 * void InitializeApp() {
	 *     nkentseu::NkAssertHandler::SetCallback(FileLoggerCallback);
	 * }
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Signature de fonction pour callback de gestion d'assertions
	 * @typedef NkAssertCallback
	 * @param info Référence const vers les informations de l'assertion échouée
	 * @return Action à entreprendre suite à l'échec
	 * @ingroup AssertHandlerTypes
	 *
	 * Ce type de fonction définit le contrat pour tout handler d'assertion
	 * personnalisé. Le callback est invoqué chaque fois qu'une assertion
	 * échoue, permettant une réaction contextuelle et configurable.
	 *
	 * @note
	 *   - Le paramètre info est en lecture seule : ne pas modifier son contenu
	 *   - Le callback peut être appelé depuis n'importe quel thread : doit être thread-safe
	 *   - En mode release, le callback par défaut peut appeler std::abort() : éviter les ressources non-libérées
	 *
	 * @warning
	 *   Le callback ne doit pas lever d'exceptions : cela pourrait corrompre
	 *   l'état du programme lors d'un échec d'assertion déjà critique.
	 */
	using NkAssertCallback = NkAssertAction (*)(const NkAssertionInfo &);

	/** @} */ // End of AssertHandlerTypes

	// ====================================================================
	// SECTION 4 : CLASSE NKASSERTHANDLER (GESTIONNAIRE GLOBAL)
	// ====================================================================
	// Interface statique pour configuration et invocation du handler.

	/**
	 * @defgroup AssertHandlerClass Gestionnaire Global d'Assertions
	 * @brief Classe statique pour configuration centralisée du système d'assertions
	 * @ingroup AssertUtilities
	 *
	 * NkAssertHandler fournit un point d'entrée unique pour :
	 *   - Configurer le callback de gestion d'assertions
	 *   - Accéder au callback courant pour inspection ou chaînage
	 *   - Invoquer le handler via HandleAssertion() depuis les macros
	 *   - Fournir un comportement par défaut adaptatif (debug/release)
	 *
	 * @note
	 *   - Toutes les méthodes sont statiques : pas d'instanciation requise
	 *   - NKENTSEU_CORE_API : export pour compatibilité avec builds DLL/shared
	 *   - Thread-safety : l'implémentation doit protéger l'accès au callback global
	 *
	 * @example
	 * @code
	 * // Configuration au démarrage
	 * void SetupAssertions() {
	 *     #if defined(NKENTSEU_DEBUG)
	 *         // En debug : handler avec breakpoint debugger
	 *         nkentseu::NkAssertHandler::SetCallback(DebugBreakCallback);
	 *     #else
	 *         // En release : handler avec logging et abort contrôlé
	 *         nkentseu::NkAssertHandler::SetCallback(ReleaseCallback);
	 *     #endif
	 * }
	 *
	 * // Invocation depuis une macro d'assertion
	 * #define NK_ASSERT(expr, msg) \
	 * do { \
	 *     if (!(expr)) { \
	 *         nkentseu::NkAssertionInfo info{#expr, msg, __FILE__, __LINE__, __func__}; \
	 *         nkentseu::NkAssertHandler::HandleAssertion(info); \
	 *     } \
	 * } while(0)
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Gestionnaire global d'assertions avec callback configurable
	 * @class NkAssertHandler
	 * @ingroup AssertHandlerClass
	 *
	 * Cette classe encapsule la logique de dispatch des assertions échouées
	 * vers un callback configurables, avec fallback vers un comportement
	 * par défaut sécurisé.
	 *
	 * @note
	 *   - Design singleton statique : une seule instance globale implicite
	 *   - Le callback est stocké dans une variable statique protégée
	 *   - Les méthodes publiques sont thread-safe (à garantir dans l'implémentation)
	 *
	 * @warning
	 *   Modifier le callback depuis un handler d'assertion peut causer
	 *   des comportements inattendus. Préférer la configuration au démarrage.
	 */
	class NKENTSEU_CORE_API NkAssertHandler {
		public:
			// --------------------------------------------------------
			// Méthodes de configuration du callback
			// --------------------------------------------------------

			/**
			 * @brief Récupère le callback actuellement enregistré
			 * @return Pointeur vers la fonction callback courante
			 * @note Retourne DefaultCallback si aucun callback custom n'a été défini
			 * @ingroup AssertHandlerClass
			 *
			 * @example
			 * @code
			 * // Vérifier le handler actuel avant modification
			 * auto current = nkentseu::NkAssertHandler::GetCallback();
			 * if (current != nkentseu::NkAssertHandler::DefaultCallback) {
			 *     Logger::Warning("Custom assert handler already installed");
			 * }
			 * @endcode
			 */
			static NkAssertCallback GetCallback();

			/**
			 * @brief Définit un callback personnalisé pour gestion d'assertions
			 * @param callback Pointeur vers la fonction handler à installer
			 * @note Passer nullptr pour restaurer le callback par défaut
			 * @ingroup AssertHandlerClass
			 *
			 * @warning
			 *   Cette méthode n'est pas thread-safe par défaut : appeler depuis
			 *   un contexte single-threadé (ex: initialisation) ou protéger
			 *   l'appel avec un mutex si appelé depuis plusieurs threads.
			 *
			 * @example
			 * @code
			 * // Installation d'un handler avec chaînage
			 * nkentseu::NkAssertAction ChainedCallback(const nkentseu::NkAssertionInfo& info) {
			 *     // Logging personnalisé
			 *     CustomLogger::LogAssertion(info);
			 *
			 *     // Chaînage vers le handler précédent
			 *     auto prev = nkentseu::NkAssertHandler::GetCallback();
			 *     if (prev && prev != ChainedCallback) {
			 *         return prev(info);
			 *     }
			 *     return nkentseu::NkAssertAction::NK_AssertAction_Abort;
			 * }
			 *
			 * nkentseu::NkAssertHandler::SetCallback(ChainedCallback);
			 * @endcode
			 */
			static void SetCallback(NkAssertCallback callback);

			// --------------------------------------------------------
			// Callback par défaut et invocation
			// --------------------------------------------------------

			/**
			 * @brief Callback par défaut avec comportement adaptatif debug/release
			 * @param info Référence const vers les informations de l'assertion
			 * @return Action recommandée selon le mode de build
			 * @ingroup AssertHandlerClass
			 *
			 * Ce callback implémente la politique par défaut du framework :
			 *   - Mode DEBUG : NK_AssertAction_Break (breakpoint debugger) pour inspection
			 *   - Mode RELEASE : NK_AssertAction_Abort (std::abort) pour sécurité
			 *
			 * @note
			 *   - Ce callback est thread-safe et sans état interne
			 *   - Il peut être appelé directement ou via HandleAssertion()
			 *   - Le comportement exact peut varier selon la plateforme
			 *
			 * @example
			 * @code
			 * // Utilisation directe pour test du comportement par défaut
			 * nkentseu::NkAssertionInfo testInfo{
			 *     "test_expr", "test message", "test.cpp", 42, "test_func"
			 * };
			 * auto action = nkentseu::NkAssertHandler::DefaultCallback(testInfo);
			 * // En debug : action == NkAssertAction::NK_AssertAction_Break
			 * // En release : action == NK_AssertAction_Abort
			 * @endcode
			 */
			static NkAssertAction DefaultCallback(const NkAssertionInfo &info);

			/**
			 * @brief Point d'entrée principal pour gestion d'une assertion échouée
			 * @param info Référence const vers les informations de l'assertion
			 * @return Action résultante après traitement par le callback
			 * @ingroup AssertHandlerClass
			 *
			 * Cette méthode est le point d'invocation depuis les macros
			 * d'assertion. Elle délègue au callback enregistré ou au default
			 * si aucun callback custom n'est défini.
			 *
			 * @note
			 *   - Thread-safe : protège l'accès au callback global
			 *   - Gère le cas nullptr pour callback (fallback vers DefaultCallback)
			 *   - Retourne l'action pour que l'appelant puisse l'exécuter
			 *
			 * @example d'usage dans une macro NK_ASSERT :
			 * @code
			 * #define NK_ASSERT(expr, msg) \
			 * do { \
			 *     if (!(expr)) { \
			 *         nkentseu::NkAssertionInfo info{#expr, msg, __FILE__, __LINE__, __func__}; \
			 *         nkentseu::NkAssertAction action = \
			 *             nkentseu::NkAssertHandler::HandleAssertion(info); \
			 *         switch (action) { \
			 *             case nkentseu::NkAssertAction::NK_AssertAction_Break: NKENTSEU_DEBUGBREAK(); break; \
			 *             case nkentseu::NkAssertAction::NK_AssertAction_Abort: std::abort(); break; \
			 *             case nkentseu::NkAssertAction::NK_AssertAction_Continue: \
			 *             case nkentseu::NkAssertAction::NK_AssertAction_Ignore: \
			 *             case nkentseu::NkAssertAction::NK_AssertAction_Ignore_All: break; \
			 *         } \
			 *     } \
			 * } while(0)
			 * @endcode
			 */
			static NkAssertAction HandleAssertion(const NkAssertionInfo &info);

			// --------------------------------------------------------
			// Section privée : implémentation interne
			// --------------------------------------------------------
		private:
			/**
			 * @brief Variable statique stockant le callback courant
			 * @note Initialisée à nullptr : signifie "utiliser DefaultCallback"
			 * @internal
			 */
			static NkAssertCallback s_callback;
	};

	/** @} */ // End of AssertHandlerClass

} // namespace nkentseu

#endif // NKENTSEU_CORE_NKASSERTHANDLER_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================