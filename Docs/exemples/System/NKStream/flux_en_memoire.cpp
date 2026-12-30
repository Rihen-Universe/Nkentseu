/**
 * @file flux_en_memoire.cpp
 * @brief Exemple de la documentation (NKStream) : NkBinaryStream, un flux d'octets en mémoire (écrire, se replacer, relire, grandir).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à flux_en_memoire.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKStream/NkBinaryStream.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Une fonction qui écrit dans n'importe quel flux : elle ne sait pas si c'est la mémoire ou un fichier.
static usize EcrireTrois(NkStream& flux) {
	const int32 valeurs[3] = {10, 20, 30};
	return flux.Write(valeurs, 3);
}

int main() {
	// [extrait:ecrire]
	// Un NkBinaryStream créé avec une capacité possède son tampon (ici 64 octets).
	NkBinaryStream flux(static_cast<usize>(64));
	NkPrintln("taille au départ : {}, position : {}", flux.Size(), flux.Tell());

	// Write<T>(données, nombre) écrit des éléments entiers et rend le nombre d'éléments écrits.
	NkPrintln("éléments écrits : {}", EcrireTrois(flux));
	NkPrintln("taille : {} octets, position : {}", flux.Size(), flux.Tell());
	NkPrintln("fin du flux : {}", flux.IsEOF());
	// [/extrait]

	// [extrait:lire]
	// La lecture part de la position courante. Seek(0) revient au début.
	NkPrintln("retour au début : {}", flux.Seek(0));
	int32 lus[3] = {0, 0, 0};
	NkPrintln("éléments lus : {}", flux.Read(lus, 3));
	NkPrintln("valeurs : {} {} {}", lus[0], lus[1], lus[2]);
	NkPrintln("fin du flux : {}", flux.IsEOF());

	// Lire au-delà de la fin rend moins que demandé, et ne plante pas.
	flux.Seek(8);
	int32 trois[3] = {0, 0, 0};
	NkPrintln("demandés : 3, lus : {}", flux.Read(trois, 3));
	NkPrintln("valeur lue : {}", trois[0]);

	// On ne peut pas se placer après la fin des données.
	NkPrintln("Seek(100) : {}", flux.Seek(100));
	// [/extrait]

	// [extrait:grandir]
	// Si tu écris plus que la capacité, le tampon grandit tout seul.
	NkBinaryStream petit(static_cast<usize>(4));
	const uint8 octets[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
	NkPrintln("octets écrits : {}", petit.WriteRaw(octets, 10));
	NkPrintln("taille : {}", petit.Size());
	NkPrintln("dixième octet : {}", static_cast<int32>(petit.Data()[9]));
	// [/extrait]

	// [extrait:ecraser]
	// On peut écraser au milieu : Seek puis Write. La taille ne change pas.
	petit.Seek(2);
	const uint8 neuf = 99;
	petit.WriteRaw(&neuf, 1);
	NkPrintln("troisième octet : {}, taille : {}", static_cast<int32>(petit.Data()[2]), petit.Size());

	// Resize fixe la taille voulue. Les octets ajoutés ne sont pas remplis : écris-les avant de les lire.
	petit.Resize(4);
	NkPrintln("taille après Resize(4) : {}", petit.Size());
	// [/extrait]

	return 0;
}
