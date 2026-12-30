/**
 * @file NkXCBWindow.h
 * @brief Données XCB de la fenêtre (NkWindow) : des données seulement.
 * @details XCB platform data for NkWindow (data only)
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXCBWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKXCBWINDOW_H__

#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/Core/NkSurfaceHint.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XCB)

#include <xcb/xcb.h>
#include <xcb/xproto.h>
#include <xcb/randr.h>
#include <xcb/xfixes.h>
// xcb/xkb.h nomme un champ de structure « explicit », mot-clé du C++.
// On le renomme le temps de l'inclusion, pour éviter l'erreur de compilation.
#define explicit explicit_xkb_workaround
#include <xcb/xkb.h>
#undef explicit
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-x11.h>
#include <unordered_map>

namespace nkentseu {

	class NkWindow;
	class NkXCBDropTarget;

	/// @brief Données de la fenêtre propres à cette plateforme.
	struct NkWindowData {
			xcb_connection_t *mConnection = nullptr; ///< Connexion au serveur X.
			xcb_screen_t *mScreen = nullptr; ///< Écran de la fenêtre.
			xcb_window_t mWindow = 0; ///< Identifiant de la fenêtre.
			xcb_window_t mParentWindow = 0; ///< Fenêtre parente ; 0 si la fenêtre est de premier niveau.
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.
			xcb_colormap_t mColormap = 0; ///< Table de couleurs de la fenêtre.
			xcb_cursor_t mHiddenCursor = 0; ///< Curseur vide, pour masquer la souris.
			bool mExternal = false; ///< Vrai : fenêtre native fournie par l'application, non créée par NKWindow.
			/// @brief Cible de dépôt de la fenêtre ; nullptr si le dépôt n'est pas activé.
			NkXCBDropTarget *mDropTarget = nullptr;

			/// @brief Pour le suivi des événements
			bool mIsMapped = false;
			bool mMouseInWindow = false; ///< Vrai si la souris est dans la fenêtre.
			/// @brief Réservé au mouvement brut de la souris : aucun code ne le lit aujourd'hui.
			bool mRawMouseMotion = false;
			// etc.
	};

	/// @brief Registre backend XCB : accès via fonctions, la map est static dans le .cpp
	NkWindow *NkXCBFindWindow(xcb_window_t xid);
	/// @brief Inscrit une fenêtre sous son identifiant X.
	/// @param xid Identifiant X.
	/// @param win Fenêtre.
	void NkXCBRegisterWindow(xcb_window_t xid, NkWindow *win);
	/// @brief Retire une fenêtre du registre.
	/// @param xid Identifiant X.
	void NkXCBUnregisterWindow(xcb_window_t xid);
	/// @brief Une fenêtre quelconque du registre, pour les événements globaux.
	/// @return La fenêtre, ou nullptr si aucune n'est inscrite.
	NkWindow *NkXCBGetAnyWindow(); // une fenetre quelconque (events globaux : display, etc.)
	/// @brief Connexion partagée au serveur X.
	/// @return La connexion, ou nullptr avant l'ouverture.
	xcb_connection_t *NkXCBGetConnection();
	/// @brief Écran par défaut de la connexion.
	/// @return L'écran, ou nullptr avant l'ouverture.
	xcb_screen_t *NkXCBGetScreen();
	/// @brief Atome WM_DELETE_WINDOW.
	/// @return L'atome.
	xcb_atom_t NkXCBGetWmDeleteWindowAtom();
	/// @brief Atome WM_PROTOCOLS.
	/// @return L'atome.
	xcb_atom_t NkXCBGetWmProtocolsAtom();

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XCB

#endif // __NKENTSEU_NKWINDOW_NKXCBWINDOW_H__
