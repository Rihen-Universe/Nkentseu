// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkXLibEventSystem.h
 * @brief Données XLib du système d'événements (NkEventSystem).
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXLIBEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKXLIBEVENTSYSTEM_H__
// =============================================================================
// NkXLibEventSystem.h - XLib platform data for NkEventSystem
//
// Pattern aligned with Win32 header:
// - platform-specific event state is owned by NkEventSystem::mData.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XLIB)

#include "NKWindow/Core/NkTypes.h"
#include <X11/Xlib.h>

namespace nkentseu {

	struct NkEventSystemData {
			::Display *mDisplay = nullptr;
			int32 mPrevMouseX = 0;
			int32 mPrevMouseY = 0;
			bool mInitialized = false;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XLIB

#endif // __NKENTSEU_NKWINDOW_NKXLIBEVENTSYSTEM_H__
