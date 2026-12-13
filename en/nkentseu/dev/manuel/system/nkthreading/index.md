# NKThreading: several threads, safely

Run work in other threads, protect the data they share, make them wait for each other, spread tasks over a pool and pass a result from one thread to another.


## What it is for

A program can do several things at the same time. Each thing runs in a thread. While one thread loads a file, another one can draw the screen.

The danger is data that two threads change at the same time: the result becomes wrong, with no visible error. NKThreading gives you the tools to avoid this.

- **A thread.** [[NkThread]] runs a function in another thread.
- **Locks.** [[NkMutex]], [[NkRecursiveMutex]] and [[NkReaderWriterLock]] let one thread in at a time (or several readers). [[NkScopedLock]] gives the lock back by itself.
- **Waits.** [[NkConditionVariable]], [[NkEvent]], [[NkLatch]], [[NkBarrier]] and [[NkSemaphore]] make a thread wait for a signal.
- **A pool.** [[NkThreadPool]] keeps threads ready and gives them tasks.
- **Results.** [[NkPromise]] and [[NkFuture]] pass a value from one thread to another. [[NkThreadLocal]] gives each thread its own copy of a value.

## When to use it

- You want a long job not to block the rest: [[NkThread]] or [[NkThreadPool]].
- Several threads change the same data: [[NkMutex]] with [[NkScopedLock]].
- Many threads read and few write: [[NkReaderWriterLock]].
- One thread must wait until another one is done: [[NkLatch]] or [[NkFuture]].
- You have a loop of thousands of indexes to spread out: `ParallelFor` of [[NkThreadPool]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKThreading"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKThreading/NkThread.h"                     // NkThread
#include "NKThreading/NkMutex.h"                      // NkMutex, NkRecursiveMutex, NkScopedLockMutex
#include "NKThreading/NkScopedLock.h"                 // NkScopedLock
#include "NKThreading/NkSpinLock.h"                   // NkSpinLock, NkScopedSpinLock
#include "NKThreading/NkConditionVariable.h"          // NkConditionVariable
#include "NKThreading/NkSemaphore.h"                  // NkSemaphore
#include "NKThreading/Synchronization/NkEvent.h"      // NkEvent
#include "NKThreading/Synchronization/NkLatch.h"      // NkLatch
#include "NKThreading/Synchronization/NkBarrier.h"    // NkBarrier
#include "NKThreading/Synchronization/NkReaderWriterLock.h" // NkReaderWriterLock, NkReadLock, NkWriteLock
#include "NKThreading/NkThreadPool.h"                 // NkThreadPool
#include "NKThreading/NkFuture.h"                     // NkPromise, NkFuture
#include "NKThreading/NkThreadLocal.h"                // NkThreadLocal

using namespace nkentseu;
using namespace nkentseu::threading;   // the names of NKThreading live in nkentseu::threading
```

You can also include `NKThreading/NKThreading.h`, which includes all the others in one go.

> [!attention] Two namespaces and some names that cross
> The types of NKThreading are in `nkentseu::threading`. The fixed-size types (`nk_int32`...) and `NkPrintln` are in `nkentseu`. Write both `using namespace` lines.
>
> Some names need care. `NkScopedLock`, `NkThreadLocal`, `NkPromise` and `NkFuture` exist in both namespaces, and the compiler refuses an ambiguous name: write `threading::NkScopedLock<NkMutex>`, `threading::NkThreadLocal<nk_int32>` or `threading::NkPromise<nk_int32>`. In the same way, the `NkSpinLock` of NKThreading is in `nkentseu::memory`, and NKCore also has an `NkSpinLock` in `nkentseu`: write `memory::NkSpinLock` for the one of NKThreading.

## A thread: NkThread

A [[NkThread]] starts as soon as you give it a function. The function receives a `void *` pointer that you can ignore, as in the example. When you need the result, `Join()` waits for the thread to end.

```cpp
// Le fil démarre tout de suite. La fonction reçoit un pointeur void : tu peux l'ignorer.
nk_int32 resultat = 0;
NkThread fil([&resultat](void *) {
	resultat = 6 * 7;
});
NkPrintln("le fil est joignable : {}", fil.Joinable() ? "oui" : "non");
fil.Join(); // attend la fin du fil
NkPrintln("résultat écrit par le fil : {}", resultat);
NkPrintln("après Join, joignable : {}", fil.Joinable() ? "oui" : "non");
```


To start several threads, keep them in an array and start them with `Start`. When each thread writes in its own cell, you do not need a lock.

```cpp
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
```


`GetID()` returns the identifier of a thread. `NkThread::GetCurrentThreadId()` returns the one of the thread that calls it.

```cpp
// Chaque fil a un identifiant. Dans le fil, GetCurrentThreadId() rend le sien.
NkThread::ThreadId identifiantVu = 0;
NkThread autre([&identifiantVu](void *) {
	identifiantVu = NkThread::GetCurrentThreadId();
});
const NkThread::ThreadId identifiantDuFil = autre.GetID();
autre.Join();
NkPrintln("le fil se voit avec son identifiant : {}", identifiantVu == identifiantDuFil ? "oui" : "non");
NkPrintln("le fil principal a un autre identifiant : {}", NkThread::GetCurrentThreadId() != identifiantDuFil ? "oui" : "non");
```


Other functions: `Detach()` lets the thread live alone, `Joinable()` tells if you still have to wait for it, `SetName(name)` gives it a name for the debugger, `SetPriority(value)` sets its priority between -2 (low) and 2 (high), `SetAffinity(core)` pins it on one core of the processor.

> [!attention] A thread you let go
> If a [[NkThread]] is destroyed while it is not finished and not joined, it is detached: it goes on alone. If it uses a variable of your function (captured by reference), this variable no longer exists when the function ends. Always call `Join()` before the end of the block that created the variables.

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


## Protect data: NkMutex

A [[NkMutex]] is a lock. `Lock()` takes it: if another thread holds it, you wait. `Unlock()` gives it back. If you forget `Unlock()`, the program blocks, so get into the habit of using [[NkScopedLock]]: it locks when it is created and unlocks at the end of the block, even if you leave with a `return`.

```cpp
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
```


Four threads add 5,000 times each: without a lock, the total would be wrong. With the lock, it is always 20,000.

```cpp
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
```


Two functions do not block, or not for long. `TryLock()` tries once and returns true if you got the lock. `TryLockFor(milliseconds)` tries during this time.

```cpp
NkMutex mutex;
mutex.Lock();
NkPrintln("TryLock quand le mutex est pris : {}", mutex.TryLock() ? "réussi" : "refusé");
mutex.Unlock();
NkPrintln("TryLock quand le mutex est libre : {}", mutex.TryLock() ? "réussi" : "refusé");
mutex.Unlock();
```


The same thread cannot take a [[NkMutex]] twice: it would block itself. If one of your functions calls another one and both lock, take a [[NkRecursiveMutex]]: the same thread can take it again, as long as it gives it back the same number of times.

```cpp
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
```


```cpp
Compte compte;
compte.DeposerDeuxFois(50);
NkPrintln("solde après deux dépôts de 50 : {}", compte.Solde());
```


For a very short piece of code, `memory::NkSpinLock` waits by spinning instead of sleeping, with its guard `memory::NkScopedSpinLock`. It suits a few instructions, not more.

```cpp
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
```


> [!attention] Locks cannot be copied
> [[NkMutex]], [[NkRecursiveMutex]] and the others can be neither copied nor moved. Put them in the object they protect, as in the example, or pass them by reference.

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


## Many readers, one writer: NkReaderWriterLock

When data is read often and changed rarely, a [[NkMutex]] makes the readers wait for nothing. A [[NkReaderWriterLock]] lets several readers in together, but only one writer. [[NkReadLock]] takes the lock for reading, [[NkWriteLock]] for writing, and each gives it back at the end of the block.

```cpp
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
```


```cpp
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
```


By hand: `LockRead()`, `UnlockRead()`, `LockWrite()`, `UnlockWrite()`, and the versions `TryLockRead()` and `TryLockWrite()` that return true or false without waiting.

```cpp
NkReaderWriterLock verrou;
verrou.LockRead();
NkPrintln("un deuxième lecteur entre : {}", verrou.TryLockRead() ? "oui" : "non");
verrou.UnlockRead();
NkPrintln("un écrivain entre pendant la lecture : {}", verrou.TryLockWrite() ? "oui" : "non");
verrou.UnlockRead();
NkPrintln("un écrivain entre quand tout est libre : {}", verrou.TryLockWrite() ? "oui" : "non");
NkPrintln("un lecteur entre pendant l'écriture : {}", verrou.TryLockRead() ? "oui" : "non");
verrou.UnlockWrite();
```


The names `NkSharedMutex`, `NkSharedLock` and `NkUniqueLock` are other names for [[NkReaderWriterLock]], [[NkReadLock]] and [[NkWriteLock]].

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


## Wait for a signal

### NkConditionVariable

A [[NkConditionVariable]] puts a thread to sleep until another one wakes it. You use it with a [[NkMutex]] and a [[NkScopedLockMutex]], the guard that `Wait` expects. `WaitUntil(guard, condition)` puts the thread back to sleep while the condition is false. `NotifyOne()` wakes one thread, `NotifyAll()` wakes them all. `WaitFor(guard, milliseconds)` waits at most this time.

```cpp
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
```


> [!attention] A special guard
> [[NkConditionVariable]] asks for a [[NkScopedLockMutex]]. A `NkScopedLock<NkMutex>` does not fit here.

### NkEvent

A [[NkEvent]] is a flag you can wait for. `Set()` raises it, `Wait(delay)` waits until it is raised and returns true, or false if the delay has passed. `IsSignaled()` looks without waiting. By default, a successful `Wait` puts the flag back down. To keep it raised, create it with `NkEvent event(true);`. `Reset()` lowers it, `Pulse()` only wakes the threads that are already waiting.

```cpp
// Un NkEvent est un drapeau qu'on peut attendre. Par défaut, il se remet à zéro tout seul après un Wait.
NkEvent evenement;
NkPrintln("avant Set, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
NkPrintln("Wait(10) sans signal : {}", evenement.Wait(10) ? "signalé" : "délai dépassé");
evenement.Set();
NkPrintln("après Set, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
NkPrintln("Wait(10) après Set : {}", evenement.Wait(10) ? "signalé" : "délai dépassé");
NkPrintln("après ce Wait, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
```


### NkLatch

A [[NkLatch]] has a starting counter. Each thread calls `CountDown()` when it is done. `Wait()` waits until the counter reaches zero. The counter never goes back up: a latch is used only once.

```cpp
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
```


### NkBarrier

A [[NkBarrier]] is made for an exact number of threads. Each one calls `Wait()`, and nobody goes on before all have arrived. `Wait()` returns true for one thread only, the last to arrive: it can do a common job. The barrier is then ready for the next phase.

```cpp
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
```


> [!attention] The right number of threads
> If you create a [[NkBarrier]] for 3 threads and only 2 arrive, they wait forever. Count your threads first.

### NkSemaphore

A [[NkSemaphore]] counts free places. `Acquire()` takes a place and waits if there are none left. `TryAcquire()` tries without waiting, `TryAcquireFor(delay)` tries during a delay. `Release()` gives places back and returns false if that would go over the maximum given to the constructor. `GetCount()` tells how many places are free.

```cpp
// Un NkSemaphore compte des places libres. Ici, deux places au départ.
NkSemaphore places(2);
NkPrintln("première place : {}", places.TryAcquire() ? "prise" : "aucune");
NkPrintln("deuxième place : {}", places.TryAcquire() ? "prise" : "aucune");
NkPrintln("troisième place : {}", places.TryAcquire() ? "prise" : "aucune");
NkPrintln("TryAcquireFor(10) sans place : {}", places.TryAcquireFor(10) ? "prise" : "délai dépassé");
(void)places.Release(); // rend une place
NkPrintln("places libres : {}", places.GetCount());
```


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


## A pool of threads: NkThreadPool

Creating a thread takes time. A [[NkThreadPool]] creates its threads once, then gives them tasks. `Enqueue(task)` adds a task: a function without parameters. `Join()` waits until all tasks are done. `GetNumWorkers()` tells how many threads it has, `GetTasksCompleted()` how many tasks are finished. With `NkThreadPool pool(0)` or no number, the pool takes as many threads as your processor has logical cores.

```cpp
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
```


`ParallelFor(count, function)` calls your function for each index from 0 to `count - 1`, spread over the threads. It returns at once: call `Join()` to wait for the end. The third parameter, `grainSize`, groups several indexes in one task.

```cpp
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
```


`Shutdown()` stops the pool. The destructor does it too. A task added after the stop is ignored, with no message.

```cpp
// Shutdown arrête le pool. Le destructeur l'appelle aussi : tu n'as pas besoin de l'écrire.
pool.Shutdown();
NkPrintln("pool arrêté");
```


`NkThreadPool::GetGlobal()` returns a pool shared by the whole program, created at the first call.

```cpp
// Un pool commun à tout le programme existe déjà : GetGlobal().
nk_int32 vu = 0;
NkThreadPool::GetGlobal().Enqueue([&vu]() {
	vu = 99;
});
NkThreadPool::GetGlobal().Join();
NkPrintln("le pool global a écrit : {}", vu);
```


Other functions tune the tasks: `EnqueuePriority(task, priority)` (priority from -2 to 2), `EnqueueAffinity(task, core)`, `SetWorkerPriority(value)` and `GetQueueSize()`.

> [!attention] ParallelFor copies your function
> Each task receives a copy of the function. If it changes a variable, capture it by reference (`[&total]`) and protect it with a lock, or write each index in its own cell, as in the example.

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


## Pass a result: NkPromise and NkFuture

One thread computes, another one waits for the result. The thread that computes keeps a [[NkPromise]] and calls `SetValue(value)`. The other one keeps the [[NkFuture]] given by `GetFuture()`. `Get()` waits until the value is there, then returns it. `IsReady()` looks without waiting. `WaitFor(delay)` waits at most this delay and returns false if the value has not arrived. For a signal without a value, use `NkPromise<void>` and `NkFuture<void>` (`SetValue()` with no argument).

```cpp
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
```


```cpp
// WaitFor attend au plus un délai. Rend faux si le résultat n'est pas arrivé.
threading::NkPromise<nk_int32> jamais;
threading::NkFuture<nk_int32> futurVide = jamais.GetFuture();
NkPrintln("WaitFor(20) sans résultat : {}", futurVide.WaitFor(20) ? "prêt" : "délai dépassé");
```


## One value per thread: NkThreadLocal

With a [[NkThreadLocal]], each thread sees its own copy. A thread that changes the value does not change the others. The starting value given to the constructor is the one each thread finds the first time it touches it. `Get()` returns a reference to the copy of the thread, `Set(value)` changes it.

```cpp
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
```


> [!attention] Known problem: one copy per type
> Two `NkThreadLocal<nk_int32>` objects share the same value in a thread: the copy depends on the type, not on the object. Use only one [[NkThreadLocal]] per type of value, or put several values in a structure.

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


## Going further

- The tutorial [Your first program with NKThreading](@/apprendre/nkthreading-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKThreading examples](@/guides/exemples-nkthreading).
- The [NKThreading reference](@/reference/system/nkthreading) lists every type and function, with its signature.
