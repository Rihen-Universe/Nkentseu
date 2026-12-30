/**
 * @file verrou_portee.cpp
 * @brief Exemple de la documentation (NKThreading) : NkScopedLock et NkLockGuard, d'après les fragments de NkScopedLock.h
 *        (a_compiler/NkScopedLock.md) rendus compilables : usage de base, verrou léger, retour anticipé, portées
 *        imbriquées, fonction générique sur le type de mutex, file protégée, boucles, bonnes pratiques.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à verrou_portee.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkSpinLock.h"
#include "NKThreading/NkRecursiveMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:de_base]
// NkLockGuard est l'alias de NkScopedLock<NkMutex> : le verrou est pris ici et rendu à la sortie de portée.
NkMutex gMutexDonnees;
nk_int32 gCompteurPartage = 0;

void IncrementerSurement() {
	NkLockGuard verrou(gMutexDonnees); // Verrou acquis ici
	++gCompteurPartage;                // Section critique protégée
}                                      // Verrou rendu à la sortie de portée
// [/extrait]

// [extrait:verrou_leger]
// NkScopedLock<T> marche avec tout type qui a Lock() et Unlock() : ici un NkSpinLock, pour une section très courte.
NkSpinLock gVerrouRapide;
nk_int32 gMiseAJourRapide = 0;

void OperationRapide() {
	threading::NkScopedLock<NkSpinLock> verrou(gVerrouRapide);
	++gMiseAJourRapide;
}
// [/extrait]

// [extrait:retour_anticipe]
// Chaque « return » rend le verrou : aucun risque d'oubli d'Unlock().
struct Donnee {
	bool valide = true;
	bool perimee = false;
	nk_int32 valeur = 0;
};

bool TraiterAvecValidation(NkMutex &mutex, Donnee &donnee) {
	NkLockGuard verrou(mutex);
	if (!donnee.valide) {
		return false; // verrou rendu avant le retour
	}
	if (donnee.perimee) {
		return false; // idem
	}
	donnee.valeur *= 2; // Section critique principale
	return true;        // idem
}
// [/extrait]

// [extrait:portees]
// Des portées imbriquées pour ne tenir chaque verrou que le temps nécessaire.
nk_int32 gRessourceA = 0;
nk_int32 gRessourceB = 0;

void VerrouillageFin(NkMutex &mutex1, NkMutex &mutex2) {
	{
		NkLockGuard verrou1(mutex1); // portée 1 : mutex1 seul
		++gRessourceA;
	} // mutex1 rendu ici
	// Travail non protégé (aucun verrou tenu)
	{
		NkLockGuard verrou2(mutex2); // portée 2 : mutex2 seul
		++gRessourceB;
	} // mutex2 rendu ici
}
// [/extrait]

// [extrait:generique]
// Une fonction générique sur le type de mutex : NkMutex, NkSpinLock, NkRecursiveMutex... La bibliothèque standard
// n'étant pas utilisée, l'opération est un type appelable quelconque (et non un objet-fonction standard).
template <typename TMutex, typename TOperation> void ExecuterProtege(TMutex &mutex, TOperation &&operation) {
	threading::NkScopedLock<TMutex> verrou(mutex);
	operation(); // Exécuté dans la section critique
}
// [/extrait]

// [extrait:mauvais_bon]
// Mauvais : la gestion manuelle oublie l'Unlock() au retour anticipé (appelée ici seulement sans erreur).
void VerrouillageManuel(NkMutex &mutex, bool erreur, nk_int32 &compteur) {
	mutex.Lock();
	if (erreur) {
		return; // Unlock() oublié : le mutex resterait pris
	}
	++compteur;
	mutex.Unlock();
}

// Bon : le destructeur rend le verrou dans tous les cas.
void VerrouillageSur(NkMutex &mutex, bool erreur, nk_int32 &compteur) {
	NkLockGuard verrou(mutex);
	if (erreur) {
		return; // verrou rendu automatiquement
	}
	++compteur;
}

bool LibrePourUnAutreFil(NkMutex &mutex) {
	bool libre = false;
	NkThread autre([&](void *) {
		libre = mutex.TryLock();
		if (libre) {
			mutex.Unlock();
		}
	});
	autre.Join();
	return libre;
}
// [/extrait]

// [extrait:file_protegee]
// La file protégée : NkConditionVariable::WaitUntil prend un NkScopedLockMutex (pas un NkLockGuard).
struct Element {
	nk_int32 valeur = 0;
};

class FileProtegee {
	public:
		void Pousser(Element element) {
			{
				NkScopedLockMutex verrou(mMutex);
				mElements.PushBack(element);
			}
			mCondition.NotifyOne(); // Le verrou est rendu avant la notification
		}
		Element Retirer() {
			NkScopedLockMutex verrou(mMutex);
			mCondition.WaitUntil(verrou, [this]() { return mTete < mElements.Size(); });
			return mElements[mTete++];
		}

	private:
		NkMutex mMutex;
		NkConditionVariable mCondition;
		NkVector<Element> mElements;
		nk_size mTete = 0;
};
// [/extrait]

// [extrait:boucles]
// Un verrou par itération (coûteux), un verrou pour toute la boucle, ou une granularité fine.
nk_int64 gSommeBoucle = 0;

void TraiterElement(nk_int32 element) {
	gSommeBoucle += element; // appelé verrou tenu
}

void BoucleVerrouParIteration(NkMutex &mutex, const NkVector<nk_int32> &elements) {
	for (nk_size i = 0; i < elements.Size(); ++i) {
		NkLockGuard verrou(mutex); // Verrou et Unlock à chaque itération
		TraiterElement(elements[i]);
	}
}

void BoucleVerrouUnique(NkMutex &mutex, const NkVector<nk_int32> &elements) {
	NkLockGuard verrou(mutex); // Une seule prise pour toute la boucle
	for (nk_size i = 0; i < elements.Size(); ++i) {
		TraiterElement(elements[i]);
	}
}

nk_int64 gDonneePartagee = 0;

void BoucleGranulaire(NkMutex &mutex, const NkVector<nk_int32> &elements) {
	for (nk_size i = 0; i < elements.Size(); ++i) {
		{
			NkLockGuard verrou(mutex); // Portée courte pour l'accès partagé
			gDonneePartagee += elements[i];
		} // Libération immédiate
		// Le travail long irait ici, hors section critique
	}
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Nommer le garde, restreindre sa portée, préférer l'alias NkLockGuard, et le modèle générique quand le type du
// mutex est un paramètre.
nk_int32 gValeurCritique = 0;
nk_int32 gUtilisee = 0;

void PorteeMinimale(NkMutex &mutex) {
	{
		NkLockGuard verrouValeur(mutex); // nom explicite
		gValeurCritique = 21 * 2;
	} // libération immédiate
	gUtilisee = gValeurCritique; // hors section critique
}

template <typename TMutex> void FonctionGenerique(TMutex &mutex, nk_int32 &compteur) {
	threading::NkScopedLock<TMutex> verrou(mutex); // s'adapte au type du mutex
	++compteur;
}
// [/extrait]

int main() {
	// [extrait:de_base_usage]
	NkThread incrementeurs[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		incrementeurs[t].Start([](void *) {
			for (nk_int32 i = 0; i < 500; ++i) {
				IncrementerSurement();
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		incrementeurs[t].Join();
	}
	NkPrintln("compteur après 4 fils de 500 incréments : {}", gCompteurPartage);
	// [/extrait]

	// [extrait:verrou_leger_usage]
	NkThread rapides[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		rapides[t].Start([](void *) {
			for (nk_int32 i = 0; i < 500; ++i) {
				OperationRapide();
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		rapides[t].Join();
	}
	NkPrintln("mises à jour sous NkSpinLock : {}", gMiseAJourRapide);
	// [/extrait]

	// [extrait:retour_anticipe_usage]
	NkMutex mutexValidation;
	Donnee bonne;
	bonne.valeur = 5;
	Donnee invalide;
	invalide.valide = false;
	Donnee perimee;
	perimee.perimee = true;
	NkPrintln("valide : {} (valeur {}), invalide : {}, périmée : {}", TraiterAvecValidation(mutexValidation, bonne) ? "oui" : "non",
	          bonne.valeur, TraiterAvecValidation(mutexValidation, invalide) ? "oui" : "non",
	          TraiterAvecValidation(mutexValidation, perimee) ? "oui" : "non");
	NkPrintln("mutex rendu après les trois retours : {}", LibrePourUnAutreFil(mutexValidation) ? "oui" : "non");
	// [/extrait]

	// [extrait:portees_usage]
	NkMutex mutexA;
	NkMutex mutexB;
	VerrouillageFin(mutexA, mutexB);
	NkPrintln("ressources A et B : {} {}, mutex A libre : {}, mutex B libre : {}", gRessourceA, gRessourceB,
	          LibrePourUnAutreFil(mutexA) ? "oui" : "non", LibrePourUnAutreFil(mutexB) ? "oui" : "non");
	// [/extrait]

	// [extrait:generique_usage]
	NkMutex mutexStandard;
	NkRecursiveMutex mutexRecursif;
	NkSpinLock verrouRapide;
	nk_int32 trace = 0;
	ExecuterProtege(mutexStandard, [&trace]() { trace += 1; });
	ExecuterProtege(mutexRecursif, [&trace]() { trace += 10; });
	ExecuterProtege(verrouRapide, [&trace]() { trace += 100; });
	NkPrintln("trois types de mutex, une fonction : {}", trace);
	// [/extrait]

	// [extrait:mauvais_bon_usage]
	NkMutex mutexManuel;
	nk_int32 compteurManuel = 0;
	VerrouillageManuel(mutexManuel, false, compteurManuel);
	NkPrintln("manuel sans erreur : compteur {}, mutex libre : {}", compteurManuel, LibrePourUnAutreFil(mutexManuel) ? "oui" : "non");
	VerrouillageManuel(mutexManuel, true, compteurManuel);
	NkPrintln("manuel avec erreur : mutex libre : {} (Unlock oublié)", LibrePourUnAutreFil(mutexManuel) ? "oui" : "non");
	mutexManuel.Unlock(); // rattrape l'oubli, pour que le programme s'arrête proprement
	NkMutex mutexSur;
	nk_int32 compteurSur = 0;
	VerrouillageSur(mutexSur, true, compteurSur);
	VerrouillageSur(mutexSur, false, compteurSur);
	NkPrintln("RAII : compteur {}, mutex libre dans les deux cas : {}", compteurSur, LibrePourUnAutreFil(mutexSur) ? "oui" : "non");
	// [/extrait]

	// [extrait:file_protegee_usage]
	FileProtegee file;
	NkThread producteur([&file](void *) {
		for (nk_int32 i = 1; i <= 4; ++i) {
			Element element;
			element.valeur = i * 10;
			file.Pousser(element);
		}
	});
	nk_int32 somme = 0;
	for (nk_int32 i = 0; i < 4; ++i) {
		somme += file.Retirer().valeur;
	}
	producteur.Join();
	NkPrintln("somme des 4 éléments retirés : {}", somme);
	// [/extrait]

	// [extrait:boucles_usage]
	NkMutex mutexBoucle;
	NkVector<nk_int32> elements;
	for (nk_int32 i = 1; i <= 10; ++i) {
		elements.PushBack(i);
	}
	BoucleVerrouParIteration(mutexBoucle, elements);
	BoucleVerrouUnique(mutexBoucle, elements);
	BoucleGranulaire(mutexBoucle, elements);
	NkPrintln("sommes : {} {} {}", gSommeBoucle / 2, gSommeBoucle / 2, gDonneePartagee);
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkMutex mutexPratique;
	PorteeMinimale(mutexPratique);
	nk_int32 compteurGenerique = 0;
	FonctionGenerique(mutexPratique, compteurGenerique);
	FonctionGenerique(verrouRapide, compteurGenerique);
	NkPrintln("valeur critique {}, utilisée {}, compteur générique {}", gValeurCritique, gUtilisee, compteurGenerique);
	// [/extrait]
	return 0;
}
