/**
 * @file vecteur.cpp
 * @brief Exemple de la documentation (NKContainers) : NkVector, le tableau qui grandit.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à vecteur.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

// Écrit tout le contenu d'un vecteur d'entiers sur une ligne.
static void Afficher(const char *titre, const NkVector<nk_int32> &v) {
	NkString ligne = NkFormat("{} (taille {}) :", titre, v.Size());
	for (nk_size i = 0; i < v.Size(); ++i) {
		ligne += NkFormat(" {}", v[i]);
	}
	NkPrintln("{}", ligne);
}

int main() {
	// [extrait:creer]
	NkVector<nk_int32> notes;       // vide au départ
	notes.PushBack(12);             // ajoute à la fin
	notes.PushBack(15);
	notes.PushBack(9);
	Afficher("après trois PushBack", notes);

	NkVector<nk_int32> liste = {4, 8, 15, 16, 23, 42}; // avec des valeurs de départ
	Afficher("liste de départ", liste);
	// [/extrait]

	// [extrait:lire]
	NkPrintln("premier : {}, dernier : {}", liste.Front(), liste.Back());
	NkPrintln("liste[2] vaut {}", liste[2]);        // sans vérification (plus rapide)
	NkPrintln("liste.At(3) vaut {}", liste.At(3));  // avec vérification des bornes
	NkPrintln("vide : {}", liste.IsEmpty() ? "oui" : "non");
	// [/extrait]

	// [extrait:modifier]
	liste.Insert(liste.Begin() + 1, 5);  // insère 5 à la position 1
	Afficher("après Insert", liste);
	liste.Erase(liste.Begin());          // retire le premier élément
	Afficher("après Erase", liste);
	liste.PopBack();                     // retire le dernier
	Afficher("après PopBack", liste);
	liste.RemoveAt(2);                   // retire l'élément à la position 2
	Afficher("après RemoveAt(2)", liste);
	// [/extrait]

	// [extrait:chercher]
	NkPrintln("Contains(16) : {}", liste.Contains(16) ? "oui" : "non");
	NkPrintln("Contains(99) : {}", liste.Contains(99) ? "oui" : "non");
	NkPrintln("IndexOf(16) : {}", static_cast<nk_int64>(liste.IndexOf(16)));
	NkVector<nk_int32>::Iterator trouve = liste.Find(23);
	if (trouve != liste.End()) {
		NkPrintln("Find(23) a trouvé {}", *trouve);
	}
	// [/extrait]

	// [extrait:parcourir]
	nk_int32 somme = 0;
	for (nk_int32 valeur : liste) {
		somme += valeur;
	}
	NkPrintln("somme des éléments : {}", somme);
	// [/extrait]

	// [extrait:capacite]
	NkVector<nk_int32> grand;
	grand.Reserve(100);                  // réserve la place d'un coup : pas de recopie ensuite
	NkPrintln("après Reserve(100) : taille {}, capacité >= 100 : {}", grand.Size(), grand.Capacity() >= 100 ? "oui" : "non");
	grand.Resize(5, 7);                  // 5 éléments, tous égaux à 7
	Afficher("après Resize(5, 7)", grand);
	grand.Clear();                       // retire tout, garde la mémoire
	NkPrintln("après Clear : taille {}, capacité >= 100 : {}", grand.Size(), grand.Capacity() >= 100 ? "oui" : "non");
	// [/extrait]

	// [extrait:copie]
	NkVector<nk_int32> original = {1, 2, 3};
	NkVector<nk_int32> copie = original;  // copie complète : deux vecteurs indépendants
	copie.PushBack(4);
	Afficher("original", original);
	Afficher("copie", copie);
	NkPrintln("égaux : {}", original == copie ? "oui" : "non");
	// [/extrait]

	return 0;
}
