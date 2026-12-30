// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

// =============================================================================
// NkCocoa.h
// Point d'entrée macOS Cocoa — côté C++ PUR.
//
// Tout l'Objective-C (NSApplication, délégué, boucle) vit dans NkCocoaMain.mm
// (compilé par NKWindow) : ce header, inclus par le main.cpp C++ de chaque
// application, ne fait que définir main() et déléguer à NkCocoaRunApp.
// L'ancienne version définissait le délégué ObjC ICI même → Foundation dans
// une unité C++ = mur d'erreurs (révélé par la première CI macOS, 2026-08-11).
// =============================================================================

/**
 * @file NkCocoa.h
 * @brief Point d'entrée macOS Cocoa, côté C++ pur : définit main() et délègue à NkCocoaRunApp.
 * @ingroup NKWindow
 * @note Tout l'Objective-C (NSApplication, délégué, boucle) vit dans NkCocoaMain.mm, compilé par NKWindow : ce header,
 * inclus par le main.cpp de chaque application, ne contient aucun type Foundation (l'ancienne version définissait le
 * délégué ici et donnait un mur d'erreurs en C++).
 */

#include "NKWindow/Core/NkEntry.h"

#ifndef NK_APP_NAME
#define NK_APP_NAME "cocoa_app"
#endif

namespace nkentseu {
	// Implémentée dans EntryPoints/NkCocoaMain.mm (Objective-C++).
	/**
	 * @fn NkCocoaRunApp
	 * @brief Lance l'application Cocoa : crée NSApplication, son délégué et la boucle, puis appelle nkmain().
	 * @param argc Nombre d'arguments.
	 * @param argv Arguments du processus.
	 * @param appName Nom de l'application (NK_APP_NAME).
	 * @return Le code de sortie du programme.
	 * @note Implémentée dans EntryPoints/NkCocoaMain.mm (Objective-C++).
	 */
	int NkCocoaRunApp(int argc, const char **argv, const char *appName);
} // namespace nkentseu

/**
 * @fn main
 * @brief Point d'entrée du processus macOS : délègue à NkCocoaRunApp avec NK_APP_NAME.
 * @param argc Nombre d'arguments.
 * @param argv Arguments du processus.
 * @return Le code de sortie du programme.
 */
int main(int argc, const char *argv[]) {
	return nkentseu::NkCocoaRunApp(argc, argv, NK_APP_NAME);
}
