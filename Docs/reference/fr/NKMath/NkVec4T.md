---
classe: NkVec4T
---
# NkVec4T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un vecteur à quatre composantes : une couleur avec sa transparence, ou un point en coordonnées homogènes.

## Description

`NkVec4T<T>` garde quatre valeurs de type `T`. Tu les lis sous le nom qui parle le mieux : `x, y, z, w` pour un point
ou une direction, `r, g, b, a` pour une couleur avec sa transparence, ou `data[0]` à `data[3]`. Ce sont les mêmes
quatre cases en mémoire.

Prends un nom court : `NkVec4f` (ou `NkVec4`) contient des `float32`, `NkVec4d` des `float64`, `NkVec4i` des `int32`
et `NkVec4u` des `uint32`.

Attention à `w` : le constructeur sans argument donne (0, 0, 0, 1), et le constructeur à une valeur met cette valeur
dans x, y et z mais 1 dans `w`. C'est le point d'origine en coordonnées homogènes. `Zero()` donne (0, 0, 0, 0).

Un point 3D s'écrit avec `w = 1` et une direction avec `w = 0` : une matrice 4 x 4 applique son déplacement au point,
pas à la direction. Les lectures de trois composantes (`xyz`, `xzw`...) rendent un [[NkVec3T]].

## Membres

### `union`

Les quatre composantes, sous trois noms : `x, y, z, w`, `r, g, b, a` (couleur) et le tableau `data[4]`. Écrire `v.x`
change aussi `v.r` et `v.data[0]`.

### `NkVec4T#1`

Crée le vecteur (0, 0, 0, 1) : `w` vaut 1, pas 0.

### `NkVec4T#2`

Met la même valeur dans x, y et z, et 1 dans `w` : `NkVec4f(2.0f)` donne (2, 2, 2, 1). Le constructeur est
`explicit`.

### `NkVec4T#3`

Crée le vecteur (x, y, z, w).

### `NkVec4T#4`

Crée (xyz.x, xyz.y, xyz.z, w) : un vecteur 3D complété par `w`. Écris `NkVec4f(p, 1.0f)` pour un point et
`NkVec4f(d, 0.0f)` pour une direction.

### `NkVec4T#5`

Crée (x, yzw.x, yzw.y, yzw.z).

### `NkVec4T#6`

Lit les quatre premières valeurs d'un tableau. Le tableau doit en contenir au moins quatre.

### `NkVec4T#7`

Copie un vecteur du même type.

### `NkVec4T#8`

Crée un vecteur depuis un vecteur d'un autre type. Chaque composante est convertie : un `float32` vers un `int32` perd
sa partie après la virgule.

### `operator=#1`

Copie un vecteur du même type.

### `operator=#2`

Copie un vecteur d'un autre type, en convertissant chaque composante.

### `operator T *`

Donne l'adresse de `data` : tu peux passer le vecteur à une fonction qui attend un tableau de quatre `T`, par exemple
pour envoyer une couleur à un shader.

### `operator const T *`

Comme la conversion précédente, en lecture seule.

### `operator NkVec4T<U>`

Convertit le vecteur vers un autre type de composante, sans écrire la conversion.

### `operator const NkVec4T<U>`

Comme la conversion précédente, sur un vecteur constant.

### `operator[]#1`

Accès à une composante par son indice : 0 pour `x`, 1 pour `y`, 2 pour `z`, 3 pour `w`. Un indice plus grand rend
`w`, sans erreur. Ne compte pas sur ce comportement.

### `operator[]#2`

Comme l'accès précédent, en lecture seule.

### `operator-#1`

Le vecteur opposé : les quatre composantes changent de signe, `w` compris.

### `operator+#1`

Additionne composante par composante, `w` compris : deux points (w = 1) donnent w = 2.

### `operator-#2`

Soustrait composante par composante. Un point moins un point (w = 1 chacun) donne une direction (w = 0).

### `operator*#1`

Multiplie composante par composante : sert à teinter une couleur par une autre.

### `operator/#1`

Divise composante par composante. Une composante nulle dans le diviseur donne l'infini en flottant.

### `operator*#2`

Multiplie les quatre composantes par un nombre, `w` compris. `2.0f * v` marche aussi.

### `operator/#2`

Divise les quatre composantes par un nombre (une seule division, puis quatre multiplications). Pour revenir d'un
point homogène à un point 3D, divise par `w` puis lis `xyz()`.

### `operator+=#1`

Ajoute un vecteur à celui-ci.

### `operator-=#1`

Retire un vecteur de celui-ci.

### `operator*=#1`

Multiplie celui-ci par un vecteur, composante par composante.

### `operator/=#1`

Divise celui-ci par un vecteur, composante par composante.

### `operator*=#2`

Multiplie celui-ci par un nombre.

### `operator/=#2`

Divise celui-ci par un nombre.

### `Dot`

Le produit scalaire sur les quatre composantes, `w` compris. Pour l'angle entre deux directions 3D, prends plutôt
`xyz()` de chacune.

### `LenSq`

Le carré de la longueur, sur les quatre composantes.

### `Len`

La longueur, sur les quatre composantes. Elle vaut 0 si le carré de la longueur est sous 1e-12.

### `Normalize`

Change le vecteur pour que sa longueur, `w` compris, vaille 1. Un vecteur plus court que 1e-6 reste tel quel. Pour
normaliser une direction 3D, passe par `xyz()`.

### `Normalized`

Rend une copie normalisée et laisse le vecteur intact.

### `Zero`

Le vecteur (0, 0, 0, 0). Contrairement au constructeur sans argument, `w` vaut 0 ici.

### `ToString`

Le texte du vecteur, sous la forme `(x, y, z, w)`, pour un journal ou un message.

### `xyz`

Sans argument, rend (x, y, z) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans x, y et z, dans cet ordre ; `w` ne change pas.

### `xzy`

Sans argument, rend (x, z, y) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans x, z et y, dans cet ordre ; `w` ne change pas.

### `xyw`

Sans argument, rend (x, y, w) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans x, y et w, dans cet ordre ; `z` ne change pas.

### `xwy`

Sans argument, rend (x, w, y) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans x, w et y, dans cet ordre ; `z` ne change pas.

### `xzw`

Sans argument, rend (x, z, w) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans x, z et w, dans cet ordre ; `y` ne change pas.

### `xwz`

Sans argument, rend (x, w, z) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans x, w et z, dans cet ordre ; `y` ne change pas.

### `yxz`

Sans argument, rend (y, x, z) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans y, x et z, dans cet ordre ; `w` ne change pas.

### `yzx`

Sans argument, rend (y, z, x) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans y, z et x, dans cet ordre ; `w` ne change pas.

### `yxw`

Sans argument, rend (y, x, w) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans y, x et w, dans cet ordre ; `z` ne change pas.

### `ywx`

Sans argument, rend (y, w, x) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans y, w et x, dans cet ordre ; `z` ne change pas.

### `yzw`

Sans argument, rend (y, z, w) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans y, z et w, dans cet ordre ; `x` ne change pas.

### `ywz`

Sans argument, rend (y, w, z) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans y, w et z, dans cet ordre ; `x` ne change pas.

### `zxy`

Sans argument, rend (z, x, y) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans z, x et y, dans cet ordre ; `w` ne change pas.

### `zyx`

Sans argument, rend (z, y, x) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans z, y et x, dans cet ordre ; `w` ne change pas.

### `zxw`

Sans argument, rend (z, x, w) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans z, x et w, dans cet ordre ; `y` ne change pas.

### `zwx`

Sans argument, rend (z, w, x) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans z, w et x, dans cet ordre ; `y` ne change pas.

### `zyw`

Sans argument, rend (z, y, w) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans z, y et w, dans cet ordre ; `x` ne change pas.

### `zwy`

Sans argument, rend (z, w, y) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans z, w et y, dans cet ordre ; `x` ne change pas.

### `wxy`

Sans argument, rend (w, x, y) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans w, x et y, dans cet ordre ; `z` ne change pas.

### `wyx`

Sans argument, rend (w, y, x) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans w, y et x, dans cet ordre ; `z` ne change pas.

### `wxz`

Sans argument, rend (w, x, z) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans w, x et z, dans cet ordre ; `y` ne change pas.

### `wzx`

Sans argument, rend (w, z, x) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans w, z et x, dans cet ordre ; `y` ne change pas.

### `wyz`

Sans argument, rend (w, y, z) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans w, y et z, dans cet ordre ; `x` ne change pas.

### `wzy`

Sans argument, rend (w, z, y) dans un [[NkVec3T]]. Avec un [[NkVec3T]] ou trois nombres, les écrit dans w, z et y, dans cet ordre ; `x` ne change pas.
