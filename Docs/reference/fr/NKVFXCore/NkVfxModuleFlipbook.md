---
classe: NkVfxModuleFlipbook
---
# NkVfxModuleFlipbook

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Les images animées d'une particule : quelle image d'une planche elle montre à son âge, et où cette image se trouve.

## Description

Une planche a `columns` x `rows` images, lues de gauche à droite puis de haut en bas. Le module dit QUELLE image une
particule montre ([[NkVfxFrameAtTime]]) et OÙ elle est sur la planche ([[NkVfxFrameRectOf]]) ; la texture elle-même
appartient à l'hôte.

- **Cadence nulle** : la planche défile UNE fois sur la vie de la particule (image = partie entière de âge / vie x
  nombre d'images). Avec `randomStart`, l'image tirée RESTE la même toute la vie : la planche devient un jeu de
  variantes (débris, flocons, feuilles).
- **Cadence positive** (images par seconde) : l'image avance avec l'âge, à partir de l'image de départ (0, ou tirée au
  hasard) ; avec `loop` elle reprend au début, sinon elle reste sur la dernière.

Le hasard est un tirage fourni par l'appelant : le producteur le tire de l'indice de naissance de la particule, si
bien qu'un plafond qui mord ne décale pas les images des suivantes.

Les cases se touchent AU BIT : le bord droit d'une case est le bord gauche de la suivante (même calcul), et les bords
de la planche valent exactement 0 et 1 (aucune couture).

Dans le texte `.nkvfx` : `images colonnes=4 lignes=4 nombre=0 cadence=0 hasard=non boucle=oui`. Banc :
`tests/test_flipbook.cpp` (critères I1 à I6).

## Membres

### `count`

0 : toutes les images de la planche (`columns` x `rows`). Sinon, les `count` premières seulement.
