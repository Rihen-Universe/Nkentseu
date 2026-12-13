# Your first program with NKThreading

In five steps, you start a thread, protect a shared counter, wait for several threads, spread tasks over a pool and get a result back.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKThreading to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

In your C++ file, these two lines serve all the examples. The types of NKThreading are in `nkentseu::threading`:

```cpp fragment
using namespace nkentseu;
using namespace nkentseu::threading;
```

## Step 1: start a thread

A [[NkThread]] starts as soon as you give it a function. `Join()` waits for its end.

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


## Step 2: protect shared data

When several threads change the same data, put a [[NkMutex]] around it. [[NkScopedLock]] takes it at the start of the block and gives it back at the end.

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


Four threads add 5,000 times:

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


## Step 3: wait for several threads

A [[NkLatch]] is a countdown. Each thread calls `CountDown()` when it ends, and `Wait()` returns when all are done.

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


## Step 4: a pool of threads

Instead of creating one thread per task, give your tasks to a [[NkThreadPool]]. `Join()` waits until they are all done.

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


For a loop, `ParallelFor` spreads the indexes over the threads:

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


## Step 5: get a result

A thread writes the result in a [[NkPromise]]. Another one reads it in the matching [[NkFuture]]: `Get()` waits if needed.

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


## And now

- Read [NKThreading: several threads, safely](@/manuel/system/nkthreading) for the other locks, the events, the barriers and the traps.
- All the complete examples are in [The NKThreading examples](@/guides/exemples-nkthreading).
