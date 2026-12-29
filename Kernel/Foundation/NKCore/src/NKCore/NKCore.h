// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NKCore.h
// =============================================================================
// Description :
//   Point d'entrée principal du module NKCore.
//
// Caractéristiques :
//  - Fichier "umbrella header" regroupant tous les exports publics du module
//  - Inclut les types fondamentaux, utilitaires, conteneurs et algorithmes
//  - Fournit une interface unifiée pour les composants de base du framework
//  - Conçu pour être le seul fichier à inclure pour utiliser NKCore
//
// Intégration :
//  - Inclut tous les headers publics de NKCore dans l'ordre de dépendance
//  - Inclut automatiquement NKPlatform/NKPlatform.h pour les dépendances système
//  - Peut être inclus seul si NKPlatform n'est pas requis
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef NKENTSEU_CORE_H_INCLUDED
#define NKENTSEU_CORE_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : DÉPENDANCES EXTERNES REQUISES
// -------------------------------------------------------------------------
// Inclusion du module Platform pour les dépendances système fondamentales.

/**
 * @defgroup CoreModule Module NKCore
 * @brief Le socle de Nkentseu : types portables, traits, limites, macros, bits, NkInvoke, NkVariant, assertions,
 *        configuration et version, en un seul en-tête.
 * @ingroup FrameworkModules
 *
 * NKCore.h inclut NkPlatform.h, NkTypes.h, NkTraits.h, NkLimits.h, NkTypeUtils.h, NkMacros.h, NkInvoke.h,
 * NkVariant.h, NkBits.h, les quatre en-têtes d'assertion (Assert/), NkConfig.h, NkCoreExport.h et NkVersion.h.
 * NkAtomic.h, NkOptional.h, NkEnumeration.h et les en-têtes de Text/ s'incluent à part. Les conteneurs (NkVector,
 * NkString...) ne sont PAS ici : ils sont dans NKContainers.
 *
 * @note Exemples compilés : Docs/exemples/Foundation/NKCore/.
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/noyau.cpp (les fragments de a_compiler/NKCore.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NKCore.md (trace des fragments) (l'ancien
 * exemple de ce bloc, qui citait NkVector et nk_string, y est gardé).
 */
/** @{ */

// ============================================================
// MODULE PLATFORM (DÉPENDANCE FONDAMENTALE)
// ============================================================

/**
 * @brief Module NKPlatform requis pour les types et détections de base
 * @ingroup CoreDependencies
 * @note Inclut NkPlatformDetect, NkTypes, NkPlatform runtime info, etc.
 */
#include "NKCore/NkPlatform.h"

// ============================================================
// TYPES FONDAMENTAUX ET MÉTAPROGRAMMATION
// ============================================================

/**
 * @brief Types fondamentaux portables et alias
 * @ingroup CoreTypes
 * @note Définit nk_int8, nk_uint32, nk_float64, nk_string, etc.
 */
#include "NKCore/NkTypes.h"

/**
 * @brief Traits et utilitaires de métaprogrammation
 * @ingroup CoreTraits
 * @note Fournit NkRemoveReference, NkEnableIf, NkIsSame, etc.
 */
#include "NKCore/NkTraits.h"

/**
 * @brief Limites numériques portables sans <limits>
 * @ingroup CoreTypes
 * @note Fournit NkNumericLimits<T> pour min/max/epsilon des types
 */
#include "NKCore/NkLimits.h"

/**
 * @brief Utilitaires de types et conversions
 * @ingroup CoreTypes
 * @note Fournit NkClamp, NkBit, NkArraySize, littéraux, etc.
 */
#include "NKCore/NkTypeUtils.h"

// ============================================================
// UTILITAIRES GÉNÉRIQUES ET ALGORITHMES
// ============================================================

/**
 * @brief Macros de préprocesseur et utilitaires compile-time
 * @ingroup CoreMacros
 * @note Fournit NKENTSEU_STRINGIFY, NKENTSEU_CONCAT, etc.
 */
#include "NKCore/NkMacros.h"

/**
 * @brief Fonction invoke portable inspirée de std::invoke
 * @ingroup CoreUtilities
 * @note Fournit NkInvoke() pour appel uniforme de callables
 */
#include "NKCore/NkInvoke.h"

/**
 * @brief Union discriminée type-safe inspirée de std::variant
 * @ingroup CoreContainers
 * @note Fournit NkVariant<Ts...> pour stockage polymorphique
 */
#include "NKCore/NkVariant.h"

/**
 * @brief Manipulation de bits avancée avec optimisations
 * @ingroup CoreUtilities
 * @note Fournit NkBits::CountBits, RotateLeft, ByteSwap, etc.
 */
#include "NKCore/NkBits.h"

// ============================================================
// ASSERTIONS, LOGGING ET GESTION D'ERREURS
// ============================================================

/**
 * @brief Structure d'information pour assertions échouées
 * @ingroup CoreAssert
 * @note Fournit NkAssertionInfo pour contexte d'erreur
 */
#include "NKCore/Assert/NkAssertion.h"

/**
 * @brief Gestionnaire centralisé d'assertions
 * @ingroup CoreAssert
 * @note Fournit NkAssertHandler pour configuration des callbacks
 */
#include "NKCore/Assert/NkAssertHandler.h"

/**
 * @brief Macros d'assertions runtime et compile-time
 * @ingroup CoreAssert
 * @note Fournit NKENTSEU_ASSERT, NKENTSEU_STATIC_ASSERT, etc.
 */
#include "NKCore/Assert/NkAssert.h"

/**
 * @brief Point d'arrêt debugger portable
 * @ingroup CoreAssert
 * @note Fournit NKENTSEU_DEBUGBREAK() avec intrinsics platform-specific
 */
#include "NKCore/Assert/NkDebugBreak.h"

// ============================================================
// CONFIGURATION GLOBALE DU FRAMEWORK
// ============================================================

/**
 * @brief Configuration globale du framework NKCore
 * @ingroup CoreConfig
 * @note Définit NKENTSEU_DEBUG, NKENTSEU_ENABLE_ASSERTS, etc.
 */
#include "NKCore/NkConfig.h"

/**
 * @brief Macros d'export et visibilité des symboles
 * @ingroup CoreExport
 * @note Définit NKENTSEU_CORE_API pour DLL/.so/.dylib
 */
#include "NKCore/NkCoreExport.h"

/**
 * @brief Versionnement du framework
 * @ingroup CoreConfig
 * @note Définit NKENTSEU_VERSION_MAJOR, MINOR, PATCH, etc.
 */
#include "NKCore/NkVersion.h"

/** @} */ // End of CoreModule

#endif // NKENTSEU_CORE_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================