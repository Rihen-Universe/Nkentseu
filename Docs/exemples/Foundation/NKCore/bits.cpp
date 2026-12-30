/**
 * @file bits.cpp
 * @brief Exemple de la documentation (NKCore) : NkBits, les opérations sur les bits, et les macros de masque.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à bits.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkBits.h"
#include "NKCore/NkTypeUtils.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:compter]
	const nk_uint32 valeur = 0xAAu; // en binaire : 1010 1010
	NkPrintln("bits à 1 dans 0xAA : {}", NkBits::CountBits(valeur));
	NkPrintln("zéros de fin de 0x100 : {}", NkBits::CountTrailingZeros(static_cast<nk_uint32>(0x100u)));
	NkPrintln("0xAA est une puissance de deux : {}", NkBits::IsPowerOfTwo(valeur) ? "oui" : "non");
	NkPrintln("64 est une puissance de deux : {}", NkBits::IsPowerOfTwo(static_cast<nk_uint32>(64u)) ? "oui" : "non");
	// [/extrait]

	// [extrait:puissance]
	// NextPowerOfTwo arrondit vers le haut : pratique pour dimensionner un tampon.
	NkPrintln("plus petite puissance de deux >= 1000 : {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(1000u)));
	NkPrintln("plus petite puissance de deux >= 3 : {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(3u)));
	// [/extrait]

	// [extrait:rotation]
	// Une rotation fait tourner les bits ; ceux qui sortent d'un côté rentrent de l'autre.
	const nk_uint32 x = 0x12345678u;
	const nk_uint32 tourne = NkBits::RotateLeft(x, 8);
	NkPrintln("0x{:08X} tourné de 8 bits à gauche : 0x{:08X}", x, tourne);
	NkPrintln("et remis dans l'autre sens : 0x{:08X}", NkBits::RotateRight(tourne, 8));
	// [/extrait]

	// [extrait:masques]
	// Les macros NK_BIT, NK_SET_BIT, NK_CLEAR_BIT, NK_TEST_BIT et NK_TOGGLE_BIT travaillent sur un entier.
	nk_uint32 drapeaux = 0;
	NK_SET_BIT(drapeaux, 0);
	NK_SET_BIT(drapeaux, 3);
	NkPrintln("après SET_BIT 0 et 3 : {}", drapeaux);
	NkPrintln("le bit 3 est levé : {}", NK_TEST_BIT(drapeaux, 3) ? "oui" : "non");
	NK_CLEAR_BIT(drapeaux, 3);
	NkPrintln("après CLEAR_BIT 3 : {}", drapeaux);
	NK_TOGGLE_BIT(drapeaux, 1);
	NkPrintln("après TOGGLE_BIT 1 : {}", drapeaux);
	// [/extrait]

	return 0;
}
