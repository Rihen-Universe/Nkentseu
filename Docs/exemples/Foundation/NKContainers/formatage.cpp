/**
 * @file formatage.cpp
 * @brief Exemple de la documentation (NKContainers) : NkFormat, NkPrintln et NkStringBuilder.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à formatage.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/String/NkFormat.h"
#include "NKContainers/String/NkPrint.h"
#include "NKContainers/String/NkStringBuilder.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// [extrait:simple]
	// Chaque {} reçoit une valeur, dans l'ordre. NkFormat rend une NkString.
	NkString ligne = NkFormat("{} a {} ans et mesure {} m", "Aline", 30, 1.7);
	NkPrintln("{}", ligne);
	NkPrintln("{0} {1} {0}", "a", "b");   // {0} et {1} choisissent la valeur par son numéro
	// [/extrait]

	// [extrait:nombres]
	NkPrintln("[{:5}] [{:<5}] [{:>5}] [{:^5}]", 42, 42, 42, 42);   // largeur et alignement
	NkPrintln("[{:05}] [{:+}] [{:.2f}] [{:8.3f}]", 42, 42, 3.14159, 3.14159);
	NkPrintln("hexa {:x}, hexa avec préfixe {:#x}, binaire {:b}", 255, 255, 5);
	NkPrintln("avec séparateur : {:,}", 1234567);
	// [/extrait]

	// [extrait:constructeur]
	// NkStringBuilder assemble un long texte morceau par morceau, sans recopier à chaque ajout.
	NkStringBuilder bati;
	bati.Append("Score : ");
	bati.Append(static_cast<nk_int32>(120));
	bati.Append(" / ");
	bati.Append(static_cast<nk_int32>(150));
	bati << " (" << static_cast<nk_int32>(80) << " %)";
	NkPrintln("{}", bati.ToString());
	NkPrintln("longueur : {}", bati.Length());
	// [/extrait]

	return 0;
}
