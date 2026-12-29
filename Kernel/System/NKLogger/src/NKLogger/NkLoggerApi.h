// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLoggerApi.h
// =============================================================================
// Description :
//   Gestion de la visibilité des symboles et de l'API publique du module NKLogger.
//
// Caractéristiques :
//  - Réutilisation DIRECTE des macros de NKPlatform (ZÉRO duplication)
//  - Dépendance optionnelle vers NKCore pour l'intégration logging avancée
//  - Macros spécifiques NKLogger uniquement pour la configuration de build
//  - Indépendance totale des modes de build entre modules
//  - Compatibilité multiplateforme et multi-compilateur via NKPlatform
//  - Aucune redéfinition de deprecated, alignement, pragma, etc.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkLoggerApi.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les macros d'export et de mode de construction de NKLogger, posées sur celles de NKPlatform.
 * @ingroup LoggerBuildConfig
 * @note Exemple compilé : Docs/exemples/System/NKLogger/api_logger.cpp (les fragments de a_compiler/NkLoggerApi.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkLoggerApi.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_LOGGER_NKLOGGERAPI_H
#define NKENTSEU_LOGGER_NKLOGGERAPI_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// NKLogger dépend de NKPlatform pour les macros d'export multiplateforme.
// Dépendance optionnelle vers NKCore si l'intégration logging avancée est requise.
// AUCUNE duplication : nous utilisons directement les macros NKPlatform.

#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkPlatformInline.h"

// -------------------------------------------------------------------------
// SECTION 2 : CONFIGURATION DU MODE DE BUILD NKLOGGER
// -------------------------------------------------------------------------
/**
 * @defgroup LoggerBuildConfig Configuration du Build NKLogger
 * @brief Macros pour contrôler le mode de compilation de NKLogger
 *
 * Ces macros sont INDÉPENDANTES de celles de NKPlatform et NKCore :
 *  - NKENTSEU_LOGGER_BUILD_SHARED_LIB : Compiler NKLogger en bibliothèque partagée
 *  - NKENTSEU_LOGGER_STATIC_LIB : Utiliser NKLogger en mode bibliothèque statique
 *  - NKENTSEU_LOGGER_HEADER_ONLY : Mode header-only (tout inline)
 *
 * @note NKLogger, NKCore et NKPlatform peuvent avoir des modes de build différents.
 * Exemple valide : NKPlatform (DLL) + NKCore (static) + NKLogger (header-only).
 *
 * @example CMakeLists.txt
 * @code
 * # NKLogger en DLL, autres modules en static
 * target_compile_definitions(nklogger PRIVATE NKENTSEU_LOGGER_BUILD_SHARED_LIB)
 * target_compile_definitions(nklogger PRIVATE NKENTSEU_CORE_STATIC_LIB)
 * target_compile_definitions(nklogger PRIVATE NKENTSEU_STATIC_LIB)
 *
 * # NKLogger en header-only pour intégration légère
 * target_compile_definitions(monapp PRIVATE NKENTSEU_LOGGER_HEADER_ONLY)
 * @endcode
 */

// -------------------------------------------------------------------------
// SECTION 3 : MACRO PRINCIPALE NKENTSEU_LOGGER_API
// -------------------------------------------------------------------------
/**
 * @brief Macro principale pour l'export/import des symboles NKLogger
 * @def NKENTSEU_LOGGER_API
 * @ingroup LoggerApiMacros
 *
 * Cette macro gère UNIQUEMENT la visibilité des symboles de NKLogger.
 * Elle est indépendante de NKENTSEU_PLATFORM_API et NKENTSEU_CORE_API.
 *
 * Logique de résolution :
 *  - NKENTSEU_LOGGER_BUILD_SHARED_LIB : export (compilation de NKLogger en DLL)
 *  - NKENTSEU_LOGGER_STATIC_LIB ou NKENTSEU_LOGGER_HEADER_ONLY : vide (pas d'export)
 *  - Sinon : import (utilisation de NKLogger en mode DLL par défaut)
 *
 * @note Cette macro utilise NKENTSEU_PLATFORM_API_EXPORT/IMPORT comme base,
 * garantissant la compatibilité multiplateforme sans duplication de code.
 *
 * @example
 * @code
 * // Déclaration d'une fonction publique dans un header NKLogger :
 * NKENTSEU_LOGGER_API void Logger_Initialize(const char* configPath);
 *
 * // Compilation de NKLogger en DLL : -DNKENTSEU_LOGGER_BUILD_SHARED_LIB
 * // Utilisation de NKLogger en DLL : (aucun define, import par défaut)
 * // Utilisation de NKLogger en static : -DNKENTSEU_LOGGER_STATIC_LIB
 * @endcode
 */
#if defined(NKENTSEU_LOGGER_BUILD_SHARED_LIB)
#define NKENTSEU_LOGGER_API NKENTSEU_PLATFORM_API_EXPORT
#elif defined(NKENTSEU_LOGGER_STATIC_LIB) || defined(NKENTSEU_LOGGER_HEADER_ONLY)
#define NKENTSEU_LOGGER_API
#elif defined(NKENTSEU_LOGGER_USE_SHARED_LIB)
#define NKENTSEU_LOGGER_API NKENTSEU_PLATFORM_API_IMPORT
#else
// Defaut : build statique / monolithique -> aucune decoration
#define NKENTSEU_LOGGER_API
#endif

// -------------------------------------------------------------------------
// SECTION 4 : MACROS DE CONVENANCE SPÉCIFIQUES À NKLOGGER
// -------------------------------------------------------------------------
// Seules les macros qui ajoutent une valeur spécifique à NKLogger sont définies.
// Tout le reste (deprecated, alignement, pragma, etc.) est utilisé directement
// depuis NKPlatform via le préfixe NKENTSEU_*.

/**
 * @brief Macro pour exporter une classe complète de NKLogger
 * @def NKENTSEU_LOGGER_CLASS_EXPORT
 * @ingroup LoggerApiMacros
 *
 * Alias vers NKENTSEU_LOGGER_API pour les déclarations de classe.
 * Améliore la lisibilité lors de la déclaration de types publics.
 *
 * @example
 * @code
 * class NKENTSEU_LOGGER_CLASS_EXPORT LoggerManager {
 * public:
 *     NKENTSEU_LOGGER_API void LogInfo(const char* message);
 * };
 * @endcode
 */
#define NKENTSEU_LOGGER_CLASS_EXPORT NKENTSEU_LOGGER_API

/**
 * @brief Fonction inline exportée pour NKLogger
 * @def NKENTSEU_LOGGER_API_INLINE
 * @ingroup LoggerApiMacros
 *
 * Combinaison de NKENTSEU_LOGGER_API et NKENTSEU_INLINE.
 * En mode header-only, équivaut à NKENTSEU_FORCE_INLINE pour l'optimisation.
 */
#if defined(NKENTSEU_LOGGER_HEADER_ONLY)
#define NKENTSEU_LOGGER_API_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_LOGGER_API_INLINE NKENTSEU_INLINE
#endif

/**
 * @brief Fonction force_inline exportée pour NKLogger
 * @def NKENTSEU_LOGGER_API_FORCE_INLINE
 * @ingroup LoggerApiMacros
 *
 * Combinaison de NKENTSEU_LOGGER_API et NKENTSEU_FORCE_INLINE.
 * Pour les fonctions critiques en performance dans l'API publique de logging.
 *
 * @note À utiliser avec parcimonie : l'inlining excessif peut augmenter la taille du binaire.
 */
#if defined(NKENTSEU_LOGGER_HEADER_ONLY)
#define NKENTSEU_LOGGER_API_FORCE_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_LOGGER_API_FORCE_INLINE NKENTSEU_LOGGER_API NKENTSEU_FORCE_INLINE
#endif

/**
 * @brief Fonction no_inline exportée pour NKLogger
 * @def NKENTSEU_LOGGER_API_NO_INLINE
 * @ingroup LoggerApiMacros
 *
 * Combinaison de NKENTSEU_LOGGER_API et NKENTSEU_NO_INLINE.
 * Pour éviter l'explosion de code dans les DLL ou faciliter le debugging/profiling.
 */
#define NKENTSEU_LOGGER_API_NO_INLINE NKENTSEU_LOGGER_API NKENTSEU_NO_INLINE

/**
 * @brief Macro pour les fonctions de logging à appel fréquent
 * @def NKENTSEU_LOGGER_FAST_CALL
 * @ingroup LoggerApiMacros
 *
 * Optimisation d'appel pour les fonctions de logging intensif.
 * Utilise NKENTSEU_FAST_CALL de NKPlatform si disponible, sinon vide.
 */
#if defined(NKENTSEU_FAST_CALL)
#define NKENTSEU_LOGGER_FAST_CALL NKENTSEU_LOGGER_API NKENTSEU_FAST_CALL
#else
#define NKENTSEU_LOGGER_FAST_CALL NKENTSEU_LOGGER_API
#endif

// -------------------------------------------------------------------------
// SECTION 5 : UTILISATION DIRECTE DES MACROS NKPLATFORM (PAS DE DUPLICATION)
// -------------------------------------------------------------------------
/**
 * @defgroup LoggerApiReuse Réutilisation des Macros NKPlatform
 * @brief Guide d'utilisation des macros NKPlatform dans NKLogger
 *
 * Pour éviter la duplication et maintenir la cohérence, NKLogger réutilise
 * directement les macros de NKPlatform. Voici les équivalences recommandées :
 *
 * | Besoin dans NKLogger              | Macro à utiliser                    | Source     |
 * |-----------------------------------|-------------------------------------|------------|
 * | Dépréciation de fonction          | `NKENTSEU_DEPRECATED`               | NKPlatform |
 * | Dépréciation avec message explicite | `NKENTSEU_DEPRECATED_MESSAGE(msg)` | NKPlatform |
 * | Alignement sur ligne de cache     | `NKENTSEU_ALIGN_CACHE`              | NKPlatform |
 * | Alignement 16/32/64/128 bits      | `NKENTSEU_ALIGN_16`, `NKENTSEU_ALIGN_32`, etc. | NKPlatform |
 * | Liaison C pour compatibilité ABI  | `NKENTSEU_EXTERN_C_BEGIN/END`       | NKPlatform |
 * | Pragmas compiler-specific         | `NKENTSEU_PRAGMA(x)`                | NKPlatform |
 * | Suppression de warnings locaux    | `NKENTSEU_DISABLE_WARNING_*`        | NKPlatform |
 * | Symbole à visibilité locale       | `NKENTSEU_API_LOCAL`                | NKPlatform |
 * | Annotation de branch prediction   | `NKENTSEU_LIKELY/UNLIKELY`          | NKPlatform |
 *
 * @example
 * @code
 * // Dépréciation dans NKLogger (pas de NKENTSEU_LOGGER_DEPRECATED) :
 * NKENTSEU_DEPRECATED_MESSAGE("Utiliser Logger::Log() avec niveau explicite")
 * NKENTSEU_LOGGER_API void Legacy_LogMessage(const char* msg);
 *
 * // Structure alignée pour optimisation SIMD dans le logging binaire :
 * struct NKENTSEU_ALIGN_32 NKENTSEU_LOGGER_CLASS_EXPORT LogBatch {
 *     uint64_t timestamps[8];  // Aligné pour accès vectorisé
 *     char messages[8][256];
 * };
 * @endcode
 */

// -------------------------------------------------------------------------
// SECTION 6 : VALIDATION DES MACROS DE BUILD NKLOGGER
// -------------------------------------------------------------------------
// Vérifications de cohérence pour les macros spécifiques à NKLogger.
// Ces warnings aident à détecter les configurations de build conflictuelles.

#if defined(NKENTSEU_LOGGER_BUILD_SHARED_LIB) && defined(NKENTSEU_LOGGER_STATIC_LIB)
#warning                                                                                                               \
	"NKLogger: NKENTSEU_LOGGER_BUILD_SHARED_LIB et NKENTSEU_LOGGER_STATIC_LIB définis simultanément - NKENTSEU_LOGGER_STATIC_LIB ignoré"
#undef NKENTSEU_LOGGER_STATIC_LIB
#endif

#if defined(NKENTSEU_LOGGER_BUILD_SHARED_LIB) && defined(NKENTSEU_LOGGER_HEADER_ONLY)
#warning                                                                                                               \
	"NKLogger: NKENTSEU_LOGGER_BUILD_SHARED_LIB et NKENTSEU_LOGGER_HEADER_ONLY définis simultanément - NKENTSEU_LOGGER_HEADER_ONLY ignoré"
#undef NKENTSEU_LOGGER_HEADER_ONLY
#endif

#if defined(NKENTSEU_LOGGER_STATIC_LIB) && defined(NKENTSEU_LOGGER_HEADER_ONLY)
#warning                                                                                                               \
	"NKLogger: NKENTSEU_LOGGER_STATIC_LIB et NKENTSEU_LOGGER_HEADER_ONLY définis simultanément - NKENTSEU_LOGGER_HEADER_ONLY ignoré"
#undef NKENTSEU_LOGGER_HEADER_ONLY
#endif

// -------------------------------------------------------------------------
// SECTION 7 : MESSAGES DE DEBUG OPTIONNELS POUR LE BUILD
// -------------------------------------------------------------------------
// Affichage d'informations de configuration lors de la compilation en mode debug.
// Utile pour vérifier que les macros sont correctement résolues.

#ifdef NKENTSEU_LOGGER_DEBUG
#pragma message("NKLogger Export Configuration:")
#if defined(NKENTSEU_LOGGER_BUILD_SHARED_LIB)
#pragma message("  NKLogger mode: Shared library (symbols exported)")
#elif defined(NKENTSEU_LOGGER_STATIC_LIB)
#pragma message("  NKLogger mode: Static library (no symbol decoration)")
#elif defined(NKENTSEU_LOGGER_HEADER_ONLY)
#pragma message("  NKLogger mode: Header-only (all functions inline)")
#else
#pragma message("  NKLogger mode: DLL import (default - symbols imported)")
#endif
#pragma message("  NKENTSEU_LOGGER_API resolves to: " NKENTSEU_STRINGIZE(NKENTSEU_LOGGER_API))
#endif

#endif // NKENTSEU_LOGGER_NKLOGGERAPI_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================