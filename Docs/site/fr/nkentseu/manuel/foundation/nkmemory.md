---
titre: NKMemory : la mémoire, ses propriétaires et ses allocateurs
resume: Des pointeurs qui libèrent tout seuls, des allocateurs adaptés à chaque besoin, des outils pour copier des octets et un système pour compter la mémoire utilisée. Tout ce qu'il faut pour ne jamais oublier de libérer.
ordre: 30
versions: dev
cles: memoire pointeur unique partage shared weak allocateur pool arene lineaire fuite tracking memcpy new delete
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

Un programme demande de la mémoire, s'en sert, puis doit la rendre. Si tu oublies de la rendre, c'est une fuite : le programme grossit sans fin. Si tu la rends deux fois, il plante. NKMemory t'aide à éviter les deux.

Tu y trouves quatre familles d'outils.

- **Des pointeurs qui libèrent tout seuls.** [[NkUniquePtr]] a un seul propriétaire. [[NkSharedPtr]] en a plusieurs et libère quand le dernier part. [[NkWeakPtr]] observe un [[NkSharedPtr]] sans le garder en vie.
- **Des allocateurs.** Un allocateur donne et reprend la mémoire. Chacun a sa façon : [[NkLinearAllocator]] donne à la suite, [[NkArenaAllocator]] sait revenir en arrière, [[NkPoolAllocator]] donne des blocs de même taille, [[NkFreeListAllocator]] sait tout faire.
- **Des fonctions sur les octets.** `NkMemCopy`, `NkMemSet`, `NkMemMove`, `NkMemCompare`, `NkMemZero` remplacent `memcpy` et ses cousines.
- **Un système de suivi.** [[NkMemorySystem]] compte les allocations et peut dire lesquelles n'ont pas été rendues.

## Quand l'utiliser

- Tu crées un objet avec `new` : donne-le tout de suite à un [[NkUniquePtr]]. Tu ne peux plus oublier le `delete`.
- Plusieurs parties du programme se servent du même objet (une texture, un son) : [[NkSharedPtr]].
- Tu crées des milliers de petits objets de même taille (des particules) : [[NkPoolAllocator]].
- Tu as des données qui ne vivent que le temps d'une image : [[NkLinearAllocator]], puis `Reset()` à la fin de l'image.
- Tu cherches une fuite : [[NkMemorySystem]] et les macros `NK_MEM_NEW` et `NK_MEM_ALLOC`.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKMemory"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKMemory/NkUniquePtr.h"    // NkUniquePtr, NkMakeUnique
#include "NKMemory/NkSharedPtr.h"    // NkSharedPtr, NkWeakPtr, NkMakeShared
#include "NKMemory/NkAllocator.h"    // les allocateurs
#include "NKMemory/NkUtils.h"        // NkMemCopy, NkMemSet, NkMemCompare...
#include "NKMemory/NKMemory.h"       // NkMemorySystem et les macros NK_MEM_*

using namespace nkentseu;
using namespace nkentseu::memory;    // les noms de NKMemory vivent dans nkentseu::memory
```

> [!attention] Deux espaces de noms
> Les types de NKMemory sont dans `nkentseu::memory`. Les types de taille fixe (`nk_int32`...) sont dans `nkentseu`. Écris les deux lignes `using namespace`, ou préfixe chaque nom.

## Un seul propriétaire : NkUniquePtr

Un [[NkUniquePtr]] possède un objet. Quand il est détruit, l'objet est détruit aussi. Tu crées l'objet avec `NkMakeUnique<T>(arguments)`. Voici une classe qui annonce sa création et sa destruction :

{{extrait:Foundation/NKMemory/pointeurs_uniques#classe}}

Quand le bloc se termine, la ressource est libérée sans que tu écrives `delete` :

{{extrait:Foundation/NKMemory/pointeurs_uniques#portee}}

Un [[NkUniquePtr]] ne se copie pas, parce qu'il n'y a qu'un seul propriétaire. Il se déplace : le nouveau propriétaire prend l'objet, l'ancien devient vide.

{{extrait:Foundation/NKMemory/pointeurs_uniques#deplacer}}

Les méthodes utiles :

- `Get()` rend le pointeur brut, sans changer de propriétaire. `*p` et `p->` donnent accès à l'objet.
- `IsValid()` dit s'il y a un objet.
- `Reset(nouveau)` détruit l'ancien objet et prend le nouveau. `Reset()` seul détruit et vide.
- `Release()` rend le pointeur brut et abandonne la propriété : c'est à toi de le détruire ensuite.
- `Swap(autre)` échange deux propriétaires.

{{extrait:Foundation/NKMemory/pointeurs_uniques#reset}}

Pour un tableau, `NkMakeUniqueArray<T>(nombre)` rend un `NkUniquePtr<T[]>` que tu lis avec `[]`.

{{extrait:Foundation/NKMemory/pointeurs_uniques#tableau}}

{{exemple:Foundation/NKMemory/pointeurs_uniques}}

> [!attention] Release donne la responsabilité
> Après `Release()`, le [[NkUniquePtr]] ne détruira plus l'objet. Si tu n'appelles pas `delete` toi-même, c'est une fuite.

## Plusieurs propriétaires : NkSharedPtr et NkWeakPtr

Un [[NkSharedPtr]] garde un compteur : le nombre de propriétaires. Chaque copie l'augmente, chaque destruction le diminue. Quand il tombe à zéro, l'objet est détruit. Tu crées l'objet avec `NkMakeShared<T>(arguments)`. `UseCount()` donne le compteur, et le compteur est protégé pour plusieurs fils d'exécution.

{{extrait:Foundation/NKMemory/pointeurs_partages#partage}}

Un [[NkWeakPtr]] regarde l'objet sans le garder en vie. Il sert à éviter deux objets qui se tiennent l'un l'autre et ne sont jamais libérés. `Expired()` dit si l'objet a disparu. `Lock()` rend un [[NkSharedPtr]] : plein si l'objet existe encore, vide sinon.

{{extrait:Foundation/NKMemory/pointeurs_partages#faible}}

{{exemple:Foundation/NKMemory/pointeurs_partages}}

> [!attention] Lock avant de t'en servir
> N'utilise pas l'objet d'un [[NkWeakPtr]] sans passer par `Lock()`, et teste le résultat avec `IsValid()`. L'objet peut avoir disparu entre-temps.

> [!attention] Problème connu : NkIntrusivePtr
> Le fichier `NKMemory/NkIntrusivePtr.h` ne compile pas aujourd'hui : un commentaire de documentation mal fermé casse le fichier. Tant que ce n'est pas corrigé, n'inclus pas ce fichier et utilise [[NkSharedPtr]].

## Les allocateurs

Un allocateur est un objet qui donne de la mémoire (`Allocate(taille)`) et la reprend (`Deallocate(pointeur)`). Tous les allocateurs ont la même interface, [[NkAllocator]]. Tu peux donc choisir celui qui convient sans changer le reste du code.

- `Allocate(taille)` rend un pointeur, ou `nullptr` si la place manque. **Teste toujours le résultat.**
- `New<T>(arguments)` alloue et construit un objet. `Delete(pointeur)` le détruit et le rend. `NewArray<T>(nombre)` et `DeleteArray` font pareil pour un tableau.
- `Reset()` rend tout d'un coup, pour les allocateurs qui le permettent.
- `NkGetDefaultAllocator()` donne l'allocateur par défaut.

{{extrait:Foundation/NKMemory/allocateurs#defaut}}

Quel allocateur choisir ?

- [[NkLinearAllocator]] : tu prends de la mémoire à la suite, et tu rends tout avec `Reset()`. Très rapide. Pour les données d'une image.
- [[NkArenaAllocator]] : comme le linéaire, mais `CreateMarker()` note la position et `FreeToMarker(marqueur)` revient à cette position.
- [[NkStackAllocator]] : comme une pile, on ne rend que le dernier bloc pris.
- [[NkPoolAllocator]] : des blocs de taille fixe, `NkPoolAllocator(tailleBloc, nombreBlocs)`. Un bloc rendu peut resservir. Pour des objets nombreux et identiques.
- [[NkFreeListAllocator]] : toutes les tailles, dans n'importe quel ordre. Plus lent, mais le plus souple.
- `NkNewAllocator` et `NkMallocAllocator` : passent par `operator new` et `malloc`.

{{extrait:Foundation/NKMemory/allocateurs#lineaire}}

{{extrait:Foundation/NKMemory/allocateurs#plein}}

{{extrait:Foundation/NKMemory/allocateurs#marqueur}}

{{extrait:Foundation/NKMemory/allocateurs#pool}}

{{exemple:Foundation/NKMemory/allocateurs}}

> [!attention] Allocate peut échouer
> Un allocateur à capacité fixe (linéaire, arène, pool) rend `nullptr` quand il est plein. Si tu écris dans un pointeur nul, le programme plante.

> [!attention] Un allocateur linéaire ne détruit pas tes objets
> `Reset()` rend la mémoire, mais n'appelle aucun destructeur. Mets-y des données simples, ou détruis tes objets toi-même avant `Reset()`.

## Copier, remplir et comparer des octets

Ces fonctions travaillent sur des octets bruts, sans la bibliothèque C.

- `NkMemCopy(destination, source, taille)` copie. Les deux zones ne doivent pas se recouvrir.
- `NkMemMove(destination, source, taille)` copie aussi quand les zones se recouvrent.
- `NkMemSet(destination, valeur, taille)` met la même valeur dans chaque octet. `NkMemZero(destination, taille)` met zéro.
- `NkMemCompare(a, b, taille)` rend 0 si les deux zones sont égales.
- `NkIsPowerOfTwo(n)` et `NkIsAlignedPtr(pointeur, alignement)` testent une puissance de deux et un alignement.

{{extrait:Foundation/NKMemory/outils_memoire#copier}}

{{extrait:Foundation/NKMemory/outils_memoire#remplir}}

{{extrait:Foundation/NKMemory/outils_memoire#comparer}}

{{extrait:Foundation/NKMemory/outils_memoire#deplacer}}

{{extrait:Foundation/NKMemory/outils_memoire#alignement}}

{{exemple:Foundation/NKMemory/outils_memoire}}

## Compter la mémoire : NkMemorySystem

[[NkMemorySystem]] est un système unique pour tout le programme. Tu l'atteins par `NK_MEMORY_SYSTEM`. Il compte chaque allocation faite par les macros `NK_MEM_*`, et sait dire lesquelles n'ont pas été rendues.

- `NK_MEM_NEW(T, arguments)` et `NK_MEM_DELETE(pointeur)` : comme `new` et `delete`.
- `NK_MEM_NEW_ARRAY(T, nombre)` et `NK_MEM_DELETE_ARRAY(pointeur)` : pour un tableau.
- `NK_MEM_ALLOC(octets)` et `NK_MEM_FREE(pointeur)` : comme `malloc` et `free`.
- `NK_MEMORY_SYSTEM.Initialize()` démarre le système (il démarre aussi tout seul à la première allocation).
- `NK_MEMORY_SYSTEM.GetStats()` rend un [[NkMemoryStats]] : `liveBytes` (octets vivants), `peakBytes` (le pic), `liveAllocations` (allocations vivantes) et `totalAllocations`.
- `NK_MEMORY_SYSTEM.DumpLeaks()` écrit la liste des allocations jamais rendues, avec le fichier et la ligne de chacune. `Shutdown(true)` fait pareil à l'arrêt.

{{extrait:Foundation/NKMemory/suivi_memoire#compter}}

{{extrait:Foundation/NKMemory/suivi_memoire#rendre}}

{{exemple:Foundation/NKMemory/suivi_memoire}}

> [!attention] Une allocation par new n'est pas comptée
> Seules les allocations faites par `NK_MEM_*` (ou par un allocateur du suivi) sont comptées. Un `new` ordinaire reste invisible pour [[NkMemorySystem]].

## Pour aller plus loin

NKMemory contient aussi un ramasse-miettes ([[NkGarbageCollector]]), un suivi par catégories avec budgets, un profileur d'allocations, des tables de hachage de pointeurs et un allocateur à plusieurs niveaux. Ils sont dans la référence.

- Le tutoriel [Ton premier programme avec NKMemory](@/apprendre/nkmemory-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKMemory](@/guides/exemples-nkmemory).
- La [référence de NKMemory](@/reference/foundation/nkmemory) liste chaque type et chaque fonction, avec sa signature.
