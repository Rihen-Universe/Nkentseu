---
classe: NkVec3T
---
# NkVec3T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un vecteur à trois composantes : une position, une direction, une vitesse ou une couleur en 3D.

## Description

`NkVec3T<T>` garde trois valeurs de type `T`. Tu les lis sous le nom qui parle le mieux : `x, y, z` pour une
position, `r, g, b` pour une couleur, `u, v, w` pour des coordonnées de texture, `pitch, yaw, roll` pour des angles,
ou `data[0]` à `data[2]`. Ce sont les mêmes trois cases en mémoire.

Prends un nom court : `NkVec3f` (ou `NkVec3`) contient des `float32`, `NkVec3d` des `float64`, `NkVec3i` des `int32`
et `NkVec3u` des `uint32`.

Les opérations travaillent composante par composante (`a + b`, `a * b`, `a * 2.0f`, `a + 1.0f`). La classe donne
aussi le produit scalaire (`Dot`), le produit vectoriel (`Cross`), la longueur, la normalisation, la projection,
l'interpolation, des directions toutes faites (`Up`, `Forward`...) et des lectures de deux composantes (`xy`, `xz`...).
Pour la 2D, vois [[NkVec2T]] ; pour quatre composantes, [[NkVec4T]].

Un vecteur plus court que 1e-6 compte comme nul : `Len` rend 0 et `Normalize` ne le change pas.

## Membres

### `union`

Les trois composantes, sous cinq noms : `x, y, z` (position), `r, g, b` (couleur), `u, v, w` (texture),
`pitch, yaw, roll` (angles) et le tableau `data[3]`. Écrire `v.x` change aussi `v.r`, `v.u`, `v.pitch` et
`v.data[0]`.

### `NkVec3T#1`

Crée le vecteur (0, 0, 0).

### `NkVec3T#2`

Met la même valeur dans les trois composantes : `NkVec3f(1.0f)` donne (1, 1, 1). Le constructeur est `explicit`.

### `NkVec3T#3`

Crée le vecteur (x, y, z).

### `NkVec3T#4`

Crée (xy.x, xy.y, z) : un vecteur 2D complété par une hauteur, par exemple.

### `NkVec3T#5`

Crée (x, yz.x, yz.y).

### `NkVec3T#6`

Lit les trois premières valeurs d'un tableau. Le tableau doit en contenir au moins trois.

### `NkVec3T#7`

Copie un vecteur du même type.

### `NkVec3T#8`

Crée un vecteur depuis un vecteur d'un autre type, par exemple un `NkVec3i` depuis un `NkVec3f`. Chaque composante est
convertie : un `float32` vers un `int32` perd sa partie après la virgule.

### `operator=#1`

Copie un vecteur du même type.

### `operator=#2`

Copie un vecteur d'un autre type, en convertissant chaque composante.

### `operator T *`

Donne l'adresse de `data` : tu peux passer le vecteur à une fonction qui attend un tableau de trois `T`.

### `operator const T *`

Comme la conversion précédente, en lecture seule.

### `operator NkVec3T<U>`

Convertit le vecteur vers un autre type de composante, sans écrire la conversion.

### `operator const NkVec3T<U>`

Comme la conversion précédente, sur un vecteur constant.

### `operator[]#1`

Accès à une composante par son indice : 0 pour `x`, 1 pour `y`, 2 pour `z`. Un indice plus grand rend `z`, sans
erreur. Ne compte pas sur ce comportement.

### `operator[]#2`

Comme l'accès précédent, en lecture seule.

### `operator-#1`

Le vecteur opposé : (-x, -y, -z).

### `operator+#1`

Additionne composante par composante.

### `operator-#2`

Soustrait composante par composante. `b - a` est le vecteur qui va de `a` vers `b`.

### `operator*#1`

Multiplie composante par composante. Ce n'est ni le produit scalaire (`Dot`) ni le produit vectoriel (`Cross`).

### `operator/#1`

Divise composante par composante. Une composante nulle dans le diviseur donne l'infini en flottant.

### `operator+#2`

Ajoute le même nombre aux trois composantes. `1.0f + v` marche aussi.

### `operator-#3`

Retire le même nombre aux trois composantes. `1.0f - v` donne (1 - x, 1 - y, 1 - z).

### `operator*#2`

Multiplie les trois composantes par un nombre. `2.0f * v` marche aussi.

### `operator/#2`

Divise les trois composantes par un nombre (une seule division, puis trois multiplications). `1.0f / v` donne
(1 / x, 1 / y, 1 / z).

### `operator+=#1`

Ajoute un vecteur à celui-ci.

### `operator-=#1`

Retire un vecteur de celui-ci.

### `operator*=#1`

Multiplie celui-ci par un vecteur, composante par composante.

### `operator/=#1`

Divise celui-ci par un vecteur, composante par composante.

### `operator+=#2`

Ajoute un nombre aux trois composantes.

### `operator-=#2`

Retire un nombre aux trois composantes.

### `operator*=#2`

Multiplie celui-ci par un nombre.

### `operator/=#2`

Divise celui-ci par un nombre.

### `operator++#1`

Ajoute 1 aux trois composantes, puis rend le vecteur changé (`++v`).

### `operator--#1`

Retire 1 aux trois composantes, puis rend le vecteur changé (`--v`).

### `operator++#2`

Ajoute 1 aux trois composantes et rend la valeur d'avant (`v++`).

### `operator--#2`

Retire 1 aux trois composantes et rend la valeur d'avant (`v--`).

### `Dot`

Le produit scalaire : x * autre.x + y * autre.y + z * autre.z. Il est positif si les deux vecteurs vont dans le même
sens, nul s'ils sont perpendiculaires, négatif s'ils sont opposés. Avec deux vecteurs unitaires, c'est le cosinus de
leur angle.

### `LenSq`

Le carré de la longueur. Il évite une racine carrée : pour comparer deux distances, compare leurs carrés.

### `Len`

La longueur du vecteur. Elle vaut 0 si le carré de la longueur est sous 1e-12 (une longueur sous 1e-6).

### `Distance`

La distance entre deux points : la longueur de `*this - autre`.

### `Cross`

Le produit vectoriel : un vecteur perpendiculaire aux deux autres. Sa longueur est l'aire du parallélogramme qu'ils
forment ; il est nul si les deux vecteurs sont sur la même droite. L'ordre compte : `b.Cross(a)` est l'opposé de
`a.Cross(b)`. C'est ainsi qu'on calcule la normale d'un triangle.

### `Normalize`

Change le vecteur pour que sa longueur vaille 1, sans changer sa direction. Un vecteur plus court que 1e-6 reste tel
quel : vérifie sa longueur avant si ce cas compte pour toi.

### `Normalized`

Rend une copie normalisée et laisse le vecteur intact. Même règle que `Normalize` pour un vecteur presque nul.

### `IsUnit`

Dit si la longueur vaut 1. Le test compare le carré de la longueur à 1 avec une tolérance de 2e-12, calculée en
`float32` : c'est presque une égalité exacte, et un vecteur normalisé peut répondre `false` à cause des arrondis.

### `Project`

La projection de ce vecteur sur la droite de `onto` : la part de ce vecteur qui va dans la direction de `onto`.
`onto` n'a pas besoin d'être unitaire. Si `onto` est presque nul, le résultat est (0, 0, 0).

### `Reject`

La part de ce vecteur perpendiculaire à `onto` : `*this - Project(onto)`. Par exemple, la vitesse qui glisse le long
d'un sol.

### `Reflect`

Le rebond de ce vecteur sur une surface de normale `normal`, comme une balle sur un mur. `normal` doit être unitaire,
sinon le résultat est faux.

### `Lerp`

Le mélange linéaire entre ce vecteur et `to` : `t = 0` rend ce vecteur, `t = 1` rend `to`, `t = 0.5` le milieu. `t`
n'est pas borné : hors de [0, 1], le résultat continue sur la même droite.

### `NLerp`

`Lerp` puis normalisation. Sert à mélanger deux directions vite, avec une vitesse de rotation pas tout à fait
constante.

### `SLerp`

Tourne d'une direction vers une autre à vitesse d'angle constante, sur la sphère unité. Les deux vecteurs sont
normalisés d'abord et le résultat est unitaire. Trois cas à connaître : pour `t` sous 0,01, le résultat est un
simple `Lerp` (non normalisé) ; deux directions presque égales passent par `NLerp` ; deux directions opposées n'ont
pas de chemin unique et le résultat n'est pas fiable.

### `Collinear`

Dit si les deux vecteurs sont sur la même droite (même sens ou sens opposé) : le carré de la longueur de leur produit
vectoriel doit être sous 1e-12. En pratique, il faut une colinéarité presque exacte.

### `Zero`

Le vecteur (0, 0, 0).

### `One`

Le vecteur (1, 1, 1).

### `Up`

Le haut : (0, 1, 0).

### `Down`

Le bas : (0, -1, 0).

### `Left`

L'axe -x : (-1, 0, 0). Attention : `NkQuatT::Left()` à l'identité rend (1, 0, 0), la gauche d'un observateur
qui regarde +z avec +y en haut.

### `Right`

L'axe x : (1, 0, 0). Attention : `NkQuatT::Right()` à l'identité rend (-1, 0, 0), la droite d'un observateur
qui regarde +z avec +y en haut (celle de la caméra).

### `Forward`

L'avant : (0, 0, 1). Vérifie la convention de ta caméra ou de ton moteur : certains regardent vers -z.

### `Backward`

L'arrière : (0, 0, -1).

### `ToString`

Le texte du vecteur, sous la forme `(x, y, z)`, pour un journal ou un message.

### `xy`

Sans argument, rend (x, y) dans un [[NkVec2T]]. Avec un vecteur 2D ou deux nombres, remplace x et y et garde z.

### `xz`

Sans argument, rend (x, z) dans un [[NkVec2T]] : la position au sol quand y est la hauteur. Avec un vecteur 2D ou
deux nombres, remplace x et z et garde y.

### `yz`

Sans argument, rend (y, z). Avec un vecteur 2D ou deux nombres, remplace y et z et garde x.

### `yx`

Sans argument, rend (y, x). Avec un vecteur 2D ou deux nombres, met le premier dans y et le second dans x.

### `zx`

Sans argument, rend (z, x). Avec un vecteur 2D ou deux nombres, met le premier dans z et le second dans x.

### `zy`

Sans argument, rend (z, y). Avec un vecteur 2D ou deux nombres, met le premier dans z et le second dans y.
