/**
 * @file mutex_recursif.cpp
 * @brief Exemple de la documentation (NKThreading) : NkRecursiveMutex.h, le fichier de l'alias de compatibilité
 *        nkentseu::NkRecursiveMutex, d'après les fragments de a_compiler/NkRecursiveMutex.md rendus compilables : ancien
 *        et nouveau nom, quand préférer un mutex récursif, alias de transition, vérification de type, fonction générique,
 *        comportement récursif.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à mutex_recursif.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkRecursiveMutex.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using nkentseu::nk_int32;
using nkentseu::NkPrintln;

// [extrait:ancien_nom]
// Le code existant garde l'ancien nom : nkentseu::NkRecursiveMutex est un alias de threading::NkRecursiveMutex.
// NkScopedLock est écrit avec son namespace : un « using namespace nkentseu » le rend ambigu.
nk_int32 gProfondeurAncienne = 0;

void FonctionRecursiveAncienne(nk_int32 profondeur) {
	static nkentseu::NkRecursiveMutex mutex; // Résolu vers threading::NkRecursiveMutex
	nkentseu::threading::NkScopedLock verrou(mutex); // Verrou récursif autorisé
	++gProfondeurAncienne;
	if (profondeur > 0) {
		// Appel récursif : le même fil reprend le même verrou sans blocage
		FonctionRecursiveAncienne(profondeur - 1);
	}
}
// [/extrait]

// [extrait:nouveau_nom]
// Le nouveau code recommandé : le namespace cible, sans alias.
nk_int32 gProfondeurModerne = 0;

void FonctionRecursiveModerne(nk_int32 profondeur) {
	static nkentseu::threading::NkRecursiveMutex mutex; // Usage direct, pas d'alias
	nkentseu::threading::NkScopedLock verrou(mutex);
	++gProfondeurModerne;
	if (profondeur > 0) {
		FonctionRecursiveModerne(profondeur - 1); // Bon : la récursivité est gérée
	}
}
// [/extrait]

// [extrait:quand_utiliser]
// Cas légitime : une API publique verrouillée qui appelle des méthodes internes elles aussi verrouillées.
struct Element {
	nk_int32 valeur = 0;
};

class TraitementDeDonnees {
	public:
		void TraiterLot(const nkentseu::NkVector<Element> &elements) {
			nkentseu::threading::NkScopedLock verrou(mMutex); // Verrou externe
			for (nkentseu::nk_size i = 0; i < elements.Size(); ++i) {
				TraiterElement(elements[i]); // Appel interne : reprise du verrou autorisée
			}
		}
		nk_int32 Total() {
			nkentseu::threading::NkScopedLock verrou(mMutex);
			return mTotal;
		}

	private:
		void TraiterElement(const Element &element) {
			nkentseu::threading::NkScopedLock verrou(mMutex); // Bon avec un NkRecursiveMutex
			mTotal += element.valeur;
		}

		nkentseu::NkRecursiveMutex mMutex; // Justifié par l'API imbriquée
		nk_int32 mTotal = 0;
};

// Cas à éviter : une section critique simple (un NkMutex suffit, et il est plus léger).
class CompteurSimple {
	public:
		void Incrementer() {
			nkentseu::threading::NkScopedLock verrou(mMutex);
			++mValeur;
		}
		nk_int32 Lire() const {
			nkentseu::threading::NkScopedLock verrou(mMutex);
			return mValeur;
		}

	private:
		mutable nkentseu::threading::NkMutex mMutex; // Plus rapide qu'un NkRecursiveMutex
		nk_int32 mValeur = 0;
};
// [/extrait]

// [extrait:migration]
// Migration progressive : un macro de contrôle défini par le projet (il n'existe pas dans NKThreading), et un
// alias de namespace qui bascule d'un nom à l'autre.
#ifndef NKENTSEU_DISABLE_LEGACY_ALIASES
	#define NKENTSEU_USE_LEGACY_THREADING 1
#endif

#if NKENTSEU_USE_LEGACY_THREADING
	namespace sync = nkentseu;             // Ancien nom pendant la transition
#else
	namespace sync = nkentseu::threading;  // Nom moderne après la migration
#endif

// Code indifférent au namespace réel : il marche dans les deux cas.
nk_int32 gOperationsAgnostiques = 0;

void OperationSure() {
	static sync::NkRecursiveMutex mutex;
	nkentseu::threading::NkScopedLock verrou(mutex);
	++gOperationsAgnostiques;
}
// [/extrait]

// [extrait:verification_de_type]
// L'alias pointe bien vers le type cible (vérifié à la compilation, sans bibliothèque standard).
static_assert(nkentseu::traits::NkIsSame<nkentseu::NkRecursiveMutex, nkentseu::threading::NkRecursiveMutex>::value,
              "L'alias NkRecursiveMutex doit pointer vers threading::NkRecursiveMutex");
// [/extrait]

// [extrait:generique]
// Un modèle de fonction qui accepte les mutex des deux namespaces ; l'opération est un type appelable quelconque.
template <typename TMutex, typename TOperation> void AppelProtege(TMutex &mutex, TOperation &&operation) {
	nkentseu::threading::NkScopedLock verrou(mutex);
	operation();
}
// [/extrait]

int main() {
	// [extrait:ancien_nom_usage]
	FonctionRecursiveAncienne(4);
	NkPrintln("ancien nom : {} prises du même verrou par le même fil", gProfondeurAncienne);
	// [/extrait]

	// [extrait:nouveau_nom_usage]
	FonctionRecursiveModerne(4);
	NkPrintln("nouveau nom : {} prises du même verrou par le même fil", gProfondeurModerne);
	// [/extrait]

	// [extrait:quand_utiliser_usage]
	TraitementDeDonnees traitement;
	nkentseu::NkVector<Element> lot;
	for (nk_int32 i = 1; i <= 5; ++i) {
		Element element;
		element.valeur = i;
		lot.PushBack(element);
	}
	traitement.TraiterLot(lot);
	CompteurSimple compteur;
	for (nk_int32 i = 0; i < 3; ++i) {
		compteur.Incrementer();
	}
	NkPrintln("lot traité : total {}, compteur simple : {}", traitement.Total(), compteur.Lire());
	// [/extrait]

	// [extrait:migration_usage]
	OperationSure();
	OperationSure();
	NkPrintln("opérations par l'alias de namespace sync : {}", gOperationsAgnostiques);
	// [/extrait]

	// [extrait:verification_de_type_usage]
	// Le static_assert ci-dessus a passé à la compilation.
	NkPrintln("alias identique au type cible : oui");
	// [/extrait]

	// [extrait:generique_usage]
	nkentseu::NkRecursiveMutex mutexAncien;
	nkentseu::threading::NkRecursiveMutex mutexModerne;
	nk_int32 trace = 0;
	AppelProtege(mutexAncien, [&trace]() { trace += 1; });
	AppelProtege(mutexModerne, [&trace]() { trace += 10; });
	NkPrintln("fonction générique sur les deux noms : {}", trace);
	// [/extrait]

	// [extrait:comportement_usage]
	// Le comportement récursif : deux Lock du même fil, deux Unlock ; un autre fil ne passe qu'après le second.
	nkentseu::NkRecursiveMutex ancien;
	ancien.Lock();  // Premier verrou
	ancien.Lock();  // Reprise par le même fil : permise
	ancien.Unlock(); // Décrémente le compteur
	bool autreApresUn = false;
	nkentseu::threading::NkThread premier([&](void *) {
		autreApresUn = ancien.TryLock();
		if (autreApresUn) {
			ancien.Unlock();
		}
	});
	premier.Join();
	ancien.Unlock(); // Libère réellement le mutex
	bool autreApresDeux = false;
	nkentseu::threading::NkThread second([&](void *) {
		autreApresDeux = ancien.TryLock();
		if (autreApresDeux) {
			ancien.Unlock();
		}
	});
	second.Join();
	NkPrintln("un autre fil après un seul Unlock : {}, après le second : {}", autreApresUn ? "passe" : "bloqué", autreApresDeux ? "passe" : "bloqué");
	NkPrintln("TryLock du même fil, mutex libre : {}", ancien.TryLock() ? "obtenu" : "refusé");
	ancien.Unlock();
	// [/extrait]
	return 0;
}
