/**
 * @file empreinte.cpp
 * @brief Exemple de la documentation (NKConverse) : l'empreinte SHA-256 d'un texte, d'un coup ou par morceaux.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à empreinte.attendu.
 *        Les deux empreintes affichées sont les vecteurs de test publiés avec SHA-256 (FIPS 180-2).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKConverse/NkConverseFingerprint.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::converse;

int main() {
	// [extrait:texte]
	// NkSha256Text rend les 32 octets de l'empreinte en 64 chiffres hexadécimaux minuscules.
	NkPrintln("abc : {}", NkSha256Text("abc", 3).CStr());
	NkPrintln("vide : {}", NkSha256Text("", 0).CStr());
	// [/extrait]

	// [extrait:morceaux]
	// Pour un contenu qui arrive par morceaux, NkSha256Stream : Start, Add autant de fois qu'il faut, Finish.
	// Le découpage ne change pas l'empreinte.
	NkSha256Stream flux;
	flux.Start();
	flux.Add("a", 1);
	flux.Add("bc", 2);
	uint8 octets[32];
	flux.Finish(octets);
	const NkString parMorceaux = NkSha256Hex(octets);
	NkPrintln("par morceaux, la même : {}", parMorceaux == NkSha256Text("abc", 3));
	// [/extrait]
	return 0;
}
