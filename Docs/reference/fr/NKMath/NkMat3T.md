---
classe: NkMat3T
---
# NkMat3T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une matrice 3 x 3, rangée colonne par colonne : une rotation ou une échelle en 3D, sans translation.

## Description

`NkMat3T<T>` garde 9 nombres, rangés colonne par colonne en mémoire. Prends un nom court : `NkMat3f` (ou
`NkMat3`) pour des `float32`, `NkMat3d` pour des `float64`.

Les éléments s'appellent `m` suivi de la colonne puis de la ligne : `m01` est la ligne 1 de la colonne 0. `M[c]`
rend la colonne `c`, donc `M[c][l]` est l'élément de la colonne `c` et de la ligne `l`.

La matrice s'applique à un vecteur colonne : `M * v`. Dans `A * B`, `B` s'applique d'abord, puis `A`.

Pour une transformation avec translation, prends [[NkMat4T]].

## Membres

### `union`

Les 9 nombres, sous trois formes : le tableau `data[9]`, les éléments nommés (m00, m01, m02, m10, m11, m12, m20, m21, m22) et les colonnes `col[3]`
(des [[NkVec3T]]).

### `NkMat3T#1`

Crée la matrice identité : des 1 sur la diagonale, des 0 ailleurs.

### `NkMat3T#2`

Crée une matrice diagonale : la valeur sur la diagonale, des 0 ailleurs. `NkMat3f(2.0f)` agrandit tout par 2.

### `NkMat3T#3`

Crée la matrice depuis ses 3 colonnes.

### `NkMat3T#4`

Crée la matrice depuis ses 9 éléments, donnés colonne par colonne : m00, m01, m02, m10, m11, m12, m20, m21, m22.

### `NkMat3T#5`

Copie une matrice.

### `operator=`

Copie une matrice.

### `operator[]#1`

Rend l'adresse de la colonne `c` : `M[c][l]` est l'élément de la colonne `c` et de la ligne `l`. L'indice n'est pas
vérifié.

### `operator[]#2`

Comme l'accès précédent, en lecture seule.

### `operator T *`

Donne l'adresse de `data`, rangée colonne par colonne : prête pour un shader OpenGL ou Vulkan.

### `operator const T *`

Comme la conversion précédente, en lecture seule.

### `operator+`

Additionne les éléments un à un.

### `operator-`

Soustrait les éléments un à un.

### `operator*#1`

Le produit de deux matrices. Dans `A * B`, `B` s'applique d'abord, puis `A`.

### `operator*#2`

Multiplie chaque élément par un nombre. `2.0f * M` marche aussi.

### `operator*#3`

Applique la matrice à un vecteur colonne : `M * v`.

### `operator+=`

Ajoute une matrice à celle-ci, élément par élément.

### `operator-=`

Retire une matrice de celle-ci, élément par élément.

### `operator*=#1`

`M *= B` donne `M * B` : `B` s'applique avant l'ancienne valeur de `M`.

### `operator*=#2`

Multiplie chaque élément par un nombre.

### `operator==`

Dit si les deux matrices sont égales, élément par élément, à 1e-12 près : presque une égalité exacte.

### `operator!=`

L'inverse de `operator==`.

### `Identity`

La matrice identité.

### `Transpose`

La transposée : les lignes deviennent les colonnes.

### `Determinant`

Le déterminant : le facteur par lequel la matrice multiplie les volumes. S'il est nul, la matrice n'a pas d'inverse.

### `Inverse`

La matrice inverse, qui annule celle-ci. Attention : si la matrice n'a pas d'inverse (déterminant nul, jugé à
l'échelle de la matrice), la fonction rend l'identité, sans rien dire. Vérifie `Determinant()` avant si ce cas
compte pour toi.

### `Trace`

La trace : la somme des éléments de la diagonale.

### `Diagonal`

La diagonale (m00, m11, m22), dans un [[NkVec3T]].

### `ToRowMajor`

Copie les 9 nombres dans `output`, rangés ligne par ligne : pour DirectX et HLSL, qui les attendent dans cet
ordre.

### `ToString`

Le texte de la matrice, ligne par ligne, pour un journal ou un message.
