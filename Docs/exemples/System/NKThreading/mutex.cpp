/**
 * @file mutex.cpp
 * @brief Exemple de la documentation (NKThreading) : NkMutex et NkScopedLockMutex, d'après les fragments de NkMutex.h
 *        (a_compiler/NkMutex.md) rendus compilables : protéger un tampon, attendre un verrou avec un délai, reprendre un
 *        verrou réentrant, transférer un verrou, une file d'attente avec NkConditionVariable, les bonnes pratiques.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à mutex.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkRecursiveMutex.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:protection]
// Un tampon partagé : chaque accès prend le mutex par un NkScopedLockMutex, rendu à la fin du bloc.
class Tampon {
	public:
		void Produire(nk_int32 valeur) {
			NkScopedLockMutex verrou(mMutex);
			mValeurs.PushBack(valeur);
		}
		// Rend -1 quand le tampon est vide.
		nk_int32 Consommer() {
			NkScopedLockMutex verrou(mMutex);
			if (mValeurs.Empty()) {
				return -1;
			}
			const nk_int32 valeur = mValeurs.Back();
			mValeurs.PopBack();
			return valeur;
		}

	private:
		NkMutex mMutex;
		NkVector<nk_int32> mValeurs;
};
// [/extrait]

// [extrait:recursif]
// Une méthode publique verrouillée en appelle une autre, verrouillée elle aussi : le même fil reprend le même
// verrou. Il faut un NkRecursiveMutex, et NkScopedLock<NkRecursiveMutex> pour le tenir (NkScopedLockMutex ne
// prend qu'un NkMutex).
class Traitement {
	public:
		void TraiterLot(const NkVector<nk_int32> &elements) {
			threading::NkScopedLock<NkRecursiveMutex> verrou(mMutex); // NKCore a aussi un NkScopedLock : on précise
			for (nk_size i = 0; i < elements.Size(); ++i) {
				TraiterElement(elements[i]);
			}
		}
		nk_int32 Total() {
			threading::NkScopedLock<NkRecursiveMutex> verrou(mMutex);
			return mTotal;
		}

	private:
		void TraiterElement(nk_int32 element) {
			threading::NkScopedLock<NkRecursiveMutex> verrou(mMutex); // deuxième prise par le même fil : permise
			mTotal += element;
		}
		NkRecursiveMutex mMutex;
		nk_int32 mTotal = 0;
};
// [/extrait]

// [extrait:transfert_fonctions]
// Un autre fil essaie de prendre le mutex : vrai s'il y arrive (il le rend aussitôt).
bool LibrePourUnAutreFil(NkMutex &mutex) {
	bool pris = false;
	NkThread essai([&mutex, &pris](void *) {
		pris = mutex.TryLock();
		if (pris) {
			mutex.Unlock();
		}
	});
	essai.Join();
	return pris;
}

// Reçoit le verrou : le mutex reste pris jusqu'à la fin de cette fonction.
void Poursuivre(NkMutex &mutex, NkScopedLockMutex &&verrou) {
	NkScopedLockMutex garde(traits::NkMove(verrou));
	NkPrintln("dans Poursuivre, libre pour un autre fil : {}", LibrePourUnAutreFil(mutex) ? "oui" : "non");
}
// [/extrait]

// [extrait:file]
// Une file sûre entre fils : Pousser réveille un consommateur ; Retirer attend qu'il y ait quelque chose.
class FileSure {
	public:
		void Pousser(nk_int32 element) {
			{
				NkScopedLockMutex verrou(mMutex);
				mElements.PushBack(element);
			}
			mCondition.NotifyOne();
		}
		nk_int32 Retirer() {
			NkScopedLockMutex verrou(mMutex);
			mCondition.WaitUntil(verrou, [this]() { return mTete < mElements.Size(); });
			return mElements[mTete++];
		}

	private:
		NkMutex mMutex;
		NkConditionVariable mCondition;
		NkVector<nk_int32> mElements;
		nk_size mTete = 0;
};
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : le verrou est rendu par le destructeur, même par un retour anticipé.
nk_int32 LireAvecGarde(NkMutex &mutex, nk_int32 valeur) {
	NkScopedLockMutex garde(mutex);
	if (valeur < 0) {
		return 0; // retour anticipé : le mutex est quand même rendu
	}
	return valeur * 2;
}
// [/extrait]

int main() {
	// [extrait:protection_usage]
	Tampon tampon;
	constexpr nk_int32 FILS = 3;
	constexpr nk_int32 PAR_FIL = 100;
	NkThread producteurs[FILS];
	for (nk_int32 f = 0; f < FILS; ++f) {
		producteurs[f].Start([&tampon, f](void *) {
			for (nk_int32 i = 1; i <= PAR_FIL; ++i) {
				tampon.Produire(f * 1000 + i);
			}
		});
	}
	for (nk_int32 f = 0; f < FILS; ++f) {
		producteurs[f].Join();
	}
	nk_int32 nombre = 0;
	nk_int64 somme = 0;
	for (nk_int32 v = tampon.Consommer(); v != -1; v = tampon.Consommer()) {
		++nombre;
		somme += v;
	}
	NkPrintln("{} valeurs produites par {} fils, somme {}", nombre, FILS, somme);
	// [/extrait]

	// [extrait:delai]
	// TryLockFor attend au plus le délai donné : tant qu'un autre fil tient le mutex, il rend faux.
	NkMutex ressource;
	ressource.Lock();
	bool obtenu = true;
	NkThread impatient([&ressource, &obtenu](void *) {
		obtenu = ressource.TryLockFor(20);
		if (obtenu) {
			ressource.Unlock();
		}
	});
	impatient.Join();
	NkPrintln("TryLockFor(20) pendant que le mutex est tenu : {}", obtenu ? "obtenu" : "délai écoulé");
	ressource.Unlock();
	obtenu = ressource.TryLockFor(20);
	NkPrintln("TryLockFor(20) quand il est libre : {}", obtenu ? "obtenu" : "délai écoulé");
	if (obtenu) {
		ressource.Unlock();
	}
	// [/extrait]

	// [extrait:recursif_usage]
	Traitement traitement;
	NkVector<nk_int32> lot;
	for (nk_int32 i = 1; i <= 4; ++i) {
		lot.PushBack(i * 10);
	}
	traitement.TraiterLot(lot);
	NkPrintln("total du lot : {}", traitement.Total());
	// [/extrait]

	// [extrait:transfert]
	// Le verrou change de propriétaire par déplacement : le mutex n'est pas rendu entre les deux fonctions.
	NkMutex section;
	{
		NkScopedLockMutex verrou(section);
		Poursuivre(section, traits::NkMove(verrou));
	}
	NkPrintln("après Poursuivre, libre pour un autre fil : {}", LibrePourUnAutreFil(section) ? "oui" : "non");
	// [/extrait]

	// [extrait:file_usage]
	FileSure file;
	NkThread producteur([&file](void *) {
		for (nk_int32 i = 1; i <= 5; ++i) {
			file.Pousser(i);
		}
	});
	nk_int32 retires[5] = {};
	for (nk_int32 i = 0; i < 5; ++i) {
		retires[i] = file.Retirer();
	}
	producteur.Join();
	NkPrintln("retirés dans l'ordre : {} {} {} {} {}", retires[0], retires[1], retires[2], retires[3], retires[4]);
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkMutex garde;
	NkPrintln("LireAvecGarde(-1) = {}, LireAvecGarde(21) = {}", LireAvecGarde(garde, -1), LireAvecGarde(garde, 21));
	NkPrintln("mutex rendu après le retour anticipé : {}", LibrePourUnAutreFil(garde) ? "oui" : "non");
	// [/extrait]
	return 0;
}
