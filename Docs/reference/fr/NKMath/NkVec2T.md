---
classe: NkVec2T
---
# NkVec2T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un vecteur à deux composantes : une position, une direction, une taille ou des coordonnées de texture en 2D.

## Description

`NkVec2T<T>` garde deux valeurs de type `T`. Tu les lis sous le nom qui parle le mieux : `x` et `y` pour une
position, `u` et `v` pour une texture, `width` et `height` pour une taille, `r` et `g` pour une couleur, ou `data[0]`
et `data[1]`. Ce sont les mêmes deux cases en mémoire.

Tu n'écris presque jamais `NkVec2T` en entier : prends un nom court. `NkVec2f` (ou `NkVec2`) contient des `float32`,
`NkVec2d` des `float64`, `NkVec2i` des `int32` et `NkVec2u` des `uint32`.

Les opérations travaillent composante par composante : `a + b`, `a * b`, `a * 2.0f`. La classe donne aussi le
produit scalaire (`Dot`), la longueur (`Len`), la normalisation (`Normalize`), les rotations d'un quart de tour, la
projection et l'interpolation. Pour la 3D, vois [[NkVec3T]].

Un vecteur plus court que 1e-6 compte comme nul : `Len` rend 0 et `Normalize` ne le change pas.

## Membres

### `union`

Les deux composantes, sous cinq noms : `x, y` (position), `u, v` (texture), `width, height` (taille), `r, g`
(couleur) et le tableau `data[2]`. Écrire `v.x` change aussi `v.u`, `v.width`, `v.r` et `v.data[0]`.

### `NkVec2T#1`

Crée le vecteur (0, 0).

### `NkVec2T#2`

Met la même valeur dans les deux composantes : `NkVec2f(1.0f)` donne (1, 1). Le constructeur est `explicit` : écris
`NkVec2f(1.0f)`, pas `NkVec2f v = 1.0f`.

### `NkVec2T#3`

Crée le vecteur (x, y).

### `NkVec2T#4`

Lit les deux premières valeurs d'un tableau. Le tableau doit en contenir au moins deux.

### `NkVec2T#5`

Copie un vecteur du même type.

### `NkVec2T#6`

Crée un vecteur depuis un vecteur d'un autre type, par exemple un `NkVec2i` depuis un `NkVec2f`. Chaque composante est
convertie : un `float32` vers un `int32` perd sa partie après la virgule.

### `operator=#1`

Copie un vecteur du même type.

### `operator=#2`

Copie un vecteur d'un autre type, en convertissant chaque composante.

### `operator T *`

Donne l'adresse de `data` : tu peux passer le vecteur à une fonction qui attend un tableau de deux `T`.

### `operator const T *`

Comme la conversion précédente, en lecture seule.

### `operator NkVec2T<U>`

Convertit le vecteur vers un autre type de composante, sans écrire la conversion.

### `operator const NkVec2T<U>`

Comme la conversion précédente, sur un vecteur constant.

### `operator[]#1`

Accès à une composante par son indice, 0 pour `x` et 1 pour `y`. Seul le dernier bit de l'indice compte : `v[2]`
rend `x` et `v[3]` rend `y`, sans erreur. Ne compte pas sur ce comportement.

### `operator[]#2`

Comme l'accès précédent, en lecture seule.

### `operator-#1`

Le vecteur opposé : (-x, -y).

### `operator+#1`

Additionne composante par composante.

### `operator-#2`

Soustrait composante par composante. `b - a` est le vecteur qui va de `a` vers `b`.

### `operator*#1`

Multiplie composante par composante : (a.x * b.x, a.y * b.y). Ce n'est pas le produit scalaire, qui est `Dot`.

### `operator/#1`

Divise composante par composante. Une composante nulle dans le diviseur donne l'infini en flottant.

### `operator*#2`

Multiplie les deux composantes par un nombre. `2.0f * v` marche aussi.

### `operator/#2`

Divise les deux composantes par un nombre. Le calcul fait une seule division (1 / nombre), puis deux
multiplications.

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

### `operator++#1`

Ajoute 1 aux deux composantes, puis rend le vecteur changé (`++v`).

### `operator--#1`

Retire 1 aux deux composantes, puis rend le vecteur changé (`--v`).

### `operator++#2`

Ajoute 1 aux deux composantes et rend la valeur d'avant (`v++`).

### `operator--#2`

Retire 1 aux deux composantes et rend la valeur d'avant (`v--`).

### `Dot`

Le produit scalaire : x * autre.x + y * autre.y. Il est positif si les deux vecteurs vont dans le même sens, nul s'ils
sont perpendiculaires, négatif s'ils sont opposés.

### `LenSq`

Le carré de la longueur. Il évite une racine carrée : pour comparer deux distances, compare leurs carrés.

### `Len`

La longueur du vecteur. Elle vaut 0 si le carré de la longueur est sous 1e-12 (une longueur sous 1e-6).

### `Distance`

La distance entre deux points : la longueur de `*this - autre`.

### `Normalize`

Change le vecteur pour que sa longueur vaille 1, sans changer sa direction. Un vecteur plus court que 1e-6 reste tel
quel : vérifie sa longueur avant si ce cas compte pour toi.

### `Normalized`

Rend une copie normalisée et laisse le vecteur intact. Même règle que `Normalize` pour un vecteur presque nul.

### `IsUnit`

Dit si la longueur vaut 1. Le test compare le carré de la longueur à 1 avec une tolérance de 2e-12, calculée en
`float32` : c'est presque une égalité exacte, et un vecteur normalisé peut répondre `false` à cause des arrondis.

### `Normal`

Le vecteur perpendiculaire, tourné d'un quart de tour dans le sens inverse des aiguilles d'une montre : (-y, x). Il a
la même longueur ; normalise-le si tu veux une normale unitaire.

### `Rotate90`

Tourne d'un quart de tour dans le sens inverse des aiguilles d'une montre : (-y, x). Même résultat que `Normal`.

### `Rotate180`

Tourne d'un demi-tour : (-x, -y).

### `Rotate270`

Tourne de trois quarts de tour dans le sens inverse des aiguilles d'une montre (un quart de tour dans le sens des
aiguilles) : (y, -x).

### `Project`

La projection de ce vecteur sur la droite de `onto` : la part de ce vecteur qui va dans la direction de `onto`.
`onto` n'a pas besoin d'être unitaire. Si `onto` est presque nul, le résultat est (0, 0).

### `Reject`

La part de ce vecteur perpendiculaire à `onto` : `*this - Project(onto)`.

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

Tourne d'une direction vers une autre à vitesse d'angle constante, sur le cercle unité. Les deux vecteurs sont
normalisés d'abord et le résultat est unitaire. Trois cas à connaître : pour `t` sous 0,01, le résultat est un
simple `Lerp` (non normalisé) ; deux directions presque égales passent par `NLerp` ; deux directions opposées n'ont
pas de chemin unique et le résultat n'est pas fiable.

### `Collinear`

Dit si les deux vecteurs sont sur la même droite (même sens ou sens opposé), par le produit en croix x * autre.y -
y * autre.x. La tolérance est de 1e-12 : en pratique, il faut une colinéarité exacte.

### `Zero`

Le vecteur (0, 0).

### `One`

Le vecteur (1, 1).

### `UnitX`

Le vecteur unitaire de l'axe x : (1, 0).

### `UnitY`

Le vecteur unitaire de l'axe y : (0, 1).

### `ToString`

Le texte du vecteur, sous la forme `(x, y)`, pour un journal ou un message.
