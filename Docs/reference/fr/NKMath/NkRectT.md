---
classe: NkRectT
---
# NkRectT

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un rectangle aligné sur les axes, en 2D : une zone d'écran, une case de grille, une boîte de collision simple.

## Description

`NkRectT<T>` garde le coin haut gauche (`x`, `y`) et la taille (`width`, `height`) ; y grandit vers le bas, comme
sur un écran. Prends un nom court : `NkRect2f` (ou `NkFloatRect`) pour des `float32`, `NkRect2i` (ou `NkIntRect`)
pour des `int32`, `NkRect2d`, `NkRect2u`. C'est le rectangle qu'emploient NKCanvas et l'interface.

## Membres

### `union`

La position et la taille, sous plusieurs noms : `x` ou `left`, `y` ou `top`, `width` ou `w`, `height` ou `h` ;
et les deux vecteurs `position` et `size` (des [[NkVec2T]]).

### `NkRectT#1`

Crée le rectangle nul : position (0, 0), taille (0, 0).

### `NkRectT#2`

Crée le rectangle depuis son coin haut gauche (x, y), sa largeur et sa hauteur.

### `NkRectT#3`

Crée le rectangle depuis sa position et sa taille.

### `NkRectT#4`

Copie un rectangle du même type.

### `NkRectT#5`

Crée le rectangle depuis une position et une taille d'un autre type, converties.

### `NkRectT#6`

Crée le rectangle depuis un rectangle d'un autre type, par exemple un `NkRect2i` depuis un `NkRect2f`. Les
nombres sont convertis : un flottant vers un entier perd sa partie après la virgule.

### `operator=`

Copie un rectangle.

### `GetCenter`

Le centre du rectangle. Avec des entiers, la moitié de la taille est arrondie vers zéro.

### `GetCenterX`

Le x du centre.

### `GetCenterY`

Le y du centre.

### `Contains#1`

Dit si le point (x, y) est dans le rectangle. Les bords gauche et haut sont dedans, les bords droit et bas
dehors : deux rectangles collés ne se disputent pas un point.

### `Contains#2`

Comme le précédent, avec un point dans un [[NkVec2T]] de n'importe quel type.

### `ToString`

Le texte du rectangle, sous la forme `NkRectT[pos(x, y); size(w, h)]`.
