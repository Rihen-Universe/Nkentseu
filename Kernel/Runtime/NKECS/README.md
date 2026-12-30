<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->
# NKECS

## En bref (24/12/2026)

**Rôle.** Le moteur entités-composants-systèmes de Nkentseu, sans la bibliothèque standard dans son interface :

- les entités (`NkEntityId` : index et génération) ;
- les composants, de simples structures rangées en colonnes par archétype (`NkTypeRegistry`, `NkComponentPool`,
  `NkArchetype`, `NkArchetypeGraph`) ;
- le monde (`NkWorld`) avec ses constructeurs (`Create`, `CreateBatch`), ses requêtes (`Query<...>().ForEach`),
  ses opérations différées (`DestroyDeferred`, `Defer`, `FlushDeferred`) et son tampon de commandes entre fils
  (`NkParallelCommandBuffer`) ;
- les systèmes (`NkSystem`, `NkSystemDesc`) et l'ordonnanceur qui les joue par phases (`NkScheduler`) ;
- les événements (`NkGameplayEventBus` : immédiats par `Emit`, ou en file par `QueueEvent` puis `DrainEvents`) ;
- la hiérarchie parent-enfants (`NkParent`, `NkSetParent`, `NkDestroyRecursive`) ;
- la réflexion et la sérialisation des composants, des entités et du monde (`NkReflectBridge.h`,
  `NkEntitySerialization.h`), références d'entités comprises.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKMath`, `NKContainers`, `NKThreading`, `NKLogger`,
`NKReflection`, `NKSerialization` (déclarées dans `NKECS.jenga`). Construction par Jenga depuis la racine.

**À savoir.** `NkWorld` ne vit jamais sur la pile (tables de taille fixe) : crée-le par `new`. Pendant un parcours,
ne détruis pas et n'ajoute pas de composant : diffère (`DestroyDeferred`, `AddDeferred`, `Defer`), puis appelle
`FlushDeferred`.

**Exemple.** Le programme `Docs/exemples/Runtime/NKECS/monde.cpp` (projet `NkDocEx_NKECS_monde`, construit avec
`NK_DOC_EXEMPLES=1`) est compilé, lié et exécuté ; sa sortie doit être celle de `monde.attendu`. Extrait :

```cpp
#include "NKECS/World/NkWorld.h"

struct Position { nk_int32 x = 0; nk_int32 y = 0; };
struct Velocity { nk_int32 x = 0; nk_int32 y = 0; };

NkWorld *monde = new NkWorld();
const NkEntityId balle = monde->Create().With<Position>({0, 0}).With<Velocity>({1, 2}).Build();
monde->Query<Position, const Velocity>().ForEach([](NkEntityId, Position &p, const Velocity &v) {
	p.x += v.x;
	p.y += v.y;
});
NkPrintln("balle en ({}, {})", monde->Get<Position>(balle)->x, monde->Get<Position>(balle)->y); // (1, 2)
delete monde;
```

Deux autres programmes, construits et comparés de la même façon : `systemes.cpp` (des systèmes rangés par groupe,
que `NkScheduler` fait tourner image par image) et `evenements.cpp` (le bus des événements utilisé seul). Les
anciens exemples en commentaire des en-têtes, non compilés, sont rangés dans `Docs/exemples/Runtime/NKECS/a_compiler/`.
Le 25/12, les trois ont été construits par Jenga (0 avertissement) et exécutés depuis la racine : code 0, sortie
identique à leur fichier `.attendu`.

**Bancs.** `tests/` : EntitySerialization, ReflectBridge, Hierarchy, FreeList (projets de test de `NKECS.jenga` :
`NKECS_<Nom>_Tests`). Le 25/12 : 49, 47, 26 et 4 contrôles réussis, aucun échec. Contre-épreuve : la catégorie de
`NK_FieldType_U_Int_32` changée en `NK_TypeCategory_Uint_64` dans `NkReflectBridge.h`, ReflectBridge rend 3 échecs.

**Référence.** Chaque type et chaque fonction publics ont leur bloc `@brief` dans les en-têtes ; le texte long est
dans `Docs/reference/fr/NKECS/` (le monde : `NkWorld.md`). La feuille de route du module : `ROADMAP.md`.
