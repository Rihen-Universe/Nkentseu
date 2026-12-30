/**
 * @file NkXCBEventSystem.h
 * @brief Données XCB du système d'événements (NkEventSystem).
 * @details XCB platform data for NkEventSystem
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXCBEVENTSYSTEM_H__
#define __NKENTSEU_NKWINDOW_NKXCBEVENTSYSTEM_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XCB)

#include <xcb/xcb.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-x11.h>

namespace nkentseu {

	/// @brief Données du système d'événements propres à cette plateforme.
	struct NkEventSystemData {
			xcb_connection_t *mConnection = nullptr; ///< Connexion au serveur X.
			int mDefaultScreen = 0; ///< Numéro de l'écran par défaut.
			bool mInitialized = false; ///< Vrai une fois le système d'événements initialisé.
			// Pour XKB (libxkbcommon-x11)
			struct xkb_context *mXkbContext = nullptr;
			struct xkb_keymap *mXkbKeymap = nullptr;
			struct xkb_state *mXkbState = nullptr;

			/// @brief Libère l'état, la table et le contexte du clavier.
			~NkEventSystemData() {
				if (mXkbState) {
					xkb_state_unref(mXkbState);
					mXkbState = nullptr;
				}
				if (mXkbKeymap) {
					xkb_keymap_unref(mXkbKeymap);
					mXkbKeymap = nullptr;
				}
				if (mXkbContext) {
					xkb_context_unref(mXkbContext);
					mXkbContext = nullptr;
				}
			}
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XCB

#endif // __NKENTSEU_NKWINDOW_NKXCBEVENTSYSTEM_H__
