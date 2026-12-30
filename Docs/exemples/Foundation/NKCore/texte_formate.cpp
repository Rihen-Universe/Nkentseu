/**
 * @file texte_formate.cpp
 * @brief Exemple de la documentation (NKCore) : NkSnprintf, écrire du texte formaté dans un tampon à toi.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à texte_formate.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:ecrire]
	// NkSnprintf écrit dans un tampon de taille fixe, et ne déborde jamais de cette taille.
	char tampon[32];
	const int n = NkSnprintf(tampon, sizeof(tampon), "niveau %d, vie %5.1f%%", 3, 87.5);
	NkPrintln("écrit : {} (longueur {})", tampon, n);
	// [/extrait]

	// [extrait:coupe]
	// Si le tampon est trop petit, le texte est coupé, terminé par un zéro,
	// et la valeur rendue dit la longueur qu'il AURAIT fallu.
	char petit[8];
	const int voulu = NkSnprintf(petit, sizeof(petit), "%s", "bonjour tout le monde");
	NkPrintln("gardé : {}, longueur voulue : {}", petit, voulu);
	// [/extrait]

	return 0;
}
