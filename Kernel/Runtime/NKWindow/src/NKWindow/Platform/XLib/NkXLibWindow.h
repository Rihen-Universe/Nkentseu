/**
 * @file NkXLibWindow.h
 * @brief Données XLib de la fenêtre (NkWindow) : des données seulement, aucune méthode.
 * @details XLib platform data for NkWindow (data only, no methods)
 *
 *          Pattern aligned with Win32/XCB:
 *          - Native data lives in NkWindow::mData.
 *          - Backend window registry is hidden in .cpp and exposed via helper functions.
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXLIBWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKXLIBWINDOW_H__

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

	/// @brief Données de la fenêtre propres à cette plateforme.
	struct NkWindowData {
			::Display *mDisplay = nullptr; ///< Connexion au serveur X.
			::Window mXid = 0; ///< Identifiant de la fenêtre.
			::Atom mWmDeleteWindow = 0; ///< Atome WM_DELETE_WINDOW de la fenêtre.
			::Window mParentXid = 0; ///< Fenêtre parente ; 0 si la fenêtre est de premier niveau.
			int mScreen = 0; ///< Numéro de l'écran.
			bool mExternal = false; ///< Vrai : fenêtre native fournie par l'application, non créée par NKWindow.
			/// @brief Cible de dépôt de la fenêtre ; nullptr si le dépôt n'est pas activé.
			NkXLibDropTarget *mDropTarget = nullptr;
			NkSurfaceHints mAppliedHints; ///< ← ajout
			XIC mXic = nullptr; ///< (21/10) contexte de saisie (NkXLibInput.h) ; nullptr = repli XLookupString
	};

	/// @brief Backend registry accessors (map lives as static in NkXLibWindow.cpp)
	NkWindow *NkXLibFindWindow(::Window xid);
	/// @brief Inscrit une fenêtre sous son identifiant X.
	/// @param xid Identifiant X.
	/// @param win Fenêtre.
	void NkXLibRegisterWindow(::Window xid, NkWindow *win);
	/// @brief Retire une fenêtre du registre.
	/// @param xid Identifiant X.
	void NkXLibUnregisterWindow(::Window xid);
	/// @brief Dernière fenêtre inscrite.
	/// @return La fenêtre, ou nullptr si aucune n'est inscrite.
	NkWindow *NkXLibGetLastWindow();
	/// @brief Connexion partagée au serveur X.
	/// @return La connexion, ou nullptr avant l'ouverture.
	::Display *NkXLibGetDisplay();

	/// @brief (21/10) Le presse-papiers systeme (CLIPBOARD, NkXLibClipboard.h) : le texte que NKWindow
	/// POSSEDE (sert les SelectionRequest de la boucle d'evenements) et les atomes du protocole.
	NkString &NkXLibTextOwned();
	/// @brief Atomes du presse-papiers pour une connexion.
	/// @param d Connexion au serveur X.
	/// @return Les atomes, recréés quand la connexion change.
	const xlibpp::NkPpAtoms &NkXLibPpAtoms(::Display *d);
	// (21/10) La methode de saisie d'Xlib (une par connexion ; nullptr si aucune).
	XIM NkXLibIm(::Display *d);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XLIB

#endif // __NKENTSEU_NKWINDOW_NKXLIBWINDOW_H__
