/**
 * @file grille.cpp
 * @brief Exemple de la documentation (NKNavigation) : le plus court chemin sur une grille de cases (NkGridPath).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à grille.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKNavigation/NkGridPath.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::nav;

// Dessine la grille : '#' une case bloquée, '*' une case du chemin, '.' une case libre.
static void Dessiner(const NkGridPath &grille, const NkVector<NkGridCell> &chemin) {
	for (int32 y = 0; y < grille.Height(); ++y) {
		char ligne[32] = {};
		for (int32 x = 0; x < grille.Width() && x < 31; ++x) {
			ligne[x] = grille.IsBlocked(x, y) ? '#' : '.';
			for (usize i = 0; i < chemin.Size(); ++i) {
				if (chemin[i].x == x && chemin[i].y == y) {
					ligne[x] = '*';
				}
			}
		}
		NkPrintln("  {}", static_cast<const char *>(ligne));
	}
}

// Écrit les cases d'un chemin sur une ligne : (x,y) (x,y) ...
static void Lister(const char *titre, const NkVector<NkGridCell> &chemin) {
	NkPrint("{} ({} cases) :", titre, chemin.Size());
	for (usize i = 0; i < chemin.Size(); ++i) {
		NkPrint(" ({},{})", chemin[i].x, chemin[i].y);
	}
	NkPrintln("");
}

int main() {
	// [extrait:grille]
	// Une grille de 8 colonnes et 5 lignes, toutes libres, puis un mur en x = 3, de y = 0 à y = 3.
	NkGridPath grille;
	grille.Init(8, 5);
	for (int32 y = 0; y <= 3; ++y) {
		grille.SetBlocked(3, y, true);
	}
	NkPrintln("grille : {} x {}", grille.Width(), grille.Height());
	NkPrintln("la case (3, 0) est bloquée : {}", grille.IsBlocked(3, 0) ? "oui" : "non");
	NkPrintln("la case (9, 0), hors de la grille, compte comme bloquée : {}", grille.IsBlocked(9, 0) ? "oui" : "non");
	// [/extrait]

	// [extrait:chemin]
	// Le plus court chemin, sans lissage : un pas à la fois vers l'un des 4 voisins.
	NkVector<NkGridCell> brut;
	const bool trouve = grille.FindPath(0, 0, 7, 0, brut, false);
	NkPrintln("chemin trouvé : {}", trouve ? "oui" : "non");
	Lister("brut", brut);
	Dessiner(grille, brut);
	// [/extrait]

	// [extrait:lisse]
	// Le même chemin, lissé : seuls restent les points d'où l'on voit le suivant en ligne droite.
	NkVector<NkGridCell> lisse;
	grille.FindPath(0, 0, 7, 0, lisse);
	Lister("lissé", lisse);
	// [/extrait]

	// [extrait:ligne_de_vue]
	NkPrintln("ligne de vue (0,0) -> (7,0) : {}", grille.LineOfSight(0, 0, 7, 0) ? "dégagée" : "coupée par le mur");
	NkPrintln("ligne de vue (0,4) -> (7,4) : {}", grille.LineOfSight(0, 4, 7, 4) ? "dégagée" : "coupée par le mur");
	// [/extrait]

	// [extrait:echec]
	// Le mur ferme maintenant toute la colonne : il n'y a plus de chemin, et la liste revient vide.
	grille.SetBlocked(3, 4, true);
	NkVector<NkGridCell> aucun;
	const bool encore = grille.FindPath(0, 0, 7, 0, aucun);
	NkPrintln("mur complet : chemin trouvé : {}, {} case(s)", encore ? "oui" : "non", aucun.Size());
	// [/extrait]

	return 0;
}
