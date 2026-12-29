// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkCoreApi.h
// =============================================================================
// Description :
//   Gestion de la visibilité des symboles et de l'API publique du module NKCore.
//
// Caractéristiques :
//  - Réutilisation DIRECTE des macros de NKPlatform (ZÉRO duplication)
//  - Macros spécifiques NKCore uniquement pour la configuration de build NKCore
//  - Indépendance totale des modes de build : NKCore et NKPlatform peuvent
//    avoir des configurations différentes (static vs shared)
//  - Compatibilité multiplateforme et multi-compilateur via NKPlatform
//  - Aucune redéfinition de deprecated, alignement, pragma, etc.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef NKENTSEU_CORE_NKCOREAPI_H
#define NKENTSEU_CORE_NKCOREAPI_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// NKCore dépend de NKPlatform. Nous importons ses macros d'export.
// AUCUNE duplication : nous utilisons directement les macros NKPlatform.

#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKPlatform/NkCompilerDetect.h"

// NKENTSEU_DEPRECATED_MESSAGE(msg) est employée par NkVersion.h, NkContainersApi.h, NkMathApi.h... mais n'était définie
// nulle part : on la rattache à NKENTSEU_DEPRECATED_MSG(msg) de NKPlatform.
#ifndef NKENTSEU_DEPRECATED_MESSAGE
#define NKENTSEU_DEPRECATED_MESSAGE(msg) NKENTSEU_DEPRECATED_MSG(msg)
#endif

// -------------------------------------------------------------------------
// SECTION 2 : CONFIGURATION DU MODE DE BUILD NKCORE
// -------------------------------------------------------------------------
/**
 * @defgroup CoreBuildConfig Configuration du Build NKCore
 * @brief Macros pour contrôler le mode de compilation de NKCore
 *
 * Ces macros sont INDÉPENDANTES de celles de NKPlatform :
 *  - NKENTSEU_CORE_BUILD_SHARED_LIB : Compiler NKCore en bibliothèque partagée
 *  - NKENTSEU_CORE_STATIC_LIB : Utiliser NKCore en mode bibliothèque statique
 *  - NKENTSEU_CORE_HEADER_ONLY : Mode header-only (tout inline)
 *
 * @note NKCore et NKPlatform peuvent avoir des modes de build différents.
 * Exemple valide : NKPlatform en DLL + NKCore en static.
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/api_noyau.cpp (les fragments de a_compiler/NkCoreApi.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkCoreApi.md (trace des fragments)
 *
 * @example CMakeLists.txt
 * @code
 * # NKCore en DLL, NKPlatform en static
 * target_compile_definitions(nkcore PRIVATE NKENTSEU_CORE_BUILD_SHARED_LIB)
 * target_compile_definitions(nkcore PRIVATE NKENTSEU_STATIC_LIB)  # Pour NKPlatform
 *
 * # NKCore en static, NKPlatform en DLL
 * target_compile_definitions(monapp PRIVATE NKENTSEU_CORE_STATIC_LIB)
 * # (NKPlatform en DLL par défaut, pas de define nécessaire)
 * @endcode
 */

// -------------------------------------------------------------------------
// SECTION 3 : MACRO PRINCIPALE NKENTSEU_CORE_API
// -------------------------------------------------------------------------
/**
 * @brief Macro principale pour l'export/import des symboles NKCore
 * @def NKENTSEU_CORE_API
 * @ingroup CoreApiMacros
 *
 * Cette macro gère UNIQUEMENT la visibilité des symboles de NKCore.
 * Elle est indépendante de NKENTSEU_PLATFORM_API.
 *
 * Logique :
 *  - NKENTSEU_CORE_BUILD_SHARED_LIB : export (compilation de NKCore en DLL)
 *  - NKENTSEU_CORE_STATIC_LIB ou NKENTSEU_CORE_HEADER_ONLY : vide (pas d'export)
 *  - Sinon : import (utilisation de NKCore en mode DLL)
 *
 * @note Cette macro utilise NKENTSEU_PLATFORM_API_EXPORT/IMPORT comme base,
 * garantissant la compatibilité multiplateforme sans duplication.
 *
 * @example
 * @code
 * // Dans un header public de NKCore :
 * NKENTSEU_CORE_API void CoreInitialize();
 *
 * // Pour compiler NKCore en DLL : -DNKENTSEU_CORE_BUILD_SHARED_LIB
 * // Pour utiliser NKCore en DLL : (aucun define, import par défaut)
 * // Pour utiliser NKCore en static : -DNKENTSEU_CORE_STATIC_LIB
 * @endcode
 */
#if defined(NKENTSEU_CORE_BUILD_SHARED_LIB)
// Compilation de NKCore en bibliothèque partagée : exporter
#define NKENTSEU_CORE_API NKENTSEU_PLATFORM_API_EXPORT
#elif defined(NKENTSEU_CORE_STATIC_LIB) || defined(NKENTSEU_CORE_HEADER_ONLY)
// Build statique ou header-only : pas de décoration
#define NKENTSEU_CORE_API
#elif defined(NKENTSEU_CORE_USE_SHARED_LIB)
// Utilisation de NKCore en mode DLL : importer
#define NKENTSEU_CORE_API NKENTSEU_PLATFORM_API_IMPORT
#else
// Defaut : build statique / monolithique -> aucune decoration
#define NKENTSEU_CORE_API
#endif

// -------------------------------------------------------------------------
// SECTION 4 : MACROS DE CONVENANCE SPÉCIFIQUES À NKCORE
// -------------------------------------------------------------------------
// Seules les macros qui ajoutent une valeur spécifique à NKCore sont définies.
// Tout le reste (deprecated, alignement, pragma, etc.) est utilisé directement
// depuis NKPlatform via le préfixe NKENTSEU_*.

/**
 * @brief Macro pour exporter une classe complète de NKCore
 * @def NKENTSEU_CORE_CLASS_EXPORT
 * @ingroup CoreApiMacros
 *
 * Alias vers NKENTSEU_CORE_API pour les déclarations de classe.
 *
 * @example
 * @code
 * class NKENTSEU_CORE_CLASS_EXPORT CoreManager {
 * public:
 *     void Initialize();
 * };
 * @endcode
 */
#define NKENTSEU_CORE_CLASS_EXPORT NKENTSEU_CORE_API

/**
 * @brief Fonction inline exportée pour NKCore
 * @def NKENTSEU_CORE_API_INLINE
 * @ingroup CoreApiMacros
 *
 * Combinaison de NKENTSEU_CORE_API et NKENTSEU_INLINE.
 * En mode header-only, équivaut à NKENTSEU_FORCE_INLINE.
 */
#if defined(NKENTSEU_CORE_HEADER_ONLY)
#define NKENTSEU_CORE_API_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_CORE_API_INLINE NKENTSEU_INLINE
#endif

/**
 * @brief Fonction force_inline exportée pour NKCore
 * @def NKENTSEU_CORE_API_FORCE_INLINE
 * @ingroup CoreApiMacros
 *
 * Combinaison de NKENTSEU_CORE_API et NKENTSEU_FORCE_INLINE.
 * Pour les fonctions critiques en performance dans l'API publique.
 */
#if defined(NKENTSEU_CORE_HEADER_ONLY)
#define NKENTSEU_CORE_API_FORCE_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_CORE_API_FORCE_INLINE NKENTSEU_CORE_API NKENTSEU_FORCE_INLINE
#endif

/**
 * @brief Fonction no_inline exportée pour NKCore
 * @def NKENTSEU_CORE_API_NO_INLINE
 * @ingroup CoreApiMacros
 *
 * Combinaison de NKENTSEU_CORE_API et NKENTSEU_NO_INLINE.
 * Pour éviter l'explosion de code dans les DLL ou faciliter le debugging.
 */
#define NKENTSEU_CORE_API_NO_INLINE NKENTSEU_CORE_API NKENTSEU_NO_INLINE

/**
 * @brief Macro pour fonction exportée NKCore avec liaison C (extern "C")
 * @def NKENTSEU_CORE_C_API
 * @ingroup CoreApiMacros
 *
 * Combinaison de NKENTSEU_CORE_API et extern "C" pour les fonctions
 * de l'API publique C (interopérabilité C/C++).
 */
#ifdef __cplusplus
#define NKENTSEU_CORE_C_API extern "C" NKENTSEU_CORE_API
#else
#define NKENTSEU_CORE_C_API NKENTSEU_CORE_API
#endif

// -------------------------------------------------------------------------
// SECTION 5 : UTILISATION DIRECTE DES MACROS NKPLATFORM (PAS DE DUPLICATION)
// -------------------------------------------------------------------------
/**
 * @defgroup CoreApiReuse Réutilisation des Macros NKPlatform
 * @brief Guide d'utilisation des macros NKPlatform dans NKCore
 *
 * Pour éviter la duplication, NKCore réutilise directement les macros
 * de NKPlatform. Voici les équivalences :
 *
 * | Besoin dans NKCore | Macro à utiliser | Source |
 * |-------------------|-----------------|--------|
 * | Dépréciation | `NKENTSEU_DEPRECATED` | NKPlatform |
 * | Dépréciation avec message | `NKENTSEU_DEPRECATED_MESSAGE(msg)` | NKPlatform |
 * | Alignement cache | `NKENTSEU_ALIGN_CACHE` | NKPlatform |
 * | Alignement 16/32/64 | `NKENTSEU_ALIGN_16`, etc. | NKPlatform |
 * | Liaison C | `NKENTSEU_EXTERN_C_BEGIN/END` | NKPlatform |
 * | Pragmas | `NKENTSEU_PRAGMA(x)` | NKPlatform |
 * | Gestion warnings | `NKENTSEU_DISABLE_WARNING_*` | NKPlatform |
 * | Symbole local | `NKENTSEU_API_LOCAL` | NKPlatform |
 *
 * @example
 * @code
 * // Dépréciation dans NKCore (pas de NKENTSEU_CORE_DEPRECATED) :
 * NKENTSEU_DEPRECATED_MESSAGE("Utiliser NewCoreFunction()")
 * NKENTSEU_CORE_API void OldCoreFunction();
 *
 * // Alignement dans NKCore (pas de NKENTSEU_CORE_ALIGN_32) :
 * struct NKENTSEU_ALIGN_32 NKENTSEU_CORE_CLASS_EXPORT CoreData {
 *     float data[8];
 * };
 * @endcode
 */

// -------------------------------------------------------------------------
// SECTION 6 : VALIDATION DES MACROS DE BUILD NKCORE
// -------------------------------------------------------------------------
// Vérifications de cohérence pour les macros spécifiques à NKCore.

#if defined(NKENTSEU_CORE_BUILD_SHARED_LIB) && defined(NKENTSEU_CORE_STATIC_LIB)
#warning "NKCore: NKENTSEU_CORE_BUILD_SHARED_LIB et NKENTSEU_CORE_STATIC_LIB définis - NKENTSEU_CORE_STATIC_LIB ignoré"
#undef NKENTSEU_CORE_STATIC_LIB
#endif

#if defined(NKENTSEU_CORE_BUILD_SHARED_LIB) && defined(NKENTSEU_CORE_HEADER_ONLY)
#warning                                                                                                               \
	"NKCore: NKENTSEU_CORE_BUILD_SHARED_LIB et NKENTSEU_CORE_HEADER_ONLY définis - NKENTSEU_CORE_HEADER_ONLY ignoré"
#undef NKENTSEU_CORE_HEADER_ONLY
#endif

#if defined(NKENTSEU_CORE_STATIC_LIB) && defined(NKENTSEU_CORE_HEADER_ONLY)
#warning "NKCore: NKENTSEU_CORE_STATIC_LIB et NKENTSEU_CORE_HEADER_ONLY définis - NKENTSEU_CORE_HEADER_ONLY ignoré"
#undef NKENTSEU_CORE_HEADER_ONLY
#endif

// -------------------------------------------------------------------------
// SECTION 7 : MESSAGES DE DEBUG OPTIONNELS
// -------------------------------------------------------------------------
#ifdef NKENTSEU_CORE_DEBUG
#pragma message("NKCore Export Config:")
#if defined(NKENTSEU_CORE_BUILD_SHARED_LIB)
#pragma message("  NKCore mode: Shared (export)")
#elif defined(NKENTSEU_CORE_STATIC_LIB)
#pragma message("  NKCore mode: Static")
#elif defined(NKENTSEU_CORE_HEADER_ONLY)
#pragma message("  NKCore mode: Header-only")
#else
#pragma message("  NKCore mode: DLL import (default)")
#endif
#pragma message("  NKENTSEU_CORE_API = " NKENTSEU_STRINGIZE(NKENTSEU_CORE_API))
#endif

#endif // NKENTSEU_CORE_NKCOREAPI_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================