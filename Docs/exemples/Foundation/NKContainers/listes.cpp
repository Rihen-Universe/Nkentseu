/**
 * @file listes.cpp
 * @brief Exemple de la documentation (NKContainers) : NkList, NkDoubleList et NkDeque.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à listes.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Sequential/NkList.h"
#include "NKContainers/Sequential/NkDoubleList.h"
#include "NKContainers/Sequential/NkDeque.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// [extrait:liste]
	// NkList : une liste simplement chaînée. Ajouts et retraits rapides au début et à la fin.
	NkList<nk_int32> liste;
	liste.PushBack(2);
	liste.PushBack(3);
	liste.PushFront(1);
	NkPrintln("NkList : taille {}, premier {}, dernier {}", liste.Size(), liste.Front(), liste.Back());
	NkString texte;
	for (nk_int32 valeur : liste) {
		texte += NkFormat("{} ", valeur);
	}
	NkPrintln("parcours : {}", texte);
	liste.Reverse();  // inverse l'ordre
	NkPrintln("après Reverse : premier {}, dernier {}", liste.Front(), liste.Back());
	liste.PopFront();
	NkPrintln("après PopFront : premier {}, taille {}", liste.Front(), liste.Size());
	// [/extrait]

	// [extrait:doubleliste]
	// NkDoubleList : une liste doublement chaînée. On peut aussi insérer et retirer au milieu.
	NkDoubleList<nk_int32> double_liste;
	double_liste.PushBack(10);
	double_liste.PushBack(30);
	NkDoubleList<nk_int32>::Iterator milieu = double_liste.begin();
	++milieu;  // pointe sur le 30
	double_liste.Insert(milieu, 20);  // insère le 20 avant le 30
	NkString resultat;
	for (nk_int32 valeur : double_liste) {
		resultat += NkFormat("{} ", valeur);
	}
	NkPrintln("NkDoubleList après Insert : {}", resultat);
	// [/extrait]

	// [extrait:deque]
	// NkDeque : ajouts aux deux bouts ET accès par numéro.
	NkDeque<nk_int32> deque;
	deque.PushBack(2);
	deque.PushBack(3);
	deque.PushFront(1);
	NkPrintln("NkDeque : taille {}, deque[0] = {}, deque[2] = {}", deque.Size(), deque[0], deque[2]);
	deque.PopBack();
	deque.PopFront();
	NkPrintln("après PopBack et PopFront : taille {}, reste {}", deque.Size(), deque[0]);
	// [/extrait]

	return 0;
}
