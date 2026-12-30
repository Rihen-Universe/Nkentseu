// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWindowClipboard.cpp : Presse-papiers : FALLBACK multiplateforme.
//   Win32 fournit la vraie implementation OS (CF_UNICODETEXT) dans
//   Platform/Win32/NkWin32Window.cpp ; ce fichier (compile sur TOUTES les
//   plateformes via Core/**.cpp) fournit un presse-papiers INTERNE a
//   l'application pour les plateformes sans implementation OS dediee
//   (Linux/X11/Wayland, macOS, etc.) -> copier/coller intra-app fonctionne
//   partout. TODO : presse-papiers OS reel par plateforme (X11 CLIPBOARD,
//   NSPasteboard, wl_data_device...).
// =============================================================================
#include "NKWindow/Core/NkWindow.h"

// Guard elargi (2026-08-11) : `!defined(_WIN32)` excluait AUSSI UWP et Xbox,
// qui n'ont pas l'implementation desktop de NkWin32Window.cpp -> symboles
// manquants au link. Meme expression que NkWindowCursor.cpp : seul le desktop
// Win32 a sa vraie implementation OS, tout le reste recoit ce fallback.
// (21/10) le dorsal XLib (le defaut sous Linux) a maintenant le VRAI presse-papiers d'X11
// (Platform/XLib/NkXLibWindow.cpp, NkXLibClipboard.h) : ce repli ne le concerne plus.
#if !(defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)) &&    \
	!(defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XLIB))

namespace nkentseu {

	// Presse-papiers interne (process-global) : partage par toutes les fenetres.
	static NkString &NkInternalClipboard() {
		static NkString s_clip;
		return s_clip;
	}

	void NkWindow::SetClipboardText(const NkString &text) {
		NkInternalClipboard() = text;
	}

	NkString NkWindow::GetClipboardText() const {
		return NkInternalClipboard();
	}

	bool NkWindow::GetClipboardImage(NkVector<uint8> &, int32 &w, int32 &h, NkString &reason) const {
		w = h = 0;
		reason = NkString("presse-papiers image non pris en charge sur cette plateforme (seul Win32 le lit)");
		return false;
	}

} // namespace nkentseu

#endif // !(desktop Win32)
