/**
 * @file verrous.cpp
 * @brief Exemple de la documentation (NKThreading) : protéger une donnée partagée avec NkMutex, NkScopedLock,
 *        NkRecursiveMutex et NkSpinLock.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à verrous.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkRecursiveMutex.h"
#include "NKThreading/NkSpinLock.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:compteur]
// Un compteur partagé : le mutex garantit qu'un seul fil à la fois modifie la valeur.
class Compteur {
	public:
		void Ajouter() {
			threading::NkScopedLock<NkMutex> garde(mMutex); // verrouille ici, déverrouille à la fin du bloc
			++mValeur;
		}
		nk_int32 Lire() {
			threading::NkScopedLock<NkMutex> garde(mMutex);
			return mValeur;
		}

	private:
		NkMutex mMutex;
		nk_int32 mValeur = 0;
};
// [/extrait]

// [extrait:recursif]
// Une méthode publique en appelle une autre : le même fil reprend le même verrou.
// Un NkMutex simple se bloquerait lui-même ; un NkRecursiveMutex le permet.
class Compte {
	public:
		void Deposer(nk_int32 somme) {
			threading::NkScopedLock<NkRecursiveMutex> garde(mVerrou);
			mSolde += somme;
		}
		void DeposerDeuxFois(nk_int32 somme) {
			threading::NkScopedLock<NkRecursiveMutex> garde(mVerrou);
			Deposer(somme);
			Deposer(somme);
		}
		nk_int32 Solde() {
			threading::NkScopedLock<NkRecursiveMutex> garde(mVerrou);
			return mSolde;
		}

	private:
		NkRecursiveMutex mVerrou;
		nk_int32 mSolde = 0;
};
// [/extrait]

int main() {
	// [extrait:fils]
	Compteur compteur;
	constexpr nk_int32 FILS = 4;
	constexpr nk_int32 TOURS = 5000;
	NkThread fils[FILS];
	for (nk_int32 i = 0; i < FILS; ++i) {
		fils[i].Start([&compteur](void *) {
			for (nk_int32 tour = 0; tour < TOURS; ++tour) {
				compteur.Ajouter();
			}
		});
	}
	for (nk_int32 i = 0; i < FILS; ++i) {
		fils[i].Join();
	}
	NkPrintln("{} fils x {} ajouts = {}", FILS, TOURS, compteur.Lire());
	// [/extrait]

	// [extrait:essayer]
	NkMutex mutex;
	mutex.Lock();
	NkPrintln("TryLock quand le mutex est pris : {}", mutex.TryLock() ? "réussi" : "refusé");
	mutex.Unlock();
	NkPrintln("TryLock quand le mutex est libre : {}", mutex.TryLock() ? "réussi" : "refusé");
	mutex.Unlock();
	// [/extrait]

	// [extrait:recursif_usage]
	Compte compte;
	compte.DeposerDeuxFois(50);
	NkPrintln("solde après deux dépôts de 50 : {}", compte.Solde());
	// [/extrait]

	// [extrait:spin]
	// Un verrou à attente active : pour une section très courte seulement.
	// Celui de NKThreading vit dans nkentseu::memory : on écrit memory:: devant le nom,
	// car NKCore a lui aussi un NkSpinLock dans nkentseu.
	memory::NkSpinLock verrouCourt;
	nk_int32 total = 0;
	NkThread a([&verrouCourt, &total](void *) {
		for (nk_int32 tour = 0; tour < TOURS; ++tour) {
			memory::NkScopedSpinLock garde(verrouCourt);
			++total;
		}
	});
	NkThread b([&verrouCourt, &total](void *) {
		for (nk_int32 tour = 0; tour < TOURS; ++tour) {
			memory::NkScopedSpinLock garde(verrouCourt);
			++total;
		}
	});
	a.Join();
	b.Join();
	NkPrintln("total avec le verrou court : {}", total);
	// [/extrait]
	return 0;
}
