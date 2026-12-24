---
classe: NkGraphHistory
---
# NkGraphHistory

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Annuler et refaire sur un [[NkNodeGraph]], par instantanés sérialisés.

## Description

Écart assumé par rapport à la feuille de route, qui disait « commandes inversibles » : on garde des INSTANTANÉS
sérialisés, pas des inverses.

Pourquoi : l'inverse de « supprimer un nœud » doit restaurer le nœud, TOUS ses liens ET leurs identifiants
d'origine. C'est précisément le genre d'inverse qu'on écrit presque juste, et dont l'erreur ne se voit que trois
manipulations plus tard. L'instantané est juste par construction : il réutilise une sérialisation déjà prouvée.

Ce que cela coûte : une mémoire proportionnelle à (taille du graphe × profondeur). Pour des graphes de quelques
centaines de nœuds, c'est négligeable. Si un graphe réel devient assez gros pour que cela compte, on passera aux
inverses à ce moment-là, sans changer l'interface publique.

L'usage : `Reset` une fois sur l'état de départ, puis `Commit` APRÈS chaque modification.

## Membres

### `Commit`

Ajoute l'état courant après le curseur. Modifier après une annulation ABANDONNE la branche qu'on pouvait refaire,
comme dans tous les éditeurs : garder les deux branches obligerait à montrer un arbre. Au-delà de la limite
(`SetLimit`, 128 par défaut), l'état le plus ancien est retiré. Sur un historique vide, `Commit` fait un `Reset`.

### `Undo`

Recule d'un instantané et le relit dans le graphe. Rend faux s'il n'y a rien à annuler, ou si la relecture échoue.

### `SetLimit`

Le nombre d'instantanés gardés, au moins 2 (une valeur plus petite devient 2).
