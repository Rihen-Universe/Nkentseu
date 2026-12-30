/**
 * @file place.cpp
 * @brief Exemple de la documentation (NKWindow) : la place retenue d'une fenêtre et la garde qui la ramène à l'écran.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à place.attendu.
 *        Aucune fenêtre n'est ouverte : NkPlaceRestore est une fonction pure, on lui donne des écrans simulés.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/Core/NkWindowPlace.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:ecran]
// Un écran simulé : son nom, son rectangle et sa zone de travail (nulle : le rectangle entier).
static NkPlaceScreen Ecran(const char *name, int32 x, int32 width, int32 height, bool main) {
	NkPlaceScreen s;
	int i = 0;
	for (; name[i] != 0 && i < 63; ++i)
		s.name[i] = name[i];
	s.name[i] = 0;
	s.x = x;
	s.width = width;
	s.height = height;
	s.main = main;
	return s;
}
// [/extrait]

int main() {
	// [extrait:restaurer]
	const NkPlaceScreen deux[2] = {Ecran("A", 0, 1920, 1080, true), Ecran("B", 1920, 1920, 1080, false)};
	const NkPlaceScreen un[1] = {Ecran("A", 0, 1920, 1080, true)};

	NkPlaceWindow retenue;
	retenue.valid = true;
	retenue.screen[0] = 'B';
	retenue.ex = 2000;
	retenue.ey = 100;
	retenue.ewidth = 800;
	retenue.eheight = 600;
	retenue.x = 2000;
	retenue.y = 100;
	retenue.width = 800;
	retenue.height = 600;

	NkPlaceWindow rendue;
	// L'écran B est branché et la fenêtre y tient : la place est rendue telle quelle.
	NkPrintln("deux écrans : {}", NkPlaceVerdictName(NkPlaceRestore(retenue, deux, 2, rendue)));
	// L'écran B n'existe plus : la fenêtre revient sur l'écran principal.
	NkPlaceVerdict v = NkPlaceRestore(retenue, un, 1, rendue);
	NkPrintln("un seul écran : {}, x = {}", NkPlaceVerdictName(v), rendue.x);
	// [/extrait]

	// [extrait:fichier]
	// Le texte de la place (le fichier .place) se relit à l'identique.
	NkPlaceWindow relue;
	const bool ok = NkPlaceRead(NkPlaceWrite(retenue).CStr(), relue);
	NkPrintln("relecture : {}, x = {}, largeur = {}", ok ? "oui" : "non", relue.x, relue.width);
	// [/extrait]
	return 0;
}
