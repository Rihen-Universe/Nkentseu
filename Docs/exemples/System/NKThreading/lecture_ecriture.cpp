/**
 * @file lecture_ecriture.cpp
 * @brief Exemple de la documentation (NKThreading) : beaucoup de lecteurs, un seul écrivain, avec NkReaderWriterLock.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à lecture_ecriture.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/Synchronization/NkReaderWriterLock.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:reglage]
// Un réglage lu souvent et changé rarement. Les lecteurs se partagent le verrou ; l'écrivain l'a pour lui seul.
class Reglage {
	public:
		nk_int32 Lire() {
			NkReadLock garde(mVerrou); // lecture : plusieurs fils en même temps
			return mValeur;
		}
		void Changer(nk_int32 nouvelle) {
			NkWriteLock garde(mVerrou); // écriture : un seul fil, sans lecteur
			mValeur = nouvelle;
		}

	private:
		NkReaderWriterLock mVerrou;
		nk_int32 mValeur = 1;
};
// [/extrait]

int main() {
	// [extrait:usage]
	Reglage reglage;
	NkPrintln("valeur au départ : {}", reglage.Lire());
	reglage.Changer(5);
	NkPrintln("valeur après Changer(5) : {}", reglage.Lire());

	// Trois lecteurs lisent en même temps : la somme de leurs lectures est connue.
	nk_int32 lectures[3] = {0, 0, 0};
	NkThread lecteurs[3];
	for (nk_int32 i = 0; i < 3; ++i) {
		lecteurs[i].Start([&reglage, &lectures, i](void *) {
			lectures[i] = reglage.Lire();
		});
	}
	for (nk_int32 i = 0; i < 3; ++i) {
		lecteurs[i].Join();
	}
	NkPrintln("lectures des trois fils : {} {} {}", lectures[0], lectures[1], lectures[2]);
	// [/extrait]

	// [extrait:essayer]
	NkReaderWriterLock verrou;
	verrou.LockRead();
	NkPrintln("un deuxième lecteur entre : {}", verrou.TryLockRead() ? "oui" : "non");
	verrou.UnlockRead();
	NkPrintln("un écrivain entre pendant la lecture : {}", verrou.TryLockWrite() ? "oui" : "non");
	verrou.UnlockRead();
	NkPrintln("un écrivain entre quand tout est libre : {}", verrou.TryLockWrite() ? "oui" : "non");
	NkPrintln("un lecteur entre pendant l'écriture : {}", verrou.TryLockRead() ? "oui" : "non");
	verrou.UnlockWrite();
	// [/extrait]
	return 0;
}
