// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkUWPWindow.h - UWP platform data for NkWindow (data only)
// =============================================================================

#include "NKWindow/Core/NkTypes.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#include <string>

namespace nkentseu {

	/**
	 * @struct NkWindowData
	 * @brief Données natives d'une fenêtre UWP : poignée de la CoreWindow, titre, taille et états visible, plein écran et externe.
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
