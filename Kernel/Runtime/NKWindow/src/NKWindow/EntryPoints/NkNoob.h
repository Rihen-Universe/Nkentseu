// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// =============================================================================
// NkNoob.h — Point d'entrée générique (headless, tests, inconnu)
// =============================================================================

/**
 * @file NkNoob.h
 * @brief Point d'entrée générique (sans fenêtre, tests, plateforme inconnue) : démarre le runtime, appelle nkmain()
 * puis l'arrête.
 * @ingroup NKWindow
 */

#include "NKWindow/Core/NkEntry.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

#ifndef NK_APP_NAME
#define NK_APP_NAME "noop_app"
#endif

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {
	NkEntryState *gState = nullptr;
}

/**
 * @fn main
 * @brief Point d'entrée du processus : range les arguments dans NkEntryState, démarre le runtime (NkEntryRuntimeInit),
 * appelle nkmain() puis arrête le runtime.
 * @param argc Nombre d'arguments.
 * @param argv Arguments du processus.
 * @return Le code rendu par nkmain(), ou -1 si le runtime n'a pas démarré.
 */
int main(int argc, char *argv[]) {
	nkentseu::NkVector<nkentseu::NkString> args;
	for (int i = 0; i < argc; ++i)
		args.PushBack(nkentseu::NkString(argv[i]));

	if (!nkentseu::NkEntryRuntimeInit(NK_APP_NAME)) {
		return -1;
	}

	nkentseu::NkEntryState state(args);
	nkentseu::NkApplyEntryAppName(state, NK_APP_NAME);
	nkentseu::gState = &state;

	int result = nkmain(state);

	nkentseu::gState = nullptr;
	nkentseu::NkEntryRuntimeShutdown(true);
	return result;
}
