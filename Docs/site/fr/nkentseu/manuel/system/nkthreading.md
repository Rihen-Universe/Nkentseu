---
titre: NKThreading : plusieurs fils d'exécution en sécurité
resume: Lancer du travail dans d'autres fils, protéger les données qu'ils partagent, les faire s'attendre, répartir des tâches dans un pool et passer un résultat d'un fil à un autre.
ordre: 50
versions: dev
cles: thread fil mutex verrou spinlock semaphore condition evenement barriere loquet pool futur promesse parallele concurrence
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:System/NKThreading/fils#demarrer}}

Pour lancer plusieurs fils, garde-les dans un tableau et lance-les avec `Start`. Quand chaque fil écrit dans sa propre case, tu n'as pas besoin de verrou.

{{extrait:System/NKThreading/fils#plusieurs}}

`GetID()` rend l'identifiant d'un fil. `NkThread::GetCurrentThreadId()` rend celui du fil qui l'appelle.

{{extrait:System/NKThreading/fils#identifiant}}

Autres fonctions : `Detach()` laisse le fil vivre seul, `Joinable()` dit s'il faut encore l'attendre, `SetName(nom)` lui donne un nom pour le débogueur, `SetPriority(valeur)` règle sa priorité entre -2 (basse) et 2 (haute), `SetAffinity(coeur)` le colle sur un coeur du processeur.

> [!attention] Un fil qu'on laisse partir
> Si un [[NkThread]] est détruit alors qu'il n'est pas fini et pas rejoint, il est détaché : il continue seul. S'il utilise une variable de ta fonction (capturée par référence), cette variable n'existe plus quand la fonction se termine. Appelle toujours `Join()` avant la fin du bloc qui a créé les variables.

{{exemple:System/NKThreading/fils}}

## Protéger une donnée : NkMutex

Un [[NkMutex]] est un verrou. `Lock()` le prend : si un autre fil le tient, tu attends. `Unlock()` le rend. Oublier `Unlock()` bloque le programme, donc prends plutôt l'habitude de [[NkScopedLock]] : il verrouille à sa création et déverrouille à la fin du bloc, même si tu sors par un `return`.

{{extrait:System/NKThreading/verrous#compteur}}

Quatre fils ajoutent 5 000 fois chacun : sans verrou, le total serait faux. Avec le verrou, il est toujours 20 000.

{{extrait:System/NKThreading/verrous#fils}}

Deux fonctions ne bloquent pas, ou pas longtemps. `TryLock()` essaie une fois et rend vrai si tu as le verrou. `TryLockFor(millisecondes)` essaie pendant ce délai.

{{extrait:System/NKThreading/verrous#essayer}}

Un [[NkMutex]] ne se prend pas deux fois par le même fil : il se bloquerait lui-même. Si une de tes fonctions en appelle une autre et que les deux verrouillent, prends un [[NkRecursiveMutex]] : le même fil peut le reprendre, à condition de le rendre autant de fois.

{{extrait:System/NKThreading/verrous#recursif}}

{{extrait:System/NKThreading/verrous#recursif_usage}}

Pour une section de code très courte, `memory::NkSpinLock` attend en tournant au lieu de dormir, avec sa garde `memory::NkScopedSpinLock`. Il convient à quelques instructions, pas plus.

{{extrait:System/NKThreading/verrous#spin}}

> [!attention] Les verrous ne se copient pas
> [[NkMutex]], [[NkRecursiveMutex]] et les autres ne se copient ni ne se déplacent. Mets-les dans l'objet qu'ils protègent, comme dans l'exemple, ou passe-les par référence.

{{exemple:System/NKThreading/verrous}}

## Beaucoup de lecteurs, un écrivain : NkReaderWriterLock

Quand une donnée est lue souvent et changée rarement, un [[NkMutex]] fait attendre les lecteurs pour rien. Un [[NkReaderWriterLock]] laisse entrer plusieurs lecteurs ensemble, mais un écrivain seul. [[NkReadLock]] prend le verrou en lecture, [[NkWriteLock]] en écriture, et chacun le rend à la fin du bloc.

{{extrait:System/NKThreading/lecture_ecriture#reglage}}

{{extrait:System/NKThreading/lecture_ecriture#usage}}

À la main : `LockRead()`, `UnlockRead()`, `LockWrite()`, `UnlockWrite()`, et leurs versions `TryLockRead()` et `TryLockWrite()` qui rendent vrai ou faux sans attendre.

{{extrait:System/NKThreading/lecture_ecriture#essayer}}

Les noms `NkSharedMutex`, `NkSharedLock` et `NkUniqueLock` sont d'autres noms pour [[NkReaderWriterLock]], [[NkReadLock]] et [[NkWriteLock]].

{{exemple:System/NKThreading/lecture_ecriture}}

## Attendre un signal

### NkConditionVariable

Une [[NkConditionVariable]] endort un fil jusqu'à ce qu'un autre le réveille. Tu l'utilises avec un [[NkMutex]] et une [[NkScopedLockMutex]], la garde que `Wait` attend. `WaitUntil(garde, condition)` rendort le fil tant que la condition est fausse. `NotifyOne()` réveille un fil, `NotifyAll()` les réveille tous. `WaitFor(garde, millisecondes)` attend au plus ce délai.

{{extrait:System/NKThreading/attendre#condition}}

> [!attention] Une garde particulière
> [[NkConditionVariable]] demande une [[NkScopedLockMutex]]. Un `NkScopedLock<NkMutex>` ne convient pas ici.

### NkEvent

Un [[NkEvent]] est un drapeau qu'on peut attendre. `Set()` le lève, `Wait(délai)` attend qu'il soit levé et rend vrai, ou faux si le délai est passé. `IsSignaled()` regarde sans attendre. Par défaut, un `Wait` réussi remet le drapeau à zéro. Pour qu'il reste levé, crée-le avec `NkEvent evenement(true);`. `Reset()` le baisse, `Pulse()` ne réveille que les fils qui attendent déjà.

{{extrait:System/NKThreading/attendre#evenement}}

### NkLatch

Un [[NkLatch]] a un compteur de départ. Chaque fil appelle `CountDown()` quand il a fini. `Wait()` attend que le compteur arrive à zéro. Le compteur ne remonte jamais : un loquet sert une seule fois.

{{extrait:System/NKThreading/attendre#loquet}}

### NkBarrier

Une [[NkBarrier]] est faite pour un nombre précis de fils. Chacun appelle `Wait()`, et personne ne continue avant que tous soient arrivés. `Wait()` rend vrai pour un seul fil, le dernier arrivé : c'est lui qui peut faire un travail commun. La barrière sert ensuite pour la phase suivante.

{{extrait:System/NKThreading/attendre#barriere}}

> [!attention] Le bon nombre de fils
> Si tu crées une [[NkBarrier]] pour 3 fils et que seuls 2 arrivent, ils attendent pour toujours. Compte tes fils avant.

### NkSemaphore

Un [[NkSemaphore]] compte des places libres. `Acquire()` prend une place et attend s'il n'y en a plus. `TryAcquire()` essaie sans attendre, `TryAcquireFor(délai)` essaie pendant un délai. `Release()` rend des places et rend faux si cela dépasserait le maximum donné au constructeur. `GetCount()` dit combien de places sont libres.

{{extrait:System/NKThreading/attendre#semaphore}}

{{exemple:System/NKThreading/attendre}}

## Un pool de fils : NkThreadPool

Créer un fil coûte du temps. Un [[NkThreadPool]] crée ses fils une fois, puis leur donne des tâches. `Enqueue(tâche)` ajoute une tâche : une fonction sans paramètre. `Join()` attend que toutes les tâches soient finies. `GetNumWorkers()` dit combien de fils il a, `GetTasksCompleted()` combien de tâches sont terminées. Avec `NkThreadPool pool(0)` ou sans nombre, le pool prend autant de fils que ton processeur a de coeurs logiques.

{{extrait:System/NKThreading/pool#taches}}

`ParallelFor(nombre, fonction)` appelle ta fonction pour chaque indice de 0 à `nombre - 1`, répartis entre les fils. Elle rend la main tout de suite : appelle `Join()` pour attendre la fin. Le troisième paramètre, `grainSize`, regroupe plusieurs indices dans une même tâche.

{{extrait:System/NKThreading/pool#boucle}}

`Shutdown()` arrête le pool. Le destructeur le fait aussi. Une tâche ajoutée après l'arrêt est ignorée, sans message.

{{extrait:System/NKThreading/pool#arret}}

`NkThreadPool::GetGlobal()` rend un pool commun à tout le programme, créé au premier appel.

{{extrait:System/NKThreading/pool#global}}

D'autres fonctions règlent les tâches : `EnqueuePriority(tâche, priorité)` (priorité de -2 à 2), `EnqueueAffinity(tâche, coeur)`, `SetWorkerPriority(valeur)` et `GetQueueSize()`.

> [!attention] ParallelFor copie ta fonction
> Chaque tâche reçoit une copie de la fonction. Si elle change une variable, capture-la par référence (`[&total]`) et protège-la avec un verrou, ou écris chaque indice dans sa propre case, comme dans l'exemple.

{{exemple:System/NKThreading/pool}}

## Passer un résultat : NkPromise et NkFuture

Un fil calcule, un autre attend le résultat. Le fil qui calcule garde une [[NkPromise]] et appelle `SetValue(valeur)`. L'autre garde la [[NkFuture]] obtenue par `GetFuture()`. `Get()` attend que la valeur soit là, puis la rend. `IsReady()` regarde sans attendre. `WaitFor(délai)` attend au plus ce délai et rend faux si la valeur n'est pas arrivée. Pour un signal sans valeur, utilise `NkPromise<void>` et `NkFuture<void>` (`SetValue()` sans argument).

{{extrait:System/NKThreading/futurs#promesse}}

{{extrait:System/NKThreading/futurs#delai}}

## Une valeur par fil : NkThreadLocal

Avec un [[NkThreadLocal]], chaque fil voit sa propre copie. Un fil qui change la valeur ne change pas celle des autres. La valeur de départ donnée au constructeur est celle que chaque fil trouve la première fois qu'il y touche. `Get()` rend une référence à la copie du fil, `Set(valeur)` la change.

{{extrait:System/NKThreading/futurs#local}}

> [!attention] Problème connu : un seul exemplaire par type
> Deux objets `NkThreadLocal<nk_int32>` partagent la même valeur dans un fil : la copie dépend du type, pas de l'objet. N'utilise qu'un [[NkThreadLocal]] par type de valeur, ou range plusieurs valeurs dans une structure.

{{exemple:System/NKThreading/futurs}}

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKThreading](@/apprendre/nkthreading-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKThreading](@/guides/exemples-nkthreading).
- La [référence de NKThreading](@/reference/system/nkthreading) liste chaque type et chaque fonction, avec sa signature.
