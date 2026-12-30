/**
 * @file identite.cpp
 * @brief Exemple de la documentation (NKWindow) : l'identité d'une application auprès de l'OS (AUMID sous Windows).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à identite.attendu.
 *        Aucune fenêtre n'est ouverte : seules les fonctions pures du calcul d'identité sont appelées.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/Core/NkWindowIdentity.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:segment]
	// Un nom quelconque devient un segment d'identifiant : lettres, chiffres, '.' et '-' sont gardés.
	NkPrintln("segment : {}", NkWindowIdentitySegment("Mon Appli (v2)").CStr());
	// [/extrait]

	// [extrait:executable]
	// Deux exécutables distincts ont toujours deux identités distinctes, sans que l'application écrive rien.
	NkPrintln("identité de UnkenyEditor : {}", NkWindowIdentityForExecutable("UnkenyEditor").CStr());
	NkPrintln("identité de NKCode : {}", NkWindowIdentityForExecutable("NKCode").CStr());
	// [/extrait]
	return 0;
}
