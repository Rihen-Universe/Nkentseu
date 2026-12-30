/**
 * @file semaphore.cpp
 * @brief Exemple de la documentation (NKThreading) : NkSemaphore, d'après les fragments de NkSemaphore.h
 *        (a_compiler/NkSemaphore.md) rendus compilables : pool de ressources, limite de concurrence, file bornée, signal
 *        de départ, essai sans blocage, dépassement à la libération, état, jetons, bonnes pratiques, limiteur de tâches.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à semaphore.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/NkScopedLock.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// Une pause courte : attendre un sémaphore qui ne sera jamais libéré. NKThreading n'a pas de fonction de sommeil,
// et laisser les fils se chevaucher est tout ce qu'il faut ici.
void Pause(nk_uint32 millisecondes) {
	NkSemaphore jamais(0);
	(void)jamais.TryAcquireFor(millisecondes);
}

// [extrait:pool]
// Un pool de ressources limitées : le sémaphore compte les connexions libres, un mutex protège la liste.
struct Connexion {
	nk_int32 numero = 0;
	nk_int32 utilisations = 0;
};

class PoolDeConnexions {
	public:
		explicit PoolDeConnexions(nk_int32 nombre) : mSemaphore(static_cast<nk_uint32>(nombre)), mNombre(nombre) {
			mConnexions = new Connexion[static_cast<nk_size>(nombre)];
			for (nk_int32 i = 0; i < nombre; ++i) {
				mConnexions[i].numero = i;
				mLibres.PushBack(&mConnexions[i]);
			}
		}
		~PoolDeConnexions() {
			delete[] mConnexions;
		}
		Connexion *Prendre() {
			mSemaphore.Acquire(); // Attend qu'une connexion soit libre (bloquant)
			NkScopedLockMutex verrou(mMutex);
			Connexion *connexion = mLibres.Back();
			mLibres.PopBack();
			return connexion;
		}
		void Rendre(Connexion *connexion) {
			{
				NkScopedLockMutex verrou(mMutex);
				mLibres.PushBack(connexion);
			}
			(void)mSemaphore.Release(); // Libère une unité après avoir rendu la connexion
		}
		nk_int32 TotalUtilisations() const {
			nk_int32 total = 0;
			for (nk_int32 i = 0; i < mNombre; ++i) {
				total += mConnexions[i].utilisations;
			}
			return total;
		}

	private:
		NkSemaphore mSemaphore;
		NkMutex mMutex;
		Connexion *mConnexions = nullptr;
		NkVector<Connexion *> mLibres;
		nk_int32 mNombre;
};
// [/extrait]

// [extrait:concurrence]
// Au plus 4 fils à la fois dans une section coûteuse ; le délai évite d'attendre sans fin.
NkSemaphore gLimiteConcurrence(4);
NkMutex gMutexMesure;
nk_int32 gDansLaSection = 0;
nk_int32 gMaximumVu = 0;
nk_int32 gOperationsFaites = 0;

bool OperationCouteuse() {
	if (!gLimiteConcurrence.TryAcquireFor(5000)) { // délai de 5 s
		return false;
	}
	{
		NkScopedLockMutex verrou(gMutexMesure);
		++gDansLaSection;
		if (gDansLaSection > gMaximumVu) {
			gMaximumVu = gDansLaSection;
		}
	}
	Pause(10); // Section critique : au plus 4 fils ici
	{
		NkScopedLockMutex verrou(gMutexMesure);
		--gDansLaSection;
		++gOperationsFaites;
	}
	(void)gLimiteConcurrence.Release(); // Rend la place
	return true;
}
// [/extrait]

// [extrait:file_bornee]
// Une file bornée : un sémaphore compte les places libres, l'autre les éléments disponibles. La file est un NkVector
// lu par un indice de tête.
class FileBornee {
	public:
		explicit FileBornee(nk_uint32 capacite) : mPlaces(capacite), mElementsDisponibles(0), mCapacite(capacite) {}

		bool Enfiler(nk_int32 element, nk_uint32 delaiMs = 0) {
			if (delaiMs > 0) {
				if (!mPlaces.TryAcquireFor(delaiMs)) {
					return false; // Délai écoulé : file pleine
				}
			} else {
				mPlaces.Acquire(); // Bloquant sans limite
			}
			{
				NkScopedLockMutex verrou(mMutex);
				mElements.PushBack(element);
			}
			(void)mElementsDisponibles.Release(); // Un élément est disponible
			return true;
		}
		bool Defiler(nk_int32 &sortie, nk_uint32 delaiMs = 0) {
			if (delaiMs > 0) {
				if (!mElementsDisponibles.TryAcquireFor(delaiMs)) {
					return false; // Délai écoulé : file vide
				}
			} else {
				mElementsDisponibles.Acquire();
			}
			{
				NkScopedLockMutex verrou(mMutex);
				sortie = mElements[mTete++];
			}
			(void)mPlaces.Release(); // Une place de plus
			return true;
		}
		nk_uint32 Capacite() const {
			return mCapacite;
		}

	private:
		NkSemaphore mPlaces;
		NkSemaphore mElementsDisponibles;
		NkMutex mMutex;
		NkVector<nk_int32> mElements;
		nk_size mTete = 0;
		nk_uint32 mCapacite;
};
// [/extrait]

// [extrait:signal_de_depart]
// Un sémaphore à zéro comme signal de départ : les fils attendent, un seul Release(n) les libère tous.
NkSemaphore gSignalDepart(0);
NkMutex gMutexDepart;
nk_int32 gPartis = 0;

void Travailleur() {
	gSignalDepart.Acquire(); // Bloque jusqu'au Release() du fil principal
	NkScopedLockMutex verrou(gMutexDepart);
	++gPartis; // Le travail
}
// [/extrait]

// [extrait:essai_sans_blocage]
// TryAcquire : repli sans bloquer. Un second compteur dit combien de requêtes ont été remises à plus tard.
NkSemaphore gLimiteRequetes(2); // au plus 2 requêtes simultanées
nk_int32 gRemisesAPlusTard = 0;

bool EssayerRequete() {
	if (!gLimiteRequetes.TryAcquire()) {
		++gRemisesAPlusTard; // ressource occupée : remise à plus tard
		return false;
	}
	return true; // le traitement a lieu ici ; Release() à la fin, par l'appelant
}
// [/extrait]

// [extrait:depassement]
// Release rend faux quand le total dépasserait le maximum : le retour doit être lu.
bool LibererSurement(NkSemaphore &semaphore, nk_uint32 nombre) {
	if (!semaphore.Release(nombre)) {
		return false; // dépassement détecté (compte + nombre > maximum)
	}
	return true;
}
// [/extrait]

// [extrait:etat]
// L'état d'un sémaphore (valeurs instantanées : elles peuvent changer juste après la lecture).
nk_uint32 EnUsage(const NkSemaphore &semaphore) {
	return semaphore.GetMaxCount() - semaphore.GetCount();
}
// [/extrait]

// [extrait:jetons]
// Un seau à jetons. NkSemaphore::TryAcquire() ne prend pas de nombre : pour plusieurs jetons, tout ou rien par une
// boucle qui rend ce qu'elle a pris en cas d'échec.
class SeauDeJetons {
	public:
		SeauDeJetons(nk_uint32 capacite, nk_uint32 recharge) : mSemaphore(capacite, capacite), mCapacite(capacite), mRecharge(recharge) {}

		bool Consommer(nk_uint32 jetons = 1) {
			nk_uint32 pris = 0;
			while (pris < jetons && mSemaphore.TryAcquire()) {
				++pris;
			}
			if (pris < jetons) {
				if (pris > 0) {
					(void)mSemaphore.Release(pris); // Rend ce qui a été pris : tout ou rien
				}
				return false;
			}
			return true;
		}
		void Recharger() {
			const nk_uint32 aAjouter = mCapacite - mSemaphore.GetCount(); // jusqu'à la capacité
			if (aAjouter > 0) {
				(void)mSemaphore.Release(aAjouter);
			}
		}
		nk_uint32 Disponibles() const {
			return mSemaphore.GetCount();
		}
		nk_uint32 Recharge() const {
			return mRecharge;
		}

	private:
		NkSemaphore mSemaphore;
		nk_uint32 mCapacite;
		nk_uint32 mRecharge; // jetons par seconde (à gérer par un minuteur extérieur)
};
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : une classe qui rend l'unité à la destruction (RAII) ; le sémaphore ne la prête pas lui-même.
class AcquisitionPortee {
	public:
		explicit AcquisitionPortee(NkSemaphore &semaphore) : mSemaphore(semaphore), mAcquis(semaphore.TryAcquire()) {}
		~AcquisitionPortee() {
			if (mAcquis) {
				(void)mSemaphore.Release();
			}
		}
		AcquisitionPortee(const AcquisitionPortee &) = delete;
		AcquisitionPortee &operator=(const AcquisitionPortee &) = delete;
		[[nodiscard]] nk_bool Acquis() const {
			return mAcquis;
		}

	private:
		NkSemaphore &mSemaphore;
		nk_bool mAcquis;
};

bool UsageSur(NkSemaphore &semaphore) {
	AcquisitionPortee garde(semaphore);
	if (!garde.Acquis()) {
		return false; // échec : pas de Release() à faire
	}
	return true; // Release() automatique à la sortie
}

// Mauvais : l'unité est perdue au retour anticipé (appelé ici pour le montrer).
void UsageAvecFuite(NkSemaphore &semaphore, bool erreur) {
	semaphore.Acquire();
	if (erreur) {
		return; // fuite : l'unité n'est jamais rendue
	}
	(void)semaphore.Release();
}
// [/extrait]

// [extrait:limiteur]
// Un limiteur de tâches : on acquiert AVANT de soumettre au pool, la tâche rend l'unité à sa fin. Il n'y a pas
// d'exceptions dans le code Nkentseu : la tâche ne peut pas « fuir » par un throw.
class LimiteurDeTaches {
	public:
		explicit LimiteurDeTaches(nk_uint32 maxSimultanees) : mSemaphore(maxSimultanees), mMax(maxSimultanees) {}

		template <typename TTache> void SoumettreLimite(NkThreadPool &pool, TTache tache) {
			mSemaphore.Acquire(); // bloque si la limite est atteinte
			pool.Enqueue([this, tache]() mutable {
				tache();
				(void)mSemaphore.Release(); // toujours rendu à la fin
			});
		}
		// Attend que toutes les tâches soumises soient finies : on reprend toutes les unités, puis on les rend.
		void Attendre() {
			for (nk_uint32 i = 0; i < mMax; ++i) {
				mSemaphore.Acquire();
			}
			(void)mSemaphore.Release(mMax);
		}

	private:
		NkSemaphore mSemaphore;
		nk_uint32 mMax;
};
// [/extrait]

nk_int32 gSommeTaches = 0;
NkMutex gMutexTaches;

int main() {
	// [extrait:pool_usage]
	PoolDeConnexions pool(5);
	NkThread clients[8];
	for (nk_int32 c = 0; c < 8; ++c) {
		clients[c].Start([&pool](void *) {
			for (nk_int32 i = 0; i < 20; ++i) {
				Connexion *connexion = pool.Prendre();
				++connexion->utilisations;
				pool.Rendre(connexion);
			}
		});
	}
	for (nk_int32 c = 0; c < 8; ++c) {
		clients[c].Join();
	}
	NkPrintln("8 clients, 5 connexions : {} utilisations au total", pool.TotalUtilisations());
	// [/extrait]

	// [extrait:concurrence_usage]
	NkThread operateurs[8];
	for (nk_int32 t = 0; t < 8; ++t) {
		operateurs[t].Start([](void *) { (void)OperationCouteuse(); });
	}
	for (nk_int32 t = 0; t < 8; ++t) {
		operateurs[t].Join();
	}
	NkPrintln("8 fils, 4 places : {} opérations, jamais plus de 4 à la fois : {}", gOperationsFaites, gMaximumVu <= 4 ? "oui" : "non");
	NkSemaphore sansPlace(0);
	NkPrintln("TryAcquireFor(20) sans place : {}", sansPlace.TryAcquireFor(20) ? "obtenue" : "délai écoulé");
	// [/extrait]

	// [extrait:file_bornee_usage]
	FileBornee file(3);
	NkThread producteur([&file](void *) {
		for (nk_int32 i = 1; i <= 10; ++i) {
			file.Enfiler(i);
		}
	});
	nk_int32 somme = 0;
	for (nk_int32 i = 0; i < 10; ++i) {
		nk_int32 element = 0;
		if (file.Defiler(element)) {
			somme += element;
		}
	}
	producteur.Join();
	nk_int32 reste = 0;
	NkPrintln("file de capacité {} : somme des 10 éléments {}, file vide avec délai : {}", file.Capacite(), somme,
	          file.Defiler(reste, 20) ? "élément" : "délai écoulé");
	FileBornee petite(1);
	NkPrintln("file pleine : premier Enfiler {}, second avec délai {}", petite.Enfiler(1, 20) ? "accepté" : "refusé",
	          petite.Enfiler(2, 20) ? "accepté" : "refusé");
	// [/extrait]

	// [extrait:signal_de_depart_usage]
	NkThread partants[5];
	for (nk_int32 t = 0; t < 5; ++t) {
		partants[t].Start([](void *) { Travailleur(); });
	}
	NkPrintln("avant le signal, partis : {}", gPartis);
	(void)gSignalDepart.Release(5);
	for (nk_int32 t = 0; t < 5; ++t) {
		partants[t].Join();
	}
	NkPrintln("après Release(5), partis : {}", gPartis);
	// [/extrait]

	// [extrait:essai_sans_blocage_usage]
	nk_int32 acceptees = 0;
	for (nk_int32 r = 0; r < 5; ++r) {
		if (EssayerRequete()) {
			++acceptees;
		}
	}
	NkPrintln("5 requêtes, limite 2 : {} acceptées, {} remises à plus tard", acceptees, gRemisesAPlusTard);
	// [/extrait]

	// [extrait:depassement_usage]
	NkSemaphore limite(0, 10); // au plus 10 unités
	const bool dixOk = LibererSurement(limite, 10);
	const bool uneDeTrop = LibererSurement(limite, 1);
	NkPrintln("Release(10) : {}, puis Release(1) au-delà du maximum : {}", dixOk ? "accepté" : "refusé", uneDeTrop ? "accepté" : "refusé");
	// [/extrait]

	// [extrait:etat_usage]
	NkSemaphore surveille(6, 10);
	surveille.Acquire();
	surveille.Acquire();
	NkPrintln("unités libres {}, maximum {}, en usage {}", surveille.GetCount(), surveille.GetMaxCount(), EnUsage(surveille));
	// [/extrait]

	// [extrait:jetons_usage]
	SeauDeJetons seau(5, 2);
	const bool troisJetons = seau.Consommer(3);
	const bool quatreJetons = seau.Consommer(4); // il n'en reste que 2 : tout ou rien
	NkPrintln("Consommer(3) : {}, Consommer(4) avec 2 restants : {}, restants {}", troisJetons ? "oui" : "non", quatreJetons ? "oui" : "non", seau.Disponibles());
	seau.Recharger();
	NkPrintln("après Recharger : {} jetons (recharge {} par seconde)", seau.Disponibles(), seau.Recharge());
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkSemaphore unite(1);
	unite.Acquire(); // l'unique unité est prise : UsageSur ne peut pas l'acquérir
	const bool refuse = UsageSur(unite);
	(void)unite.Release();
	const bool accepte = UsageSur(unite);
	NkPrintln("UsageSur sans unité libre : {}, avec une unité : {}, unités après : {}", refuse ? "acquis" : "refusé", accepte ? "acquis" : "refusé", unite.GetCount());
	UsageAvecFuite(unite, false);
	UsageAvecFuite(unite, true);
	NkPrintln("après une fuite : {} unité(s) (une était perdue)", unite.GetCount());
	NkSemaphore sansAcquerir(1, 1);
	NkPrintln("Release sans Acquire préalable sous un maximum : {}", sansAcquerir.Release() ? "accepté" : "refusé");
	// [/extrait]

	// [extrait:limiteur_usage]
	NkThreadPool poolTaches(3);
	LimiteurDeTaches limiteur(2);
	for (nk_int32 t = 1; t <= 6; ++t) {
		limiteur.SoumettreLimite(poolTaches, [t]() {
			NkScopedLockMutex verrou(gMutexTaches);
			gSommeTaches += t;
		});
	}
	limiteur.Attendre();
	NkPrintln("6 tâches sous un limiteur de 2 : somme {}", gSommeTaches);
	poolTaches.Shutdown();
	// [/extrait]
	return 0;
}
