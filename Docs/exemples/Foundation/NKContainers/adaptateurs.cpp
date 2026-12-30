/**
 * @file adaptateurs.cpp
 * @brief Exemple de la documentation (NKContainers) : NkStack (pile), NkQueue (file) et NkPriorityQueue (file de priorité).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à adaptateurs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Adapters/NkStack.h"
#include "NKContainers/Adapters/NkQueue.h"
#include "NKContainers/Associative/NkPriorityQueue.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// [extrait:pile]
	// Une pile : le dernier arrivé est le premier sorti.
	NkStack<nk_int32> pile;
	pile.Push(1);
	pile.Push(2);
	pile.Push(3);
	NkPrintln("sommet : {}, taille : {}", pile.Top(), pile.Size());
	while (!pile.Empty()) {
		NkPrintln("  dépile {}", pile.Top());
		pile.Pop();  // Pop retire le sommet et ne rend rien
	}
	// [/extrait]

	// [extrait:file]
	// Une file : le premier arrivé est le premier sorti.
	NkQueue<nk_int32> file;
	file.Push(10);
	file.Push(20);
	file.Push(30);
	NkPrintln("devant : {}, derrière : {}", file.Front(), file.Back());
	while (!file.Empty()) {
		NkPrintln("  sert {}", file.Front());
		file.Pop();
	}
	// [/extrait]

	// [extrait:priorite]
	// Une file de priorité : Top donne toujours le plus GRAND élément.
	NkPriorityQueue<nk_int32> priorite;
	priorite.Push(5);
	priorite.Push(42);
	priorite.Push(17);
	priorite.Push(8);
	NkString ordre;
	while (!priorite.Empty()) {
		ordre += NkFormat("{} ", priorite.Top());
		priorite.Pop();
	}
	NkPrintln("ordre de sortie : {}", ordre);
	// [/extrait]

	return 0;
}
