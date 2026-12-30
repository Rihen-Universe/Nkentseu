// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKMAIN_H__
#define __NKENTSEU_NKWINDOW_NKMAIN_H__

// =============================================================================
// NkMain.h
// Inclut automatiquement le point d'entrÃ©e natif de la plateforme courante.
//
// Ã€ inclure UNE SEULE FOIS dans le fichier source qui implÃ©mente nkmain().
//
// Exemple :
//   #include <NkentseuWindow/Core/NkMain.h>
//
//   static void ConfigureAppData(nkentseu::NkAppData& d) {
//       d.appName = "MyApp";
//       d.enableEventLogging = true;
//   }
//   NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)
//
//   // ou en une macro (1 paramètre):
//   nkentseu::NkAppData appData{};
//   appData.appName = "MyApp";
//   appData.enableEventLogging = true;
//   NKENTSEU_DEFINE_APP_DATA(appData)
//
//   int nkmain(const nkentseu::NkEntryState& state) {
//       nkentseu::NkWindowConfig cfg;
//       cfg.title = "Hello NK";
//       // ...
//       return 0;
//   }
// =============================================================================

/**
 * @file NkMain.h
 * @brief Inclut le point d'entrée natif de la plateforme courante.
 * @ingroup NKWindow
 * @note À inclure UNE SEULE FOIS, dans le fichier qui définit nkmain().
 */

#include "NKPlatform/NkPlatformDetect.h"
#include "NkEntry.h"

#if defined(NKENTSEU_PLATFORM_UWP)
#include "NKWindow/EntryPoints/NkUWP.h"

#elif defined(NKENTSEU_PLATFORM_XBOX)
#include "NKWindow/EntryPoints/NkXbox.h"

#elif defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKWindow/EntryPoints/NkWindowsDesktop.h"

#elif defined(NKENTSEU_PLATFORM_MACOS)
#include "NKWindow/EntryPoints/NkCocoa.h"

#elif defined(NKENTSEU_PLATFORM_IOS)
#include "NKWindow/EntryPoints/NkAppleMobile.h"

#elif defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY)
#include "NKWindow/EntryPoints/NkNoob.h"

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
#include "NKWindow/EntryPoints/NkWayland.h"

#elif defined(NKENTSEU_WINDOWING_XCB)
#include "NKWindow/EntryPoints/NkXCB.h"

#elif defined(NKENTSEU_WINDOWING_XLIB)
#include "NKWindow/EntryPoints/NkXLib.h"

#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include "NKWindow/EntryPoints/NkAndroid.h"

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include "NKWindow/EntryPoints/NkEmscripten.h"

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
#include "NKWindow/EntryPoints/NkHarmonyOS.h"

#else
#include "NKWindow/EntryPoints/NkNoob.h"
#endif

#endif // __NKENTSEU_NKWINDOW_NKMAIN_H__
