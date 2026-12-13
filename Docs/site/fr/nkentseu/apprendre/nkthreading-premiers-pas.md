---
titre: Ton premier programme avec NKThreading
resume: En cinq étapes, tu lances un fil, tu protèges un compteur partagé, tu attends plusieurs fils, tu répartis des tâches dans un pool et tu récupères un résultat.
ordre: 50
versions: dev
cles: tutoriel premiers pas fil thread mutex pool futur loquet
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:System/NKThreading/fils#demarrer}}

## Étape 2 : protéger une donnée partagée

Quand plusieurs fils changent la même donnée, mets un [[NkMutex]] autour. [[NkScopedLock]] le prend au début du bloc et le rend à la fin.

{{extrait:System/NKThreading/verrous#compteur}}

Quatre fils ajoutent 5 000 fois :

{{extrait:System/NKThreading/verrous#fils}}

## Étape 3 : attendre plusieurs fils

Un [[NkLatch]] est un compteur à rebours. Chaque fil appelle `CountDown()` en finissant, et `Wait()` rend la main quand tous ont fini.

{{extrait:System/NKThreading/attendre#loquet}}

## Étape 4 : un pool de fils

Plutôt que de créer un fil par tâche, donne tes tâches à un [[NkThreadPool]]. `Join()` attend qu'elles soient toutes finies.

{{extrait:System/NKThreading/pool#taches}}

Pour une boucle, `ParallelFor` répartit les indices entre les fils :

{{extrait:System/NKThreading/pool#boucle}}

## Étape 5 : récupérer un résultat

Un fil écrit le résultat dans une [[NkPromise]]. Un autre le lit dans la [[NkFuture]] associée : `Get()` attend s'il le faut.

{{extrait:System/NKThreading/futurs#promesse}}

## Et maintenant

- Lis [NKThreading : plusieurs fils d'exécution en sécurité](@/manuel/system/nkthreading) pour les autres verrous, les événements, les barrières et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKThreading](@/guides/exemples-nkthreading).
