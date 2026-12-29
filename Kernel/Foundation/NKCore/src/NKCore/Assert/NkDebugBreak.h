// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkDebugBreak.h
// =============================================================================
// Description :
//   Macro portable pour point d'arrêt débogueur multi-plateforme.
//
// Caractéristiques :
//  - Macro NKENTSEU_DEBUGBREAK() pour interruption contrôlée du débogueur
//  - Détection automatique du compilateur (MSVC, GCC, Clang) et architecture
//  - Implémentations spécifiques : __debugbreak(), int $0x03, __builtin_trap(), SIGTRAP
//  - Macro conditionnelle NKENTSEU_DEBUGBREAK_IF() active uniquement en mode debug
//  - Alias NKENTSEU_DEBUG_BREAK() pour compatibilité avec l'ancienne nomenclature
//  - Zéro overhead en production : macros expansées en ((void)0) quand NDEBUG défini
//
// Intégration :
//  - Utilise NKPlatform/NkPlatformDetect.h pour détection de l'OS cible
//  - Utilise NKPlatform/NkCompilerDetect.h pour détection du compilateur
//  - Utilise NKPlatform/NkArchDetect.h (indirectement) pour détection CPU
//  - Header-only : aucune implémentation .cpp requise
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkDebugBreak.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Un point d'arrêt pour le débogueur, le même sur toutes les plateformes.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/point_arret.cpp (les fragments de a_compiler/NkDebugBreak.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkDebugBreak.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKDEBUGBREAK_H_INCLUDED
#define NKENTSEU_CORE_NKDEBUGBREAK_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des modules de détection de plateforme et compilateur.

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkCompilerDetect.h"
// NkConfig.h définit NKENTSEU_DEBUG, que ce fichier teste plus bas : sans lui NKENTSEU_DEBUGBREAK_IF était vide.
#include "NKCore/NkConfig.h"

// -------------------------------------------------------------------------
// SECTION 2 : MACRO PRINCIPALE NKENTSEU_DEBUGBREAK
// -------------------------------------------------------------------------
// Définition conditionnelle selon le compilateur et l'architecture cible.

/**
 * @defgroup DebugBreakMacros Macros de Point d'Arrêt Débogueur
 * @brief Macro portable pour interruption contrôlée dans le débogueur
 * @ingroup DebugUtilities
 *
 * Ces macros permettent de déclencher un point d'arrêt programme
 * de manière portable sur toutes les plateformes supportées.
 *
 * @note
 *   - En mode release (NDEBUG défini), les macros conditionnelles deviennent no-op
 *   - NKENTSEU_DEBUGBREAK() est toujours actif : utiliser avec précaution en production
 *   - NKENTSEU_DEBUGBREAK_IF() est désactivé en production : sûr pour les checks runtime
 *
 * @warning
 *   L'utilisation de NKENTSEU_DEBUGBREAK() en production peut causer un crash
 *   ou un comportement indéfini selon la plateforme. Préférer NKENTSEU_DEBUGBREAK_IF()
 *   avec une condition dépendant de NKENTSEU_DEBUG pour un usage sécurisé.
 *
 * @example
 * @code
 * void CriticalAssert(bool condition, const char* msg) {
 *     if (!condition) {
 *         // Point d'arrêt inconditionnel (dangereux en production)
 *         // NKENTSEU_DEBUGBREAK();
 *
 *         // Point d'arrêt conditionnel sécurisé (désactivé en release)
 *         NKENTSEU_DEBUGBREAK_IF(true);  // S'arrête seulement en debug
 *
 *         LogError(msg);
 *         AbortGracefully();
 *     }
 * }
 * @endcode
 */
/** @{ */

// ============================================================
// COMPILATEUR MSVC (Windows)
// ============================================================

#if defined(NKENTSEU_COMPILER_MSVC)
/**
 * @brief Point d'arrêt débogueur pour MSVC
 * @def NKENTSEU_DEBUGBREAK
 * @ingroup DebugBreakMacros
 * @note Utilise l'intrinsèque __debugbreak() de MSVC
 */
#define NKENTSEU_DEBUGBREAK() __debugbreak()

// ============================================================
// COMPILATEURS GCC / CLANG (Unix-like, multi-arch)
// ============================================================

#elif defined(NKENTSEU_COMPILER_GCC) || defined(NKENTSEU_COMPILER_CLANG)

// --------------------------------------------------------
// Architecture x86 / x86_64 : instruction INT 3
// --------------------------------------------------------

#if defined(NKENTSEU_ARCH_X86) || defined(NKENTSEU_ARCH_X86_64)
/**
 * @brief Point d'arrêt débogueur pour x86/x86_64 avec GCC/Clang
 * @def NKENTSEU_DEBUGBREAK
 * @ingroup DebugBreakMacros
 * @note Utilise l'instruction assembleur "int $0x03" (software breakpoint)
 */
#define NKENTSEU_DEBUGBREAK() __asm__ volatile("int $0x03")

// --------------------------------------------------------
// Architecture ARM / ARM64 : builtin trap
// --------------------------------------------------------

#elif defined(NKENTSEU_ARCH_ARM) || defined(NKENTSEU_ARCH_ARM64)
/**
 * @brief Point d'arrêt débogueur pour ARM/ARM64 avec GCC/Clang
 * @def NKENTSEU_DEBUGBREAK
 * @ingroup DebugBreakMacros
 * @note Utilise __builtin_trap() qui génère une instruction breakpoint ARM
 */
#define NKENTSEU_DEBUGBREAK() __builtin_trap()

// --------------------------------------------------------
// Autres architectures GCC/Clang : fallback générique
// --------------------------------------------------------

#else
/**
 * @brief Point d'arrêt débogueur fallback pour GCC/Clang
 * @def NKENTSEU_DEBUGBREAK
 * @ingroup DebugBreakMacros
 * @note Utilise __builtin_trap() comme solution portable générique
 */
#define NKENTSEU_DEBUGBREAK() __builtin_trap()
#endif

// ============================================================
// COMPILATEURS INCONNUS / FALLBACK POSIX
// ============================================================

#else
/**
 * @brief Point d'arrêt débogueur fallback POSIX
 * @def NKENTSEU_DEBUGBREAK
 * @ingroup DebugBreakMacros
 * @note Utilise raise(SIGTRAP) pour compatibilité Unix générique
 * @warning Requiert <signal.h> : inclus automatiquement dans cette branche
 */
#include <signal.h>
#define NKENTSEU_DEBUGBREAK() raise(SIGTRAP)
#endif

/**
 * @brief Alias de compatibilité pour NKENTSEU_DEBUGBREAK
 * @def NKENTSEU_DEBUG_BREAK
 * @ingroup DebugBreakMacros
 * @deprecated Préférer NKENTSEU_DEBUGBREAK (nomenclature officielle)
 */
#define NKENTSEU_DEBUG_BREAK() NKENTSEU_DEBUGBREAK()

/** @} */ // End of DebugBreakMacros

// -------------------------------------------------------------------------
// SECTION 3 : MACRO CONDITIONNELLE DEBUG-ONLY
// -------------------------------------------------------------------------
// Macro qui n'agit qu'en mode debug, sans overhead en production.

/**
 * @defgroup ConditionalDebugBreakMacros Macros Conditionnelles Debug-Only
 * @brief Macros de point d'arrêt activées uniquement en mode debug
 * @ingroup DebugUtilities
 *
 * Ces macros sont conçues pour être utilisées dans du code runtime
 * sans impact sur les performances en production. Quand NKENTSEU_DEBUG
 * n'est pas défini (mode release), elles s'expandent en ((void)0).
 *
 * @note
 *   - NKENTSEU_DEBUGBREAK_IF(condition) : exécute DEBUGBREAK si condition vraie
 *   - NKENTSEU_DEBUG_BREAK_IF(condition) : alias de compatibilité
 *   - Aucune évaluation de la condition en mode release (zéro overhead)
 *
 * @example
 * @code
 * void* Allocate(size_t size) {
 *     // Vérification de sanity en debug uniquement
 *     NKENTSEU_DEBUGBREAK_IF(size == 0);        // Break si taille nulle
 *     NKENTSEU_DEBUGBREAK_IF(size > MAX_ALLOC); // Break si trop grand
 *
 *     // En production, ces checks sont compilés mais n'exécutent rien
 *     return PlatformAllocate(size);
 * }
 *
 * void ProcessData(int* data, size_t count) {
 *     // Invariants de débogage
 *     NKENTSEU_DEBUGBREAK_IF(data == nullptr && count > 0);
 *     NKENTSEU_DEBUGBREAK_IF(count > MAX_BUFFER_SIZE);
 *
 *     // ... traitement ...
 * }
 * @endcode
 */
/** @{ */

// ============================================================
// MODE DEBUG : macros actives
// ============================================================

#if defined(NKENTSEU_DEBUG)
/**
 * @brief Point d'arrêt conditionnel activé en mode debug
 * @def NKENTSEU_DEBUGBREAK_IF(condition)
 * @param condition Expression booléenne à évaluer
 * @ingroup ConditionalDebugBreakMacros
 * @note Si condition est vraie, exécute NKENTSEU_DEBUGBREAK()
 * @note Utilise do-while(0) pour sécurité syntaxique dans tous les contextes
 */
#define NKENTSEU_DEBUGBREAK_IF(condition)                                                                              \
	do {                                                                                                               \
		if (condition) {                                                                                               \
			NKENTSEU_DEBUGBREAK();                                                                                     \
		}                                                                                                              \
	} while (0)

/**
 * @brief Alias de compatibilité pour NKENTSEU_DEBUGBREAK_IF
 * @def NKENTSEU_DEBUG_BREAK_IF
 * @param condition Expression booléenne à évaluer
 * @ingroup ConditionalDebugBreakMacros
 * @deprecated Préférer NKENTSEU_DEBUGBREAK_IF (nomenclature officielle)
 */
#define NKENTSEU_DEBUG_BREAK_IF(condition) NKENTSEU_DEBUGBREAK_IF(condition)

// ============================================================
// MODE RELEASE : macros no-op (zéro overhead)
// ============================================================

#else
/**
 * @brief Version no-op de NKENTSEU_DEBUGBREAK_IF pour le mode release
 * @def NKENTSEU_DEBUGBREAK_IF(condition)
 * @param condition Expression ignorée en production
 * @ingroup ConditionalDebugBreakMacros
 * @note S'expand en ((void)0) : aucun code généré, condition non évaluée
 */
#define NKENTSEU_DEBUGBREAK_IF(condition) ((void)0)

/**
 * @brief Version no-op de NKENTSEU_DEBUG_BREAK_IF pour le mode release
 * @def NKENTSEU_DEBUG_BREAK_IF(condition)
 * @param condition Expression ignorée en production
 * @ingroup ConditionalDebugBreakMacros
 */
#define NKENTSEU_DEBUG_BREAK_IF(condition) ((void)0)
#endif

/** @} */ // End of ConditionalDebugBreakMacros

#endif // NKENTSEU_CORE_NKDEBUGBREAK_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================