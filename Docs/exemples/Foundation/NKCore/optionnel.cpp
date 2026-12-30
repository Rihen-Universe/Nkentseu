/**
 * @file optionnel.cpp
 * @brief Exemple de la documentation (NKCore) : NkOptional, une valeur qui peut être absente.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à optionnel.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkOptional.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:fonction]
// Une fonction qui peut ne rien trouver rend un NkOptional au lieu d'un code spécial comme -1.
static NkOptional<nk_int32> ChercherPosition(const nk_int32 *valeurs, nk_int32 nombre, nk_int32 cherchee) {
	for (nk_int32 i = 0; i < nombre; ++i) {
		if (valeurs[i] == cherchee) {
			return i;
		}
	}
	return NkNullOpt;
}
// [/extrait]

int main() {
	const nk_int32 valeurs[] = {10, 20, 30};

	// [extrait:lecture]
	NkOptional<nk_int32> trouve = ChercherPosition(valeurs, 3, 20);
	if (trouve.HasValue()) {
		NkPrintln("20 est à la position {}", *trouve);
	}

	NkOptional<nk_int32> absent = ChercherPosition(valeurs, 3, 99);
	NkPrintln("99 trouvé : {}", absent.HasValue() ? "oui" : "non");
	// ValueOr donne une valeur de secours : aucun test à écrire.
	NkPrintln("position de 99, ou -1 : {}", absent.ValueOr(-1));
	// [/extrait]

	// [extrait:changer]
	NkOptional<nk_int32> boite;
	NkPrintln("au départ, vide : {}", boite.Empty() ? "oui" : "non");
	boite = 7;
	NkPrintln("après = 7, contient {}", *boite);
	boite.Reset();
	NkPrintln("après Reset, vide : {}", boite.Empty() ? "oui" : "non");
	// [/extrait]

	return 0;
}
