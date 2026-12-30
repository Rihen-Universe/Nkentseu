// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkEmscriptenEventSystem.h
 * @brief Données WASM (Emscripten) du système d'événements (NkEventSystem).
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKEMSCRIPTENEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKEMSCRIPTENEVENTSYSTEM_H__
// =============================================================================
// NkEmscriptenEventSystem.h â€” WASM/Emscripten platform data for NkEventSystem
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)

namespace nkentseu {

	struct NkEventSystemData {
			// Emscripten callbacks are registered globally in Init()
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_EMSCRIPTEN || __EMSCRIPTEN__

#endif // __NKENTSEU_NKWINDOW_NKEMSCRIPTENEVENTSYSTEM_H__
