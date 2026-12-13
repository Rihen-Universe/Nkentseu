# Ton premier programme avec NKThreading

En cinq étapes, tu lances un fil, tu protèges un compteur partagé, tu attends plusieurs fils, tu répartis des tâches dans un pool et tu récupères un résultat.


Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKThreading à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

Dans ton fichier C++, ces deux lignes servent à tous les exemples. Les types de NKThreading sont dans `nkentseu::threading` :

```cpp fragment
using namespace nkentseu;
using namespace nkentseu::threading;
```

## Étape 1 : lancer un fil

Un [[NkThread]] démarre dès qu'on lui donne une fonction. `Join()` attend sa fin.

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


## Étape 2 : protéger une donnée partagée

Quand plusieurs fils changent la même donnée, mets un [[NkMutex]] autour. [[NkScopedLock]] le prend au début du bloc et le rend à la fin.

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


Quatre fils ajoutent 5 000 fois :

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


## Étape 3 : attendre plusieurs fils

Un [[NkLatch]] est un compteur à rebours. Chaque fil appelle `CountDown()` en finissant, et `Wait()` rend la main quand tous ont fini.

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


## Étape 4 : un pool de fils

Plutôt que de créer un fil par tâche, donne tes tâches à un [[NkThreadPool]]. `Join()` attend qu'elles soient toutes finies.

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


Pour une boucle, `ParallelFor` répartit les indices entre les fils :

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


## Étape 5 : récupérer un résultat

Un fil écrit le résultat dans une [[NkPromise]]. Un autre le lit dans la [[NkFuture]] associée : `Get()` attend s'il le faut.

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


## Et maintenant

- Lis [NKThreading : plusieurs fils d'exécution en sécurité](@/manuel/system/nkthreading) pour les autres verrous, les événements, les barrières et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKThreading](@/guides/exemples-nkthreading).
