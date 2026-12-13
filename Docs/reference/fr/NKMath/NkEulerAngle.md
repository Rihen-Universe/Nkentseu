---
classe: NkEulerAngle
---
# NkEulerAngle

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Trois angles qui décrivent une orientation en 3D : le tangage (pitch), le lacet (yaw) et le roulis (roll).

## Description

`NkEulerAngle` garde trois [[NkAngle]] : `pitch` (autour de l'axe x, regarder en haut ou en bas), `yaw` (autour de
l'axe y, tourner à gauche ou à droite) et `roll` (autour de l'axe z, pencher la tête). Chaque angle reste entre -180
et 180 degrés.

Les angles d'Euler sont faciles à lire et à régler dans un éditeur. Pour calculer et interpoler des rotations, passe à
un [[NkQuatT]] : `NkQuatf(angles)`. Attention à l'ordre : `NkQuatT(angles)` applique le lacet, puis le tangage, puis
le roulis, alors que `NkMat4T::Rotation(angles)` applique le tangage, puis le lacet, puis le roulis.

Près de 90 degrés de tangage, deux axes se confondent (le blocage de cardan) : c'est une limite des angles d'Euler, pas
une erreur de ton code.

## Membres

### `pitch`

Le tangage : la rotation autour de l'axe x (regarder en haut ou en bas).

### `yaw`

Le lacet : la rotation autour de l'axe y (tourner à gauche ou à droite).

### `roll`

Le roulis : la rotation autour de l'axe z (pencher sur le côté).

### `NkEulerAngle#1`

Crée trois angles nuls : aucune rotation.

### `NkEulerAngle#2`

Crée les angles dans l'ordre `pitch`, `yaw`, `roll`. Exemple :
`NkEulerAngle(NkAngle::FromDeg(30), NkAngle::FromDeg(45), NkAngle::FromDeg(0))`.

### `NkEulerAngle#3`

Copie les trois angles.

### `operator=`

Copie les trois angles.

### `operator==`

Dit si les trois angles sont égaux, chacun à la tolérance de [[NkAngle]] près. Deux triplets différents peuvent
pourtant donner la même rotation.

### `operator!=`

L'inverse de `operator==`.

### `operator+`

Additionne angle par angle ; chaque résultat revient entre -180 et 180 degrés.

### `operator-`

Soustrait angle par angle ; chaque résultat revient entre -180 et 180 degrés.

### `operator+=`

Ajoute des angles à ceux-ci, angle par angle.

### `operator-=`

Retire des angles à ceux-ci, angle par angle.

### `operator*`

Multiplie les trois angles par un nombre. `2.0f * angles` marche aussi.

### `operator*=`

Multiplie les trois angles par un nombre.

### `operator++#1`

Ajoute 1 degré à chaque angle, puis rend le résultat (`++a`).

### `operator--#1`

Retire 1 degré à chaque angle, puis rend le résultat (`--a`).

### `operator++#2`

Ajoute 1 degré à chaque angle et rend la valeur d'avant (`a++`).

### `operator--#2`

Retire 1 degré à chaque angle et rend la valeur d'avant (`a--`).

### `ToString`

Le texte des angles en degrés, sous la forme `euler(pitch, yaw, roll)`.
