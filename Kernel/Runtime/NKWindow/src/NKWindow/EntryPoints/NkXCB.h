// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

// =============================================================================
// NkXCB.h
// Point d'entrée Linux XCB.
// =============================================================================

/**
 * @file NkXCB.h
 * @brief Point d'entrée Linux XCB : ouvre la connexion XCB, démarre le runtime, appelle nkmain() puis ferme la
 * connexion.
 * @ingroup NKWindow
 * @note La connexion et l'écran sont transmis par NkEntryState ; NkXCBWindow.cpp les gère ensuite.
 */

#include "NKWindow/Core/NkEntry.h"

#if defined(NKENTSEU_WINDOWING_XCB)

#include <xcb/xcb.h>
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include <cstdlib>

#ifndef NK_APP_NAME
#define NK_APP_NAME "xcb_app"
#endif

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {
	NkEntryState *gState = nullptr;
}

/**
 * @brief Point d'entrée du processus : se connecte à XCB, trouve l'écran, démarre le runtime, appelle nkmain() puis
 * arrête le runtime et se déconnecte.
 * @param argc Nombre d'arguments.
 * @param argv Arguments du processus.
 * @return Le code rendu par nkmain(), 1 si la connexion XCB échoue, -1 si le runtime n'a pas démarré.
 */
int main(int argc, char *argv[]) {
	// --- Connexion XCB ---
	int screenNum = 0;
	xcb_connection_t *conn = xcb_connect(nullptr, &screenNum);
	if (xcb_connection_has_error(conn)) {
		xcb_disconnect(conn);
		return 1;
	}

	const xcb_setup_t *setup = xcb_get_setup(conn);
	xcb_screen_iterator_t it = xcb_setup_roots_iterator(setup);
	for (int i = 0; i < screenNum; ++i, xcb_screen_next(&it)) {
	}

	// Connection is passed via NkEntryState; NkXCBWindow.cpp manages it from there
	nkentseu::NkVector<nkentseu::NkString> args;
	for (int i = 0; i < argc; ++i)
		args.PushBack(nkentseu::NkString(argv[i]));

	if (!nkentseu::NkEntryRuntimeInit(NK_APP_NAME)) {
		xcb_disconnect(conn);
		return -1;
	}

	nkentseu::NkEntryState state(conn, it.data, args);
	nkentseu::NkApplyEntryAppName(state, NK_APP_NAME);
	nkentseu::gState = &state;

	int result = nkmain(state);

	nkentseu::gState = nullptr;
	nkentseu::NkEntryRuntimeShutdown(true);
	xcb_disconnect(conn);
	return result;
}

#endif // NKENTSEU_WINDOWING_XCB
