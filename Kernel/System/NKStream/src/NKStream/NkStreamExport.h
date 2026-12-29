// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkStreamExport.h
// =============================================================================
// Description :
//   Macro d'export et d'import de NKStream.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKSTREAM_NKSTREAMEXPORT_H__
#define __NKENTSEU_NKSTREAM_NKSTREAMEXPORT_H__

/**
 * @file NkStreamExport.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La macro d'export de NKStream, NKSTREAM_API : exportée quand on construit la bibliothèque partagée
 *        (NKSTREAM_SHARED et NKSTREAM_BUILD), importée sous Windows quand on l'emploie, vide en bibliothèque statique.
 * @ingroup NKStream
 */

// =============================================================================
// NkStreamExport.h — Macros d'export/import pour NKStream
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKCore/NkTypes.h"

#if defined(NKSTREAM_SHARED)
#if defined(NKSTREAM_BUILD)
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#define NKSTREAM_API __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define NKSTREAM_API __attribute__((visibility("default")))
#else
#define NKSTREAM_API
#endif
#else
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#define NKSTREAM_API __declspec(dllimport)
#else
#define NKSTREAM_API
#endif
#endif
#else
#define NKSTREAM_API
#endif

#endif // __NKENTSEU_NKSTREAM_NKSTREAMEXPORT_H__
