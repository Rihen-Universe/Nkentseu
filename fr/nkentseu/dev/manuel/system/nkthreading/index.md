# NKThreading : plusieurs fils d'exécution en sécurité

Lancer du travail dans d'autres fils, protéger les données qu'ils partagent, les faire s'attendre, répartir des tâches dans un pool et passer un résultat d'un fil à un autre.


## À quoi il sert

Un programme peut faire plusieurs choses en même temps. Chaque chose s'exécute dans un fil. Pendant qu'un fil charge un fichier, un autre peut dessiner l'écran.

Le danger, c'est la donnée que deux fils changent en même temps : le résultat devient faux, sans erreur visible. NKThreading te donne les outils pour éviter cela.

- **Un fil.** [[NkThread]] lance une fonction dans un autre fil.
- **Des verrous.** [[NkMutex]], [[NkRecursiveMutex]] et [[NkReaderWriterLock]] laissent entrer un fil à la fois (ou plusieurs lecteurs). [[NkScopedLock]] rend le verrou tout seul.
- **Des attentes.** [[NkConditionVariable]], [[NkEvent]], [[NkLatch]], [[NkBarrier]] et [[NkSemaphore]] font attendre un fil jusqu'à un signal.
- **Un pool.** [[NkThreadPool]] garde des fils prêts et leur donne des tâches.
- **Des résultats.** [[NkPromise]] et [[NkFuture]] passent une valeur d'un fil à un autre. [[NkThreadLocal]] donne à chaque fil sa propre copie d'une valeur.

## Quand l'utiliser

- Tu veux qu'un travail long ne bloque pas le reste : [[NkThread]] ou [[NkThreadPool]].
- Plusieurs fils changent la même donnée : [[NkMutex]] avec [[NkScopedLock]].
- Beaucoup de fils lisent, peu écrivent : [[NkReaderWriterLock]].
- Un fil doit attendre qu'un autre ait fini : [[NkLatch]] ou [[NkFuture]].
- Tu as une boucle de milliers d'indices à répartir : `ParallelFor` de [[NkThreadPool]].

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKThreading"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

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
using namespace nkentseu::threading;   // les noms de NKThreading vivent dans nkentseu::threading
```

Tu peux aussi inclure `NKThreading/NKThreading.h`, qui inclut tout le reste d'un coup.

> [!attention] Deux espaces de noms et deux noms qui se croisent
> Les types de NKThreading sont dans `nkentseu::threading`. Les types de taille fixe (`nk_int32`...) et `NkPrintln` sont dans `nkentseu`. Écris les deux lignes `using namespace`.
>
> Certains noms demandent un soin. `NkScopedLock`, `NkThreadLocal`, `NkPromise` et `NkFuture` existent dans les deux espaces de noms, et le compilateur refuse un nom ambigu : écris `threading::NkScopedLock<NkMutex>`, `threading::NkThreadLocal<nk_int32>` ou `threading::NkPromise<nk_int32>`. De même, `NkSpinLock` de NKThreading est dans `nkentseu::memory`, et NKCore a aussi un `NkSpinLock` dans `nkentseu` : écris `memory::NkSpinLock` pour celui de NKThreading.

## Un fil : NkThread

Un [[NkThread]] démarre dès que tu lui donnes une fonction. La fonction reçoit un pointeur `void *` que tu peux ignorer, comme dans l'exemple. Quand tu as besoin du résultat, `Join()` attend la fin du fil.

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


Pour lancer plusieurs fils, garde-les dans un tableau et lance-les avec `Start`. Quand chaque fil écrit dans sa propre case, tu n'as pas besoin de verrou.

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


`GetID()` rend l'identifiant d'un fil. `NkThread::GetCurrentThreadId()` rend celui du fil qui l'appelle.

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


Autres fonctions : `Detach()` laisse le fil vivre seul, `Joinable()` dit s'il faut encore l'attendre, `SetName(nom)` lui donne un nom pour le débogueur, `SetPriority(valeur)` règle sa priorité entre -2 (basse) et 2 (haute), `SetAffinity(coeur)` le colle sur un coeur du processeur.

> [!attention] Un fil qu'on laisse partir
> Si un [[NkThread]] est détruit alors qu'il n'est pas fini et pas rejoint, il est détaché : il continue seul. S'il utilise une variable de ta fonction (capturée par référence), cette variable n'existe plus quand la fonction se termine. Appelle toujours `Join()` avant la fin du bloc qui a créé les variables.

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


## Protéger une donnée : NkMutex

Un [[NkMutex]] est un verrou. `Lock()` le prend : si un autre fil le tient, tu attends. `Unlock()` le rend. Oublier `Unlock()` bloque le programme, donc prends plutôt l'habitude de [[NkScopedLock]] : il verrouille à sa création et déverrouille à la fin du bloc, même si tu sors par un `return`.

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


Quatre fils ajoutent 5 000 fois chacun : sans verrou, le total serait faux. Avec le verrou, il est toujours 20 000.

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


Deux fonctions ne bloquent pas, ou pas longtemps. `TryLock()` essaie une fois et rend vrai si tu as le verrou. `TryLockFor(millisecondes)` essaie pendant ce délai.

```cpp
NkMutex mutex;
mutex.Lock();
NkPrintln("TryLock quand le mutex est pris : {}", mutex.TryLock() ? "réussi" : "refusé");
mutex.Unlock();
NkPrintln("TryLock quand le mutex est libre : {}", mutex.TryLock() ? "réussi" : "refusé");
mutex.Unlock();
```


Un [[NkMutex]] ne se prend pas deux fois par le même fil : il se bloquerait lui-même. Si une de tes fonctions en appelle une autre et que les deux verrouillent, prends un [[NkRecursiveMutex]] : le même fil peut le reprendre, à condition de le rendre autant de fois.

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


Pour une section de code très courte, `memory::NkSpinLock` attend en tournant au lieu de dormir, avec sa garde `memory::NkScopedSpinLock`. Il convient à quelques instructions, pas plus.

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


> [!attention] Les verrous ne se copient pas
> [[NkMutex]], [[NkRecursiveMutex]] et les autres ne se copient ni ne se déplacent. Mets-les dans l'objet qu'ils protègent, comme dans l'exemple, ou passe-les par référence.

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


## Beaucoup de lecteurs, un écrivain : NkReaderWriterLock

Quand une donnée est lue souvent et changée rarement, un [[NkMutex]] fait attendre les lecteurs pour rien. Un [[NkReaderWriterLock]] laisse entrer plusieurs lecteurs ensemble, mais un écrivain seul. [[NkReadLock]] prend le verrou en lecture, [[NkWriteLock]] en écriture, et chacun le rend à la fin du bloc.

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


À la main : `LockRead()`, `UnlockRead()`, `LockWrite()`, `UnlockWrite()`, et leurs versions `TryLockRead()` et `TryLockWrite()` qui rendent vrai ou faux sans attendre.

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


Les noms `NkSharedMutex`, `NkSharedLock` et `NkUniqueLock` sont d'autres noms pour [[NkReaderWriterLock]], [[NkReadLock]] et [[NkWriteLock]].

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


## Attendre un signal

### NkConditionVariable

Une [[NkConditionVariable]] endort un fil jusqu'à ce qu'un autre le réveille. Tu l'utilises avec un [[NkMutex]] et une [[NkScopedLockMutex]], la garde que `Wait` attend. `WaitUntil(garde, condition)` rendort le fil tant que la condition est fausse. `NotifyOne()` réveille un fil, `NotifyAll()` les réveille tous. `WaitFor(garde, millisecondes)` attend au plus ce délai.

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


> [!attention] Une garde particulière
> [[NkConditionVariable]] demande une [[NkScopedLockMutex]]. Un `NkScopedLock<NkMutex>` ne convient pas ici.

### NkEvent

Un [[NkEvent]] est un drapeau qu'on peut attendre. `Set()` le lève, `Wait(délai)` attend qu'il soit levé et rend vrai, ou faux si le délai est passé. `IsSignaled()` regarde sans attendre. Par défaut, un `Wait` réussi remet le drapeau à zéro. Pour qu'il reste levé, crée-le avec `NkEvent evenement(true);`. `Reset()` le baisse, `Pulse()` ne réveille que les fils qui attendent déjà.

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

Un [[NkLatch]] a un compteur de départ. Chaque fil appelle `CountDown()` quand il a fini. `Wait()` attend que le compteur arrive à zéro. Le compteur ne remonte jamais : un loquet sert une seule fois.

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

Une [[NkBarrier]] est faite pour un nombre précis de fils. Chacun appelle `Wait()`, et personne ne continue avant que tous soient arrivés. `Wait()` rend vrai pour un seul fil, le dernier arrivé : c'est lui qui peut faire un travail commun. La barrière sert ensuite pour la phase suivante.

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


> [!attention] Le bon nombre de fils
> Si tu crées une [[NkBarrier]] pour 3 fils et que seuls 2 arrivent, ils attendent pour toujours. Compte tes fils avant.

### NkSemaphore

Un [[NkSemaphore]] compte des places libres. `Acquire()` prend une place et attend s'il n'y en a plus. `TryAcquire()` essaie sans attendre, `TryAcquireFor(délai)` essaie pendant un délai. `Release()` rend des places et rend faux si cela dépasserait le maximum donné au constructeur. `GetCount()` dit combien de places sont libres.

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


## Un pool de fils : NkThreadPool

Créer un fil coûte du temps. Un [[NkThreadPool]] crée ses fils une fois, puis leur donne des tâches. `Enqueue(tâche)` ajoute une tâche : une fonction sans paramètre. `Join()` attend que toutes les tâches soient finies. `GetNumWorkers()` dit combien de fils il a, `GetTasksCompleted()` combien de tâches sont terminées. Avec `NkThreadPool pool(0)` ou sans nombre, le pool prend autant de fils que ton processeur a de coeurs logiques.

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


`ParallelFor(nombre, fonction)` appelle ta fonction pour chaque indice de 0 à `nombre - 1`, répartis entre les fils. Elle rend la main tout de suite : appelle `Join()` pour attendre la fin. Le troisième paramètre, `grainSize`, regroupe plusieurs indices dans une même tâche.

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


`Shutdown()` arrête le pool. Le destructeur le fait aussi. Une tâche ajoutée après l'arrêt est ignorée, sans message.

```cpp
// Shutdown arrête le pool. Le destructeur l'appelle aussi : tu n'as pas besoin de l'écrire.
pool.Shutdown();
NkPrintln("pool arrêté");
```


`NkThreadPool::GetGlobal()` rend un pool commun à tout le programme, créé au premier appel.

```cpp
// Un pool commun à tout le programme existe déjà : GetGlobal().
nk_int32 vu = 0;
NkThreadPool::GetGlobal().Enqueue([&vu]() {
	vu = 99;
});
NkThreadPool::GetGlobal().Join();
NkPrintln("le pool global a écrit : {}", vu);
```


D'autres fonctions règlent les tâches : `EnqueuePriority(tâche, priorité)` (priorité de -2 à 2), `EnqueueAffinity(tâche, coeur)`, `SetWorkerPriority(valeur)` et `GetQueueSize()`.

> [!attention] ParallelFor copie ta fonction
> Chaque tâche reçoit une copie de la fonction. Si elle change une variable, capture-la par référence (`[&total]`) et protège-la avec un verrou, ou écris chaque indice dans sa propre case, comme dans l'exemple.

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


## Passer un résultat : NkPromise et NkFuture

Un fil calcule, un autre attend le résultat. Le fil qui calcule garde une [[NkPromise]] et appelle `SetValue(valeur)`. L'autre garde la [[NkFuture]] obtenue par `GetFuture()`. `Get()` attend que la valeur soit là, puis la rend. `IsReady()` regarde sans attendre. `WaitFor(délai)` attend au plus ce délai et rend faux si la valeur n'est pas arrivée. Pour un signal sans valeur, utilise `NkPromise<void>` et `NkFuture<void>` (`SetValue()` sans argument).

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


## Une valeur par fil : NkThreadLocal

Avec un [[NkThreadLocal]], chaque fil voit sa propre copie. Un fil qui change la valeur ne change pas celle des autres. La valeur de départ donnée au constructeur est celle que chaque fil trouve la première fois qu'il y touche. `Get()` rend une référence à la copie du fil, `Set(valeur)` la change.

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


> [!attention] Problème connu : un seul exemplaire par type
> Deux objets `NkThreadLocal<nk_int32>` partagent la même valeur dans un fil : la copie dépend du type, pas de l'objet. N'utilise qu'un [[NkThreadLocal]] par type de valeur, ou range plusieurs valeurs dans une structure.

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


## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKThreading](@/apprendre/nkthreading-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKThreading](@/guides/exemples-nkthreading).
- La [référence de NKThreading](@/reference/system/nkthreading) liste chaque type et chaque fonction, avec sa signature.
