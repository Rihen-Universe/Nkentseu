// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUWPWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKUWPWINDOW_H__
// =============================================================================
// NkUWPWindow.h - UWP platform data for NkWindow (data only)
// =============================================================================

#include "NKWindow/Core/NkTypes.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#include <string>

namespace nkentseu {

	/**
	 * @struct NkWindowData
	 * @brief Données natives d'une fenêtre UWP : poignée de la CoreWindow, titre, taille et états visible, plein écran
	 * et externe.
	 */
	struct NkWindowData {
			// CoreWindow or platform equivalent native handle when available.
			void *mNativeWindow = nullptr;
			NkString mTitle;
			NkSurfaceHints mAppliedHints{};
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			bool mVisible = false;
			bool mFullscreen = false;
			bool mExternal = false;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKUWPWINDOW_H__
