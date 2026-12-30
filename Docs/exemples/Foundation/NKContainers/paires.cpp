/**
 * @file paires.cpp
 * @brief Exemple de la documentation (NKContainers) : NkPair et NkTuple, regrouper des valeurs.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à paires.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Heterogeneous/NkPair.h"
#include "NKContainers/Heterogeneous/NkTuple.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

// [extrait:fonction]
// Une fonction qui rend deux valeurs d'un coup : la division et son reste.
static NkPair<nk_int32, nk_int32> Diviser(nk_int32 a, nk_int32 b) {
	return NkPair<nk_int32, nk_int32>(a / b, a % b);
}
// [/extrait]

int main() {
	// [extrait:paire]
	NkPair<nk_int32, nk_int32> resultat = Diviser(17, 5);
	NkPrintln("17 divisé par 5 : quotient {}, reste {}", resultat.First, resultat.Second);

	auto nom_age = NkMakePair(NkString("Aline"), static_cast<nk_int32>(30));
	NkPrintln("{} a {} ans", nom_age.First, nom_age.Second);
	// [/extrait]

	// [extrait:tuple]
	// Un tuple regroupe autant de valeurs que tu veux, de types différents.
	auto point = NkMakeTuple(static_cast<nk_int32>(10), 2.5f, NkString("A"));
	NkPrintln("x = {}, y = {}, nom = {}", NkGet<0>(point), NkGet<1>(point), NkGet<2>(point));

	NkGet<0>(point) = 99;  // on peut modifier une valeur
	NkPrintln("x vaut maintenant {}", NkGet<0>(point));

	auto a = NkMakeTuple(1, 2);
	auto b = NkMakeTuple(1, 3);
	NkPrintln("(1, 2) < (1, 3) : {}", a < b ? "oui" : "non");
	NkPrintln("(1, 2) == (1, 3) : {}", a == b ? "oui" : "non");
	// [/extrait]

	return 0;
}
