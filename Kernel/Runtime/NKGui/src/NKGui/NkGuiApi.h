// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// License : Proprietary - All Rights Reserved (see LICENSE)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIAPI_H__
#define __NKENTSEU_NKGUI_NKGUIAPI_H__

/**
 * @file NkGuiApi.h
 * @brief La visibilité des symboles de NKGui (export, import, liaison statique).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 */


// -------------------------------------------------------------------------
// SECTION 1 : DÉPENDANCES — macros NKPlatform (réutilisées, pas dupliquées)
// -------------------------------------------------------------------------
#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkPlatformInline.h"

// -------------------------------------------------------------------------
// SECTION 2 : MACRO PRINCIPALE NKENTSEU_NKGUI_API
// -------------------------------------------------------------------------
//  - NKENTSEU_NKGUI_BUILD_SHARED_LIB : export (compilation de NKGui en DLL)
//  - NKENTSEU_NKGUI_STATIC_LIB / _HEADER_ONLY : vide (aucune décoration)
//  - NKENTSEU_NKGUI_USE_SHARED_LIB : import (consommation de NKGui en DLL)
//  - Sinon (défaut) : statique / monolithique -> vide
#if defined(NKENTSEU_NKGUI_BUILD_SHARED_LIB)
#define NKENTSEU_NKGUI_API NKENTSEU_PLATFORM_API_EXPORT
#elif defined(NKENTSEU_NKGUI_STATIC_LIB) || defined(NKENTSEU_NKGUI_HEADER_ONLY)
#define NKENTSEU_NKGUI_API
#elif defined(NKENTSEU_NKGUI_USE_SHARED_LIB)
#define NKENTSEU_NKGUI_API NKENTSEU_PLATFORM_API_IMPORT
#else
#define NKENTSEU_NKGUI_API
#endif

// -------------------------------------------------------------------------
// SECTION 3 : MACROS DE CONVENANCE SPÉCIFIQUES À NKGUI
// -------------------------------------------------------------------------
// Export d'une classe complète.
#define NKENTSEU_NKGUI_CLASS_EXPORT NKENTSEU_NKGUI_API

// Fonction inline exportée.
#if defined(NKENTSEU_NKGUI_HEADER_ONLY)
#define NKENTSEU_NKGUI_API_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_NKGUI_API_INLINE NKENTSEU_INLINE
#endif

// Fonction force_inline exportée.
#if defined(NKENTSEU_NKGUI_HEADER_ONLY)
#define NKENTSEU_NKGUI_API_FORCE_INLINE NKENTSEU_FORCE_INLINE
#else
#define NKENTSEU_NKGUI_API_FORCE_INLINE NKENTSEU_NKGUI_API NKENTSEU_FORCE_INLINE
#endif

// Fonction no_inline exportée.
#define NKENTSEU_NKGUI_API_NO_INLINE NKENTSEU_NKGUI_API NKENTSEU_NO_INLINE

// Fonction exportée à liaison C.
#ifdef __cplusplus
#define NKENTSEU_NKGUI_C_API extern "C" NKENTSEU_NKGUI_API
#else
#define NKENTSEU_NKGUI_C_API NKENTSEU_NKGUI_API
#endif

// -------------------------------------------------------------------------
// SECTION 4 : VALIDATION DES MODES DE BUILD
// -------------------------------------------------------------------------
#if defined(NKENTSEU_NKGUI_BUILD_SHARED_LIB) && defined(NKENTSEU_NKGUI_STATIC_LIB)
#warning "NKGui: NKENTSEU_NKGUI_BUILD_SHARED_LIB et NKENTSEU_NKGUI_STATIC_LIB définis - STATIC_LIB ignoré"
#undef NKENTSEU_NKGUI_STATIC_LIB
#endif


#endif // __NKENTSEU_NKGUI_NKGUIAPI_H__
