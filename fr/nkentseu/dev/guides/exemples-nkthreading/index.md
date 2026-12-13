# Les exemples de NKThreading

Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.


Chaque exemple est un fichier de `Docs/exemples/System/NKThreading/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Lancer des fils et les attendre

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKThreading) : NkThread, lancer du travail dans un autre fil et l'attendre.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fils.attendu.

#include "NKThreading/NkThread.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// Le fil démarre tout de suite. La fonction reçoit un pointeur void : tu peux l'ignorer.
	nk_int32 resultat = 0;
	NkThread fil([&resultat](void *) {
		resultat = 6 * 7;
	});
	NkPrintln("le fil est joignable : {}", fil.Joinable() ? "oui" : "non");
	fil.Join(); // attend la fin du fil
	NkPrintln("résultat écrit par le fil : {}", resultat);
	NkPrintln("après Join, joignable : {}", fil.Joinable() ? "oui" : "non");

	// Chaque fil écrit dans SA case : aucun fil ne touche la case d'un autre, donc aucun verrou n'est nécessaire.
	constexpr nk_int32 NOMBRE = 4;
	nk_int32 carres[NOMBRE] = {0, 0, 0, 0};
	NkThread fils[NOMBRE];
	for (nk_int32 numero = 0; numero < NOMBRE; ++numero) {
		fils[numero].Start([&carres, numero](void *) {
			carres[numero] = numero * numero;
		});
	}
	for (nk_int32 numero = 0; numero < NOMBRE; ++numero) {
		fils[numero].Join();
	}
	for (nk_int32 numero = 0; numero < NOMBRE; ++numero) {
		NkPrintln("  carré de {} = {}", numero, carres[numero]);
	}

	// Chaque fil a un identifiant. Dans le fil, GetCurrentThreadId() rend le sien.
	NkThread::ThreadId identifiantVu = 0;
	NkThread autre([&identifiantVu](void *) {
		identifiantVu = NkThread::GetCurrentThreadId();
	});
	const NkThread::ThreadId identifiantDuFil = autre.GetID();
	autre.Join();
	NkPrintln("le fil se voit avec son identifiant : {}", identifiantVu == identifiantDuFil ? "oui" : "non");
	NkPrintln("le fil principal a un autre identifiant : {}", NkThread::GetCurrentThreadId() != identifiantDuFil ? "oui" : "non");
	return 0;
}
```

Sortie :

```text
le fil est joignable : oui
résultat écrit par le fil : 42
après Join, joignable : non
  carré de 0 = 0
  carré de 1 = 1
  carré de 2 = 4
  carré de 3 = 9
le fil se voit avec son identifiant : oui
le fil principal a un autre identifiant : oui
```


## Protéger une donnée partagée

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKThreading) : protéger une donnée partagée avec NkMutex, NkScopedLock,
// NkRecursiveMutex et NkSpinLock.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à verrous.attendu.

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkRecursiveMutex.h"
#include "NKThreading/NkSpinLock.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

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

int main() {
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

	NkMutex mutex;
	mutex.Lock();
	NkPrintln("TryLock quand le mutex est pris : {}", mutex.TryLock() ? "réussi" : "refusé");
	mutex.Unlock();
	NkPrintln("TryLock quand le mutex est libre : {}", mutex.TryLock() ? "réussi" : "refusé");
	mutex.Unlock();

	Compte compte;
	compte.DeposerDeuxFois(50);
	NkPrintln("solde après deux dépôts de 50 : {}", compte.Solde());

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
	return 0;
}
```

Sortie :

```text
4 fils x 5000 ajouts = 20000
TryLock quand le mutex est pris : refusé
TryLock quand le mutex est libre : réussi
solde après deux dépôts de 50 : 100
total avec le verrou court : 10000
```


## Faire attendre un fil

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKThreading) : faire attendre un fil jusqu'à un signal, avec NkConditionVariable,
// NkEvent, NkLatch, NkBarrier et NkSemaphore.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à attendre.attendu.

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/Synchronization/NkEvent.h"
#include "NKThreading/Synchronization/NkLatch.h"
#include "NKThreading/Synchronization/NkBarrier.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// Un fil attend qu'une donnée soit prête. Le mutex protège la donnée, la condition réveille l'attendeur.
	NkMutex mutex;
	NkConditionVariable condition;
	nk_bool prete = false;
	nk_int32 donnee = 0;

	NkThread attendeur([&](void *) {
		NkScopedLockMutex garde(mutex);
		condition.WaitUntil(garde, [&]() { return prete; }); // rendort le fil tant que prete est faux
		NkPrintln("l'attendeur lit la donnée : {}", donnee);
	});

	{
		NkScopedLockMutex garde(mutex);
		donnee = 123;
		prete = true;
	}
	condition.NotifyOne(); // réveille un fil qui attend
	attendeur.Join();

	// Un NkEvent est un drapeau qu'on peut attendre. Par défaut, il se remet à zéro tout seul après un Wait.
	NkEvent evenement;
	NkPrintln("avant Set, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
	NkPrintln("Wait(10) sans signal : {}", evenement.Wait(10) ? "signalé" : "délai dépassé");
	evenement.Set();
	NkPrintln("après Set, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
	NkPrintln("Wait(10) après Set : {}", evenement.Wait(10) ? "signalé" : "délai dépassé");
	NkPrintln("après ce Wait, signalé : {}", evenement.IsSignaled() ? "oui" : "non");

	// Un NkLatch attend que N fils aient fini leur part. Le compteur ne remonte jamais.
	NkLatch loquet(3);
	nk_int32 parts[3] = {0, 0, 0};
	NkThread travailleurs[3];
	for (nk_int32 i = 0; i < 3; ++i) {
		travailleurs[i].Start([&loquet, &parts, i](void *) {
			parts[i] = (i + 1) * 10;
			loquet.CountDown();
		});
	}
	(void)loquet.Wait(); // rend vrai quand le compteur est à zéro
	NkPrintln("loquet prêt : {}, somme des parts : {}", loquet.IsReady() ? "oui" : "non", parts[0] + parts[1] + parts[2]);
	for (nk_int32 i = 0; i < 3; ++i) {
		travailleurs[i].Join();
	}

	// Une NkBarrier fait attendre tous les fils au même endroit. Wait rend vrai pour UN seul fil par phase.
	NkBarrier barriere(3);
	nk_int32 phase1[3] = {0, 0, 0};
	nk_int32 sommesVues[3] = {0, 0, 0};
	nk_int32 chefs[3] = {0, 0, 0};
	NkThread equipe[3];
	for (nk_int32 i = 0; i < 3; ++i) {
		equipe[i].Start([&barriere, &phase1, &sommesVues, &chefs, i](void *) {
			phase1[i] = i + 1;               // phase 1 : chacun écrit sa valeur
			chefs[i] = barriere.Wait() ? 1 : 0; // tous attendent ici
			sommesVues[i] = phase1[0] + phase1[1] + phase1[2]; // phase 2 : tout le monde voit les trois valeurs
		});
	}
	for (nk_int32 i = 0; i < 3; ++i) {
		equipe[i].Join();
	}
	NkPrintln("sommes vues : {} {} {}", sommesVues[0], sommesVues[1], sommesVues[2]);
	NkPrintln("fils qui ont reçu vrai : {}", chefs[0] + chefs[1] + chefs[2]);

	// Un NkSemaphore compte des places libres. Ici, deux places au départ.
	NkSemaphore places(2);
	NkPrintln("première place : {}", places.TryAcquire() ? "prise" : "aucune");
	NkPrintln("deuxième place : {}", places.TryAcquire() ? "prise" : "aucune");
	NkPrintln("troisième place : {}", places.TryAcquire() ? "prise" : "aucune");
	NkPrintln("TryAcquireFor(10) sans place : {}", places.TryAcquireFor(10) ? "prise" : "délai dépassé");
	(void)places.Release(); // rend une place
	NkPrintln("places libres : {}", places.GetCount());
	return 0;
}
```

Sortie :

```text
l'attendeur lit la donnée : 123
avant Set, signalé : non
Wait(10) sans signal : délai dépassé
après Set, signalé : oui
Wait(10) après Set : signalé
après ce Wait, signalé : non
loquet prêt : oui, somme des parts : 60
sommes vues : 6 6 6
fils qui ont reçu vrai : 1
première place : prise
deuxième place : prise
troisième place : aucune
TryAcquireFor(10) sans place : délai dépassé
places libres : 1
```


## Beaucoup de lecteurs, un écrivain

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKThreading) : beaucoup de lecteurs, un seul écrivain, avec NkReaderWriterLock.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à lecture_ecriture.attendu.

#include "NKThreading/NkThread.h"
#include "NKThreading/Synchronization/NkReaderWriterLock.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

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

int main() {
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

	NkReaderWriterLock verrou;
	verrou.LockRead();
	NkPrintln("un deuxième lecteur entre : {}", verrou.TryLockRead() ? "oui" : "non");
	verrou.UnlockRead();
	NkPrintln("un écrivain entre pendant la lecture : {}", verrou.TryLockWrite() ? "oui" : "non");
	verrou.UnlockRead();
	NkPrintln("un écrivain entre quand tout est libre : {}", verrou.TryLockWrite() ? "oui" : "non");
	NkPrintln("un lecteur entre pendant l'écriture : {}", verrou.TryLockRead() ? "oui" : "non");
	verrou.UnlockWrite();
	return 0;
}
```

Sortie :

```text
valeur au départ : 1
valeur après Changer(5) : 5
lectures des trois fils : 5 5 5
un deuxième lecteur entre : oui
un écrivain entre pendant la lecture : non
un écrivain entre quand tout est libre : oui
un lecteur entre pendant l'écriture : non
```


## Un pool de fils

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKThreading) : NkThreadPool, des fils déjà prêts à qui on donne des tâches.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à pool.attendu.

#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// Un pool de 2 fils. Enqueue donne une tâche ; Join attend que toutes les tâches soient finies.
	NkThreadPool pool(2);
	NkPrintln("nombre de fils du pool : {}", pool.GetNumWorkers());

	NkMutex mutex;
	nk_int32 somme = 0;
	for (nk_int32 i = 1; i <= 10; ++i) {
		pool.Enqueue([&mutex, &somme, i]() {
			threading::NkScopedLock<NkMutex> garde(mutex);
			somme += i;
		});
	}
	pool.Join();
	NkPrintln("somme de 1 à 10 calculée par le pool : {}", somme);
	NkPrintln("tâches terminées : {}", pool.GetTasksCompleted());

	// ParallelFor coupe une boucle entre les fils. Chaque indice écrit sa propre case : pas de verrou.
	constexpr nk_size TAILLE = 8;
	nk_int32 doubles[TAILLE] = {0, 0, 0, 0, 0, 0, 0, 0};
	pool.ParallelFor(TAILLE, [&doubles](nk_size indice) {
		doubles[indice] = static_cast<nk_int32>(indice) * 2;
	});
	pool.Join();
	nk_int32 total = 0;
	for (nk_size i = 0; i < TAILLE; ++i) {
		total += doubles[i];
	}
	NkPrintln("doubles : {} {} {} {} {} {} {} {}", doubles[0], doubles[1], doubles[2], doubles[3], doubles[4], doubles[5], doubles[6], doubles[7]);
	NkPrintln("total : {}", total);

	// Shutdown arrête le pool. Le destructeur l'appelle aussi : tu n'as pas besoin de l'écrire.
	pool.Shutdown();
	NkPrintln("pool arrêté");

	// Un pool commun à tout le programme existe déjà : GetGlobal().
	nk_int32 vu = 0;
	NkThreadPool::GetGlobal().Enqueue([&vu]() {
		vu = 99;
	});
	NkThreadPool::GetGlobal().Join();
	NkPrintln("le pool global a écrit : {}", vu);
	return 0;
}
```

Sortie :

```text
nombre de fils du pool : 2
somme de 1 à 10 calculée par le pool : 55
tâches terminées : 10
doubles : 0 2 4 6 8 10 12 14
total : 56
pool arrêté
le pool global a écrit : 99
```


## Résultats entre fils et valeur par fil

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKThreading) : NkPromise et NkFuture (passer un résultat d'un fil à un autre),
// NkThreadLocal (une valeur par fil).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à futurs.attendu.

#include "NKThreading/NkThread.h"
#include "NKThreading/NkFuture.h"
#include "NKThreading/NkThreadLocal.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// Une NkPromise écrit le résultat ; la NkFuture associée le lit. Get attend si le résultat n'est pas prêt.
	threading::NkPromise<nk_int32> promesse;
	threading::NkFuture<nk_int32> futur = promesse.GetFuture();
	NkPrintln("résultat prêt au départ : {}", futur.IsReady() ? "oui" : "non");

	NkThread calculateur([&promesse](void *) {
		promesse.SetValue(6 * 7);
	});
	NkPrintln("résultat reçu par Get : {}", futur.Get()); // attend, puis rend 42
	calculateur.Join();
	NkPrintln("résultat prêt après : {}", futur.IsReady() ? "oui" : "non");

	// WaitFor attend au plus un délai. Rend faux si le résultat n'est pas arrivé.
	threading::NkPromise<nk_int32> jamais;
	threading::NkFuture<nk_int32> futurVide = jamais.GetFuture();
	NkPrintln("WaitFor(20) sans résultat : {}", futurVide.WaitFor(20) ? "prêt" : "délai dépassé");

	// NkThreadLocal : chaque fil voit SA copie de la valeur, avec la valeur de départ donnée au constructeur.
	threading::NkThreadLocal<nk_int32> compteurLocal(100);
	compteurLocal.Set(compteurLocal.Get() + 1); // fil principal : 101
	nk_int32 vuParLeFil = 0;
	NkThread fil([&compteurLocal, &vuParLeFil](void *) {
		vuParLeFil = compteurLocal.Get(); // le fil part de 100, pas de 101
		compteurLocal.Set(vuParLeFil + 5);
	});
	fil.Join();
	NkPrintln("le fil principal voit : {}", compteurLocal.Get());
	NkPrintln("l'autre fil voyait au départ : {}", vuParLeFil);
	return 0;
}
```

Sortie :

```text
résultat prêt au départ : non
résultat reçu par Get : 42
résultat prêt après : oui
WaitFor(20) sans résultat : délai dépassé
le fil principal voit : 101
l'autre fil voyait au départ : 100
```

