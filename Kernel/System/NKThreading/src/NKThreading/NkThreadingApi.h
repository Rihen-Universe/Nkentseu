// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkThreadingApi.h
// =============================================================================
// Description :
//   Gestion de la visibilité des symboles et de l'API publique du module NKThreading.
//
// Caractéristiques :
//  - Réutilisation DIRECTE des macros de NKPlatform (ZÉRO duplication)
//  - Macros spécifiques NKThreading uniquement pour la configuration de build
//  - Indépendance totale des modes de build : NKThreading et NKPlatform peuvent
//    avoir des configurations différentes (static vs shared)
//  - Compatibilité multiplateforme et multi-compilateur via NKPlatform
//  - Aucune redéfinition de deprecated, alignement, pragma, etc.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkThreadingApi.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les macros d'export et de mode de construction de NKThreading, posées sur celles de NKPlatform.
 * @ingroup ThreadingBuildConfig
 * @note Exemple compilé : Docs/exemples/System/NKThreading/api_threading.cpp (les fragments de
 * a_compiler/NkThreadingApi.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkThreadingApi.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_THREADING_NKTHREADINGAPI_H
#define NKENTSEU_THREADING_NKTHREADINGAPI_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// NKThreading dépend de NKPlatform. Nous importons ses macros d'export.
// AUCUNE duplication : nous utilisons directement les macros NKPlatform.

#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkPlatformInline.h"

// -------------------------------------------------------------------------
// SECTION 2 : CONFIGURATION DU MODE DE BUILD NKTHREADING
// -------------------------------------------------------------------------
/**
 * @defgroup ThreadingBuildConfig Configuration du Build NKThreading
 * @brief Macros pour contrôler le mode de compilation de NKThreading
 *
 * Ces macros sont INDÉPENDANTES de celles de NKPlatform :
 *  - NKENTSEU_THREADING_BUILD_SHARED_LIB : Compiler NKThreading en bibliothèque partagée
 *  - NKENTSEU_THREADING_STATIC_LIB : Utiliser NKThreading en mode bibliothèque statique
 *  - NKENTSEU_THREADING_HEADER_ONLY : Mode header-only (tout inline)
 *
 * @note NKThreading et NKPlatform peuvent avoir des modes de build différents.
 * Exemple valide : NKPlatform en DLL + NKThreading en static.
 *
 * @example CMakeLists.txt
 * @code
 * # NKThreading en DLL, NKPlatform en static
 * target_compile_definitions(nkthreading PRIVATE NKENTSEU_THREADING_BUILD_SHARED_LIB)
 * target_compile_definitions(nkthreading PRIVATE NKENTSEU_STATIC_LIB)
 *
 * # NKThreading en static, NKPlatform en DLL
 * target_compile_definitions(monapp PRIVATE NKENTSEU_THREADING_STATIC_LIB)
 * @endcode
 */

// -------------------------------------------------------------------------
// SECTION 3 : MACRO PRINCIPALE NKENTSEU_THREADING_API
// -------------------------------------------------------------------------
/**
 * @brief Macro principale pour l'export/import des symboles NKThreading
 * @def NKENTSEU_THREADING_API
 * @ingroup ThreadingApiMacros
 *
 * Cette macro gère UNIQUEMENT la visibilité des symboles de NKThreading.
 * Elle est indépendante de NKENTSEU_PLATFORM_API.
 *
 * Logique :
 *  - NKENTSEU_THREADING_BUILD_SHARED_LIB : export (compilation de NKThreading en DLL)
 *  - NKENTSEU_THREADING_STATIC_LIB ou NKENTSEU_THREADING_HEADER_ONLY : vide
 *  - Sinon : import (utilisation de NKThreading en mode DLL)
 *
 * @note Cette macro utilise NKENTSEU_PLATFORM_API_EXPORT/IMPORT comme base,
 * garantissant la compatibilité multiplateforme sans duplication.
 *
 * @example
 * @code
 * // Dans un header public de NKThreading :
 * NKENTSEU_THREADING_API void ThreadingInitialize();
 *
 * // Pour compiler NKThreading en DLL : -DNKENTSEU_THREADING_BUILD_SHARED_LIB
 * // Pour utiliser NKThreading en DLL : (aucun define, import par défaut)
 * // Pour utiliser NKThreading en static : -DNKENTSEU_THREADING_STATIC_LIB
 * @endcode
 */
#if defined(NKENTSEU_THREADING_BUILD_SHARED_LIB)
#define NKENTSEU_THREADING_API NKENTSEU_PLATFORM_API_EXPORT
#elif defined(NKENTSEU_THREADING_STATIC_LIB) || defined(NKENTSEU_THREADING_HEADER_ONLY)
#define NKENTSEU_THREADING_API
#elif defined(NKENTSEU_THREADING_USE_SHARED_LIB)
#define NKENTSEU_THREADING_API NKENTSEU_PLATFORM_API_IMPORT
#else
// Defaut : build statique / monolithique -> aucune decoration
#define NKENTSEU_THREADING_API
#endif

// -------------------------------------------------------------------------
// SECTION 4 : MACROS DE CONVENANCE SPÉCIFIQUES À NKTHREADING
// -------------------------------------------------------------------------
// Seules les macros qui ajoutent une valeur spécifique à NKThreading sont définies.
// Tout le reste (deprecated, alignement, pragma, etc.) est utilisé directement
// depuis NKPlatform via le préfixe NKENTSEU_*.

/**
 * @brief Macro pour exporter une classe complète de NKThreading
 * @def NKENTSEU_THREADING_CLASS_EXPORT
 * @ingroup ThreadingApiMacros
 *
 * Alias vers NKENTSEU_THREADING_API pour les déclarations de classe.
 *
 * @example
 * @code
 * class NKENTSEU_THREADING_CLASS_EXPORT ThreadPool {
 * public:
 *     void SubmitTask(Task* task);
 * };
 * @endcode
 */
#define NKENTSEU_THREADING_CLASS_EXPORT NKENTSEU_THREADING_API

/**
 * @brief Fonction inline exportée pour NKThreading
 * @def NKENTSEU_THREADING_API_INLINE
 * @ingroup ThreadingApiMacros
 *
 * Combinaison de NKENTSEU_THREADING_API et NKENTSEU_INLINE.
 * En mode header-only, équivaut à NKENTSEU_FORCE_INLINE.
 */
#if defined(NKENTSEU_THREADING_HEADER_ONLY)
#define NKENTSEU_THREADING_API_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_THREADING_API_INLINE NKENTSEU_INLINE
#endif

/**
 * @brief Fonction force_inline exportée pour NKThreading
 * @def NKENTSEU_THREADING_API_FORCE_INLINE
 * @ingroup ThreadingApiMacros
 *
 * Combinaison de NKENTSEU_THREADING_API et NKENTSEU_FORCE_INLINE.
 * Pour les fonctions critiques en performance dans l'API publique.
 */
#if defined(NKENTSEU_THREADING_HEADER_ONLY)
#define NKENTSEU_THREADING_API_FORCE_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_THREADING_API_FORCE_INLINE NKENTSEU_THREADING_API NKENTSEU_FORCE_INLINE
#endif

/**
 * @brief Fonction no_inline exportée pour NKThreading
 * @def NKENTSEU_THREADING_API_NO_INLINE
 * @ingroup ThreadingApiMacros
 *
 * Combinaison de NKENTSEU_THREADING_API et NKENTSEU_NO_INLINE.
 * Pour éviter l'explosion de code dans les DLL ou faciliter le debugging.
 */
#define NKENTSEU_THREADING_API_NO_INLINE NKENTSEU_THREADING_API NKENTSEU_NO_INLINE

// -------------------------------------------------------------------------
// SECTION 5 : UTILISATION DIRECTE DES MACROS NKPLATFORM (PAS DE DUPLICATION)
// -------------------------------------------------------------------------
/**
 * @defgroup ThreadingApiReuse Réutilisation des Macros NKPlatform
 * @brief Guide d'utilisation des macros NKPlatform dans NKThreading
 *
 * Pour éviter la duplication, NKThreading réutilise directement les macros
 * de NKPlatform. Voici les équivalences :
 *
 * | Besoin dans NKThreading | Macro à utiliser | Source |
 * |------------------------|-----------------|--------|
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
 * // Dépréciation dans NKThreading :
 * NKENTSEU_DEPRECATED_MESSAGE("Utiliser ThreadPool::Submit()")
 * NKENTSEU_THREADING_API void LegacySubmit(Task* task);
 *
 * // Alignement dans NKThreading :
 * struct NKENTSEU_ALIGN_64 NKENTSEU_THREADING_CLASS_EXPORT ThreadLocalData {
 *     uint64_t counters[8];
 * };
 * @endcode
 */

// -------------------------------------------------------------------------
// SECTION 6 : VALIDATION DES MACROS DE BUILD NKTHREADING
// -------------------------------------------------------------------------
// Vérifications de cohérence pour les macros spécifiques à NKThreading.

#if defined(NKENTSEU_THREADING_BUILD_SHARED_LIB) && defined(NKENTSEU_THREADING_STATIC_LIB)
#warning "NKThreading: BUILD_SHARED_LIB et STATIC_LIB définis - STATIC_LIB ignoré"
#undef NKENTSEU_THREADING_STATIC_LIB
#endif

#if defined(NKENTSEU_THREADING_BUILD_SHARED_LIB) && defined(NKENTSEU_THREADING_HEADER_ONLY)
#warning "NKThreading: BUILD_SHARED_LIB et HEADER_ONLY définis - HEADER_ONLY ignoré"
#undef NKENTSEU_THREADING_HEADER_ONLY
#endif

#if defined(NKENTSEU_THREADING_STATIC_LIB) && defined(NKENTSEU_THREADING_HEADER_ONLY)
#warning "NKThreading: STATIC_LIB et HEADER_ONLY définis - HEADER_ONLY ignoré"
#undef NKENTSEU_THREADING_HEADER_ONLY
#endif

// -------------------------------------------------------------------------
// SECTION 7 : MESSAGES DE DEBUG OPTIONNELS
// -------------------------------------------------------------------------
#ifdef NKENTSEU_THREADING_DEBUG
// NKENTSEU_STRINGIZE n'existe nulle part (corrigé le 25/12/2026) : mise en chaîne locale, avec développement de la
// macro.
#define NKENTSEU_THREADING_STRINGIZE_IMPL(x) #x
#define NKENTSEU_THREADING_STRINGIZE(x) NKENTSEU_THREADING_STRINGIZE_IMPL(x)
#pragma message("NKThreading Export Config:")
#if defined(NKENTSEU_THREADING_BUILD_SHARED_LIB)
#pragma message("  NKThreading mode: Shared (export)")
#elif defined(NKENTSEU_THREADING_STATIC_LIB)
#pragma message("  NKThreading mode: Static")
#elif defined(NKENTSEU_THREADING_HEADER_ONLY)
#pragma message("  NKThreading mode: Header-only")
#else
#pragma message("  NKThreading mode: DLL import (default)")
#endif
#pragma message("  NKENTSEU_THREADING_API = " NKENTSEU_THREADING_STRINGIZE(NKENTSEU_THREADING_API))
#endif

#endif // NKENTSEU_THREADING_NKTHREADINGAPI_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================