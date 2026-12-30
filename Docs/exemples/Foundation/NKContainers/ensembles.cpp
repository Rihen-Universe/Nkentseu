/**
 * @file ensembles.cpp
 * @brief Exemple de la documentation (NKContainers) : NkSet, un ensemble sans doublons, trié.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à ensembles.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Associative/NkSet.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// [extrait:ensemble]
	NkSet<nk_int32> ensemble;
	NkPrintln("Insert(5) : {}", ensemble.Insert(5) ? "ajouté" : "déjà là");
	NkPrintln("Insert(2) : {}", ensemble.Insert(2) ? "ajouté" : "déjà là");
	NkPrintln("Insert(8) : {}", ensemble.Insert(8) ? "ajouté" : "déjà là");
	NkPrintln("Insert(5) : {}", ensemble.Insert(5) ? "ajouté" : "déjà là");  // un doublon est refusé
	NkPrintln("taille : {}", ensemble.Size());
	// [/extrait]

	// [extrait:parcours]
	// Le parcours donne les éléments dans l'ordre croissant.
	NkString texte;
	for (nk_int32 valeur : ensemble) {
		texte += NkFormat("{} ", valeur);
	}
	NkPrintln("éléments : {}", texte);
	// [/extrait]

	// [extrait:tester]
	NkPrintln("Contains(2) : {}", ensemble.Contains(2) ? "oui" : "non");
	NkPrintln("Contains(3) : {}", ensemble.Contains(3) ? "oui" : "non");
	NkPrintln("Erase(2) : {}", ensemble.Erase(2) ? "retiré" : "absent");
	NkPrintln("Erase(2) encore : {}", ensemble.Erase(2) ? "retiré" : "absent");
	NkPrintln("taille : {}", ensemble.Size());
	// [/extrait]

	return 0;
}
