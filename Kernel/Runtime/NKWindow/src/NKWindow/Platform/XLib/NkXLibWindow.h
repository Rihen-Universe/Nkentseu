// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkXLibWindow.h
 * @brief Données XLib de la fenêtre (NkWindow) : des données seulement, aucune méthode.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXLIBWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKXLIBWINDOW_H__
// =============================================================================
// NkXLibWindow.h - XLib platform data for NkWindow (data only, no methods)
//
// Pattern aligned with Win32/XCB:
// - Native data lives in NkWindow::mData.
// - Backend window registry is hidden in .cpp and exposed via helper functions.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XLIB)

#include <X11/Xlib.h>
#include "NKContainers/String/NkString.h"			// (21/10) le texte du presse-papiers
#include "NKWindow/Platform/XLib/NkXLibClipboard.h" // (21/10) CLIPBOARD
#include "NKWindow/Platform/XLib/NkXLibInput.h"		// (21/10) accents, touches mortes (XIM)

namespace nkentseu {

	class NkWindow;
	class NkXLibDropTarget;

	struct NkWindowData {
			::Display *mDisplay = nullptr;
			::Window mXid = 0;
			::Atom mWmDeleteWindow = 0;
			::Window mParentXid = 0;
			int mScreen = 0;
			bool mExternal = false;
			NkXLibDropTarget *mDropTarget = nullptr;
			NkSurfaceHints mAppliedHints; // ← ajout
			XIC mXic = nullptr; ///< (21/10) contexte de saisie (NkXLibInput.h) ; nullptr = repli XLookupString
	};

	// Backend registry accessors (map lives as static in NkXLibWindow.cpp)
	NkWindow *NkXLibFindWindow(::Window xid);
	void NkXLibRegisterWindow(::Window xid, NkWindow *win);
	void NkXLibUnregisterWindow(::Window xid);
	NkWindow *NkXLibGetLastWindow();
	::Display *NkXLibGetDisplay();

	// (21/10) Le presse-papiers systeme (CLIPBOARD, NkXLibClipboard.h) : le texte que NKWindow
	// POSSEDE (sert les SelectionRequest de la boucle d'evenements) et les atomes du protocole.
	NkString &NkXLibTextOwned();
	const xlibpp::NkPpAtoms &NkXLibPpAtoms(::Display *d);
	// (21/10) La methode de saisie d'Xlib (une par connexion ; nullptr si aucune).
	XIM NkXLibIm(::Display *d);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XLIB

#endif // __NKENTSEU_NKWINDOW_NKXLIBWINDOW_H__
