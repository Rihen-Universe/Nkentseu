/**
 * @file tableau_et_anneau.cpp
 * @brief Exemple de la documentation (NKContainers) : NkArray (taille fixe) et NkRingBuffer (tampon circulaire).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à tableau_et_anneau.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/CacheFriendly/NkArray.h"
#include "NKContainers/CacheFriendly/NkRingBuffer.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// [extrait:tableau]
	// La taille fait partie du type : NkArray<nk_int32, 4> a toujours 4 éléments.
	NkArray<nk_int32, 4> cases = {10, 20, 30, 40};
	NkPrintln("taille : {}", cases.Size());
	NkPrintln("cases[0] = {}, cases.At(3) = {}", cases[0], cases.At(3));
	NkPrintln("premier = {}, dernier = {}", cases.Front(), cases.Back());

	cases.Fill(7);  // met la même valeur partout
	nk_int32 somme = 0;
	for (nk_int32 valeur : cases) {
		somme += valeur;
	}
	NkPrintln("après Fill(7), la somme vaut {}", somme);
	// [/extrait]

	// [extrait:anneau]
	// Un anneau a une capacité fixe. Quand il est plein, Push écrase le plus ancien.
	NkRingBuffer<nk_int32> anneau(3);
	anneau.Push(1);
	anneau.Push(2);
	anneau.Push(3);
	NkPrintln("taille {}, plein : {}", anneau.Size(), anneau.IsFull() ? "oui" : "non");
	NkPrintln("plus ancien : {}, plus récent : {}", anneau.Front(), anneau.Back());

	anneau.Push(4);  // écrase le 1
	NkPrintln("après Push(4) : plus ancien {}, plus récent {}", anneau.Front(), anneau.Back());
	for (nk_size i = 0; i < anneau.Size(); ++i) {
		NkPrintln("  anneau[{}] = {}", i, anneau[i]);
	}

	nk_int32 sorti = anneau.Pop();  // retire et rend le plus ancien
	NkPrintln("Pop a rendu {}, il reste {} éléments", sorti, anneau.Size());
	anneau.Clear();
	NkPrintln("après Clear : vide = {}", anneau.Empty() ? "oui" : "non");
	// [/extrait]

	return 0;
}
