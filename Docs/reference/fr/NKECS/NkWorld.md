---
classe: NkWorld
---
# NkWorld

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le monde de l'ECS : il possède les entités, leurs composants, les requêtes qui les parcourent, les changements
différés et le bus des événements de jeu.

## Description

Une entité n'est qu'un identifiant, [[NkEntityId]] : un index dans la table du monde et une génération. Quand une
entité est détruite, sa génération augmente : un vieil identifiant qui désigne la même case n'est plus vivant, et
`IsAlive` le dit. Les données vivent dans les composants, de simples structures (`struct Position { ... };`) que le
registre des types numérote au premier usage.

Le monde range les entités par **archétype** : toutes celles qui portent exactement la même combinaison de
composants partagent un archétype, et chaque composant y est une colonne contiguë. Ajouter ou retirer un composant
fait donc changer l'entité d'archétype : sa ligne est déplacée. Deux conséquences :

- un pointeur rendu par `Get` ne vaut que jusqu'au prochain changement de structure (création, destruction, ajout
  ou retrait d'un composant) ;
- pendant le parcours d'une requête (`Query<...>().ForEach`), on ne détruit pas et on ne change pas la structure
  tout de suite : on passe par `DestroyDeferred`, `AddDeferred`, `RemoveDeferred` ou `Defer`, que `FlushDeferred`
  joue ensuite dans l'ordre.

Une requête, [[NkQueryResult]], choisit les entités qui portent tous les composants demandés ; `With<T>()` en exige
d'autres sans les passer à la fonction, `Without<T>()` en écarte. Un composant demandé en `const` est lu seulement.
Le résultat n'a pas de `begin`/`end` : on le parcourt par `ForEach` (une entité à la fois) ou `ForEachBatch` (un
archétype à la fois, avec ses tableaux), et `Count`, `First` et `Any` répondent sans parcourir à la main.

Le monde a son bus d'événements : `Emit` appelle les abonnés tout de suite, `QueueEvent` les met en file jusqu'au
prochain `DrainEvents`. L'ordonnanceur, [[NkScheduler]], vide cette file au début et à la fin de chaque image, et
joue les changements différés après le groupe de rendu.

Le monde n'est pas protégé entre fils : un seul fil le change à la fois. Les systèmes qui tournent en parallèle
écrivent dans le tampon de commandes protégé (`ParallelCommands()`), chacun dans celui de son fil, avec une clé
de tri ; `FlushDeferred` le joue en premier, dans l'ordre des clés, puis les autres changements différés.

`NkWorld` contient des tables de taille fixe : il ne vit jamais sur la pile. On le crée par `new` et on le détruit
par `delete`. Il ne se copie ni ne se déplace.

## Exemples compilés

- `Docs/exemples/Runtime/NKECS/monde.cpp` : entités, requête, composants, destruction différée, événements, lot.
- `Docs/exemples/Runtime/NKECS/systemes.cpp` : des systèmes et l'ordonnanceur, groupe par groupe.
- `Docs/exemples/Runtime/NKECS/evenements.cpp` : le bus des événements utilisé seul.
