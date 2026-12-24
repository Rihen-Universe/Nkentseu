// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKConverse) : l'empreinte SHA-256 d'un texte, d'un coup ou par morceaux.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à empreinte.attendu.
// Les deux empreintes affichées sont les vecteurs de test publiés avec SHA-256 (FIPS 180-2).

#include "NKConverse/NkConverseEmpreinte.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::converse;

int main() {
	// [extrait:texte]
	// NkSha256Texte rend les 32 octets de l'empreinte en 64 chiffres hexadécimaux minuscules.
	NkPrintln("abc : {}", NkSha256Texte("abc", 3).CStr());
	NkPrintln("vide : {}", NkSha256Texte("", 0).CStr());
	// [/extrait]

	// [extrait:morceaux]
	// Pour un contenu qui arrive par morceaux, NkSha256Flux : Commencer, Ajouter autant de fois qu'il faut, Finir.
	// Le découpage ne change pas l'empreinte.
	NkSha256Flux flux;
	flux.Commencer();
	flux.Ajouter("a", 1);
	flux.Ajouter("bc", 2);
	uint8 octets[32];
	flux.Finir(octets);
	const NkString parMorceaux = NkSha256Hex(octets);
	NkPrintln("par morceaux, la même : {}", parMorceaux == NkSha256Texte("abc", 3));
	// [/extrait]
	return 0;
}
