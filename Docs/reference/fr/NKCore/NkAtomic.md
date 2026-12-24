---
classe: NkAtomic
---
# NkAtomic

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une valeur que plusieurs fils d'exécution lisent et changent sans conflit.

## Description

`NkAtomic<T>` garde une valeur de type `T`. Plusieurs fils d'exécution peuvent la lire et la changer en même temps.
Chaque opération se fait d'un seul coup : aucun fil ne voit une valeur à moitié écrite. `T` doit être un type qui se
copie octet par octet (un entier, un booléen, un pointeur).

Chaque opération accepte un ordre mémoire, [[NkMemoryOrder]]. Si tu ne dis rien, tu as l'ordre le plus sûr,
`NK_MemoryOrder_Seqcst`. Les noms courts comme [[NkAtomicInt32]] ou [[NkAtomicBool]] sont des alias de `NkAtomic`.

## Membres

### `NkAtomic#3`

La copie est interdite : une copie lirait la valeur puis l'écrirait en deux temps, ce qui n'est plus atomique. Passe
un `NkAtomic` par référence, ou lis sa valeur avec `Load` et donne-la à un nouveau `NkAtomic`.

### `operator=#1`

L'affectation d'un `NkAtomic` à un autre est interdite, pour la même raison que la copie. Pour donner une valeur,
écris `compteur = 5` (une valeur de type `T`) ou appelle `Store`.
