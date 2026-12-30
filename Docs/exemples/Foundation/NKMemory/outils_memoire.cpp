/**
 * @file outils_memoire.cpp
 * @brief Exemple de la documentation (NKMemory) : copier, remplir et comparer des octets, et tester un alignement.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à outils_memoire.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMemory/NkUtils.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

int main() {
	// [extrait:copier]
	nk_uint8 source[8] = {1, 2, 3, 4, 5, 6, 7, 8};
	nk_uint8 copie[8];
	NkMemCopy(copie, source, sizeof(source));
	NkPrintln("copie[0] : {}, copie[7] : {}", static_cast<nk_uint32>(copie[0]), static_cast<nk_uint32>(copie[7]));
	// [/extrait]

	// [extrait:remplir]
	nk_uint8 tampon[8];
	NkMemSet(tampon, 0xAB, sizeof(tampon));        // chaque octet vaut 0xAB
	NkPrintln("tampon[3] après NkMemSet : 0x{:02X}", static_cast<nk_uint32>(tampon[3]));
	NkMemZero(tampon, sizeof(tampon));             // tout à zéro
	NkPrintln("tampon[3] après NkMemZero : {}", static_cast<nk_uint32>(tampon[3]));
	// [/extrait]

	// [extrait:comparer]
	NkPrintln("source et copie sont égales : {}", NkMemCompare(source, copie, sizeof(source)) == 0 ? "oui" : "non");
	copie[5] = 99;
	NkPrintln("après un changement, elles sont égales : {}", NkMemCompare(source, copie, sizeof(source)) == 0 ? "oui" : "non");
	// [/extrait]

	// [extrait:deplacer]
	// NkMemMove marche aussi quand la source et la destination se recouvrent : ici on décale de deux cases.
	nk_uint8 ligne[6] = {1, 2, 3, 4, 5, 6};
	NkMemMove(ligne + 2, ligne, 4);
	NkPrintln("après le décalage : {} {} {} {} {} {}", static_cast<nk_uint32>(ligne[0]), static_cast<nk_uint32>(ligne[1]),
	          static_cast<nk_uint32>(ligne[2]), static_cast<nk_uint32>(ligne[3]), static_cast<nk_uint32>(ligne[4]),
	          static_cast<nk_uint32>(ligne[5]));
	// [/extrait]

	// [extrait:alignement]
	NkPrintln("64 est une puissance de deux : {}", NkIsPowerOfTwo(64) ? "oui" : "non");
	NkPrintln("48 est une puissance de deux : {}", NkIsPowerOfTwo(48) ? "oui" : "non");
	alignas(16) nk_uint8 aligne[32];
	NkPrintln("aligne est aligné sur 16 : {}", NkIsAlignedPtr(aligne, 16) ? "oui" : "non");
	NkPrintln("aligne + 1 est aligné sur 16 : {}", NkIsAlignedPtr(aligne + 1, 16) ? "oui" : "non");
	// [/extrait]

	return 0;
}
