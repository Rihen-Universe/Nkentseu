/**
 * @file atomiques.cpp
 * @brief Exemple de la documentation (NKCore) : NkAtomic et NkSpinLock.
 *        Un seul fil d'exécution ici, pour que la sortie soit toujours la même : ce qui est montré est l'API.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à atomiques.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:compteur]
	// Un NkAtomic est une valeur que plusieurs fils peuvent lire et changer sans se marcher dessus.
	NkAtomicInt32 compteur(0);
	compteur.Store(10);
	const nk_int32 avant = compteur.FetchAdd(5); // rend la valeur d'AVANT l'ajout
	NkPrintln("avant : {}, maintenant : {}", avant, compteur.Load());
	++compteur;
	NkPrintln("après ++ : {}", compteur.Load());
	// [/extrait]

	// [extrait:comparer]
	// CompareExchangeStrong change la valeur seulement si elle est celle qu'on attend.
	nk_int32 attendu = 16;
	const nk_bool reussi = compteur.CompareExchangeStrong(attendu, 100);
	NkPrintln("16 devient 100 : {}, valeur : {}", reussi ? "oui" : "non", compteur.Load());
	attendu = 16; // la valeur est maintenant 100, pas 16 : l'échange échoue
	const nk_bool rate = compteur.CompareExchangeStrong(attendu, 200);
	NkPrintln("16 devient 200 : {}, la valeur lue est {}", rate ? "oui" : "non", attendu);
	// [/extrait]

	// [extrait:verrou]
	// Un NkSpinLock protège un petit morceau de code. NkScopedSpinLock le prend à sa création et le rend à sa fin.
	NkSpinLock verrou;
	nk_int32 partage = 0;
	{
		NkScopedSpinLock garde(verrou);
		partage += 1;
		// Pendant que la garde existe, TryLock échoue : le verrou est pris.
		NkPrintln("TryLock pendant la garde : {}", verrou.TryLock() ? "pris" : "refusé");
	}
	NkPrintln("TryLock après la garde : {}", verrou.TryLock() ? "pris" : "refusé");
	verrou.Unlock();
	NkPrintln("partage = {}", partage);
	// [/extrait]

	return 0;
}
