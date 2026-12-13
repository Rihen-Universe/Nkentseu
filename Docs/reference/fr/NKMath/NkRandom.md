---
classe: NkRandom
---
# NkRandom

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le générateur de nombres au hasard partagé par tout le programme : entiers, flottants, vecteurs, couleurs.

## Description

`NkRandom` est un générateur unique, partagé par tout le programme : `NkRandom::Instance()`, ou plus court `NkRand`.
Il tire des entiers, des flottants, des vecteurs, des matrices et des couleurs au hasard. Sa graine vient de l'heure au
démarrage : chaque lancement donne une autre suite.

Il repose sur `rand()` de la bibliothèque C. Trois conséquences à connaître :

- les entiers tirés vont de 0 à `RAND_MAX`, qui ne vaut que 32 767 sous Windows : `NextUInt32()` ne dépasse pas
  cette valeur ;
- l'état est global : deux parties du programme qui tirent des nombres se dérangent l'une l'autre ;
- tu ne peux pas rejouer une suite exacte.

Pour un niveau, une scène ou un test qu'il faut rejouer à l'identique, prends [[NkLcg32]] : un générateur par objet,
avec sa graine. Aucun des deux ne convient à la cryptographie.

## Membres

### `Instance`

Le générateur unique du programme. `NkRand` est un raccourci vers lui.

### `NkRandom#1`

La copie est interdite : il n'existe qu'un générateur.

### `operator=`

L'affectation est interdite : il n'existe qu'un générateur.

### `NextUInt8#1`

Un entier de 0 à 255.

### `NextUInt8#2`

Un entier de 0 à `maximum` exclu. Avec 0, rend 0.

### `NextUInt8#3`

Un entier de `minimum` à `maximum` exclu (l'ordre des deux bornes ne compte pas).

### `NextUInt8#4`

Un entier dans l'intervalle, la borne haute exclue. L'écart tiré ne dépasse pas 255.

### `NextUInt32#1`

Un entier de 0 à `RAND_MAX` (32 767 sous Windows), pas sur 32 bits entiers.

### `NextUInt32#2`

Un entier de 0 à `maximum` exclu. Avec 0, rend 0. Au-delà de `RAND_MAX`, les grandes valeurs ne sortent
jamais.

### `NextUInt32#3`

Un entier de `minimum` à `maximum` exclu (l'ordre des deux bornes ne compte pas).

### `NextUInt32#4`

Un entier dans l'intervalle, la borne haute exclue.

### `NextInt32#1`

Un entier signé, de `MinInt()` à `MaxInt()` (environ -16 383 à 16 384 sous Windows).

### `NextInt32#2`

Un entier signé strictement entre `-limit` et `limit` (le reste de la division par `limit`). Avec 0, rend 0.

### `NextInt32#3`

Un entier de `minimum` à `maximum` exclu (l'ordre des deux bornes ne compte pas).

### `NextInt32#4`

Un entier dans l'intervalle, la borne haute exclue.

### `NextFloat32#1`

Un flottant de 0 à 1. Le calcul divise `rand()` par `RAND_MAX` : 1 lui-même peut sortir.

### `NextFloat32#2`

Un flottant de 0 à `limit`, `limit` compris.

### `NextFloat32#3`

Un flottant de `minimum` à `maximum`, bornes comprises (l'ordre des deux bornes ne compte pas).

### `NextFloat32#4`

Un flottant dans l'intervalle, bornes comprises.

### `MaxUInt`

La plus grande valeur que `NextUInt32()` peut rendre : `RAND_MAX`.

### `MaxInt`

La plus grande valeur que `NextInt32()` peut rendre.

### `MinInt`

La plus petite valeur que `NextInt32()` peut rendre.

### `NextInRange`

Une valeur dans un [[NkRangeT]] de n'importe quel type : min + hasard * longueur, bornes comprises.

### `NextVec2`

Un [[NkVec2T]] dont chaque composante va de 0 à 1.

### `NextVec3`

Un [[NkVec3T]] dont chaque composante va de 0 à 1. Pour une direction au hasard, ce n'est pas uniforme sur la
sphère : les composantes sont toutes positives.

### `NextVec4`

Un [[NkVec4T]] dont chaque composante va de 0 à 1.

### `NextMat2`

Une [[NkMat2T]] dont chaque élément va de 0 à 1.

### `NextMat3`

Une [[NkMat3T]] dont chaque élément va de 0 à 1. Ce n'est pas une rotation.

### `NextMat4`

Une [[NkMat4T]] dont chaque élément va de 0 à 1. Ce n'est pas une transformation utile telle quelle.

### `NextColor`

Une couleur au hasard, opaque (alpha à 255).

### `NextColorA`

Une couleur au hasard, transparence comprise.

### `NextHSV`

Une couleur en teinte, saturation et valeur, chacune de 0 à 1. Pour des couleurs vives, fixe la saturation et la
valeur et ne tire que la teinte.
