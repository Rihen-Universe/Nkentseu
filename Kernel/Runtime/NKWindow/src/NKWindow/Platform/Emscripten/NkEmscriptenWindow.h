// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkEmscriptenWindow.h
 * @brief Données WASM (Emscripten) de la fenêtre (NkWindow) : des données seulement.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKEMSCRIPTENWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKEMSCRIPTENWINDOW_H__
// =============================================================================
// NkEmscriptenWindow.h â€” WASM/Emscripten platform data for NkWindow (data only)
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKEvent/NkWindowId.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN) || defined(__EMSCRIPTEN__)

#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	class NkWindow;
	class NkEmscriptenDropTarget;

	struct NkWindowData {
			NkString mCanvasId = "#canvas";
			NkEmscriptenDropTarget *mDropTarget = nullptr;
			NkSurfaceHints mAppliedHints{};
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			uint32 mPrevWidth = 0;
			uint32 mPrevHeight = 0;
			bool mVisible = true;
			bool mFullscreen = false;
			bool mExternal = false;
	};

	NkWindow *NkEmscriptenFindWindowById(NkWindowId id);
	NkVector<NkWindow *> NkEmscriptenGetWindowsSnapshot();
	NkWindow *NkEmscriptenGetLastWindow();
	void NkEmscriptenRegisterWindow(NkWindow *window);
	void NkEmscriptenUnregisterWindow(NkWindow *window);
	NkWindowId NkEmscriptenGetActiveWindowId();
	void NkEmscriptenSetActiveWindowId(NkWindowId id);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_EMSCRIPTEN || __EMSCRIPTEN__

#endif // __NKENTSEU_NKWINDOW_NKEMSCRIPTENWINDOW_H__
