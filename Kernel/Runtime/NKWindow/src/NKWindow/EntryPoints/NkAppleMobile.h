// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

// =============================================================================
// NkAppleMobile.h
// Point d'entrée iOS / tvOS / visionOS — côté C++ PUR.
//
// Tout l'Objective-C (UIApplication, délégué) vit dans NkAppleMobileMain.mm
// (compilé par NKWindow) : ce header, inclus par le main.cpp C++ de chaque
// application, ne fait que définir main() et déléguer. L'ancienne version
// définissait le délégué UIKit ICI même → Foundation dans une unité C++ =
// mur d'erreurs (révélé par le premier probe iOS en CI, 2026-08-11).
// =============================================================================

/**
 * @file NkAppleMobile.h
 * @brief Point d'entrée iOS, tvOS et visionOS, côté C++ pur : définit main() et délègue à NkAppleMobileRunApp.
 * @ingroup NKWindow
 * @note Tout l'Objective-C (UIApplication, délégué) vit dans NkAppleMobileMain.mm, compilé par NKWindow ; le nom
 * d'application par défaut NK_APP_NAME est générique ("ios_app").
 */

#include "NKWindow/Core/NkEntry.h"

// TARGET_OS_* : indisponibles en C++ pur sans TargetConditionals — le nom
// d'app par défaut se décide côté .mm si besoin ; ici un défaut générique.
#ifndef NK_APP_NAME
#define NK_APP_NAME "ios_app"
#endif

namespace nkentseu {
	// Implémentée dans EntryPoints/NkAppleMobileMain.mm (Objective-C++).
	/**
	 * @fn NkAppleMobileRunApp
	 * @brief Lance l'application UIKit : crée UIApplication et son délégué, puis appelle nkmain().
	 * @param argc Nombre d'arguments.
	 * @param argv Arguments du processus.
	 * @param appName Nom de l'application (NK_APP_NAME).
	 * @return Le code de sortie du programme.
	 * @note Implémentée dans EntryPoints/NkAppleMobileMain.mm (Objective-C++).
	 */
	int NkAppleMobileRunApp(int argc, char **argv, const char *appName);
} // namespace nkentseu

/**
 * @fn main
 * @brief Point d'entrée du processus iOS, tvOS ou visionOS : délègue à NkAppleMobileRunApp avec NK_APP_NAME.
 * @param argc Nombre d'arguments.
 * @param argv Arguments du processus.
 * @return Le code de sortie du programme.
 */
int main(int argc, char *argv[]) {
	return nkentseu::NkAppleMobileRunApp(argc, argv, NK_APP_NAME);
}
