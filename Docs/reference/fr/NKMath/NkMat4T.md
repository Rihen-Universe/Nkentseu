---
classe: NkMat4T
---
# NkMat4T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une matrice 4 x 4, rangée colonne par colonne : la transformation complète d'un objet en 3D (déplacement, rotation,
échelle), une vue de caméra ou une projection.

## Description

`NkMat4T<T>` garde 16 nombres, rangés colonne par colonne en mémoire, comme les shaders OpenGL et Vulkan les
attendent. Prends un nom court : `NkMat4f` (ou `NkMat4`) pour des `float32`, `NkMat4d` pour des `float64`.

Les quatre colonnes ont un sens : `right` (l'axe x local), `up` (l'axe y), `forward` (l'axe z) et `position` (la
translation). Les éléments s'appellent `m` suivi de la colonne puis de la ligne : `m30` est la translation en x.
`M[c][l]` est l'élément de la colonne `c` et de la ligne `l`.

La matrice s'applique à un vecteur colonne : `M * v`. Dans `A * B`, `B` s'applique d'abord, puis `A`. Une
transformation d'objet s'écrit donc `Translation(p) * rotation * Scale(s)` : l'échelle d'abord, puis la rotation,
puis le déplacement. `TRS` le fait pour toi.

Attention au constructeur sans argument : il rend la matrice NULLE, pas l'identité (au contraire de [[NkMat3T]]).
Écris `NkMat4f::Identity()` ou `NkMat4f(1.0f)`.

## Membres

### `union`

Les 16 nombres, sous cinq formes : le tableau `data[16]`, le tableau `mat[4][4]` (colonne puis ligne), les éléments
nommés `m00` à `m33`, les axes `right`, `up`, `forward`, `position` et les colonnes `col[4]` (des [[NkVec4T]]).

### `NkMat4T#1`

Crée la matrice NULLE : les 16 nombres valent 0. Pour l'identité, prends `Identity()`.

### `NkMat4T#2`

Avec `identity` à `true` (le défaut), crée une matrice diagonale : la valeur sur la diagonale, 0 ailleurs.
`NkMat4f(1.0f)` est l'identité. Avec `false`, met la valeur dans les 16 nombres.

### `Zero`

La matrice nulle : les 16 nombres valent 0.

### `NkMat4T#3`

Crée la matrice depuis ses quatre colonnes.

### `NkMat4T#4`

Crée une matrice de rotation depuis ses trois axes : `right`, `up` et `forward` deviennent les colonnes 0, 1 et 2,
sans translation. Les axes ne sont ni normalisés ni vérifiés.

### `NkMat4T#5`

Comme la précédente, avec une translation dans la colonne 3.

### `NkMat4T#6`

Crée la matrice depuis ses 16 éléments, écrits LIGNE PAR LIGNE, comme tu la lis sur le papier : les quatre premiers
nombres sont la ligne 0. Attention : le constructeur à 9 nombres de [[NkMat3T]] les prend colonne par colonne.

### `NkMat4T#7`

Lit 16 nombres rangés colonne par colonne, par exemple une matrice reçue d'un fichier glTF.

### `NkMat4T#8`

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

### `operator==`

Dit si les deux matrices sont égales, élément par élément, à 1e-12 près : presque une égalité exacte.

### `operator!=`

L'inverse de `operator==`.

### `operator+`

Additionne les éléments un à un.

### `operator-`

Soustrait les éléments un à un.

### `operator*#1`

Le produit de deux matrices. Dans `A * B`, `B` s'applique d'abord, puis `A`.

### `operator*#2`

Multiplie chaque élément par un nombre. `2.0f * M` marche aussi.

### `operator+=`

Ajoute une matrice à celle-ci, élément par élément.

### `operator-=`

Retire une matrice de celle-ci, élément par élément.

### `operator*=#1`

`M *= B` donne `M * B` : `B` s'applique avant l'ancienne valeur de `M`.

### `operator*=#2`

Multiplie chaque élément par un nombre.

### `operator*#3`

Applique la matrice à un vecteur 4D colonne : `M * v`. Avec `w = 1`, le vecteur est un point et la translation
s'applique ; avec `w = 0`, c'est une direction et elle ne s'applique pas.

### `operator*#4`

Applique la matrice à un point 3D (avec `w = 1` sous-entendu) : la translation s'applique. Il n'y a pas de division
par `w` : pour un point passé par une projection, prends `TransformPoint`.

### `Identity`

La matrice identité : elle ne change rien.

### `Transpose`

La transposée : les lignes deviennent les colonnes. Pour une rotation pure, c'est aussi son inverse.

### `Cofactor`

Le cofacteur de l'élément (ligne, colonne) : le déterminant de la matrice 3 x 3 qui reste quand on retire cette ligne
et cette colonne, avec son signe. Sert au calcul de `Determinant` et de `Inverse`.

### `Determinant`

Le déterminant : le facteur par lequel la matrice multiplie les volumes. Négatif, la matrice retourne l'espace comme
un miroir ; nul, elle n'a pas d'inverse.

### `Inverse`

La matrice inverse, qui annule celle-ci : par exemple, la matrice de vue d'une caméra est l'inverse de sa
transformation. Attention : si la matrice n'a pas d'inverse (déterminant nul, jugé à l'échelle de la matrice), la
fonction rend l'identité, sans rien dire.

### `DecomposeTRS`

Sépare la matrice en translation, rotation (une matrice, que `NkQuatT(rotation)` change en quaternion) et échelle. Sert
à interpoler deux transformations : interpole chaque partie, pas les 16 nombres. La matrice ne doit pas contenir de
cisaillement ni de projection.

### `OrthoNormalize`

Redresse les trois axes pour qu'ils soient perpendiculaires et de longueur 1 : `right` garde sa direction, `up` est
redressé contre `right`, puis `forward` contre les deux. L'échelle est perdue ; la translation ne change pas.

### `OrthoNormalizeScaled#1`

Comme `OrthoNormalize`, mais chaque axe garde sa longueur, donc l'échelle est gardée. Change la matrice.

### `OrthoNormalized`

Rend une copie redressée par `OrthoNormalize` et laisse la matrice intacte.

### `OrthoNormalizeScaled#2`

Sur une matrice constante, rend une copie redressée par `OrthoNormalizeScaled`. Sur une matrice qui ne l'est pas,
c'est l'autre version qui est appelée, et elle change la matrice.

### `TransformPoint`

Transforme un point 3D, translation comprise, puis divise par `w` : le bon choix après une projection. Si `w` vaut 0
ou 1, il n'y a pas de division.

### `TransformVector`

Transforme une direction 3D : rotation et échelle, sans translation.

### `TransformNormal`

Transforme une normale de surface et la rend de longueur 1. Le calcul passe par l'inverse transposée, pour que la
normale reste perpendiculaire à la surface même avec une échelle différente selon les axes.

### `Extract`

Sépare la matrice en position, angles d'Euler et échelle. La rotation passe par un quaternion ; les mêmes réserves
que pour la conversion d'un quaternion en angles s'appliquent : plusieurs triplets donnent la même rotation.

### `Translation`

Une matrice de déplacement pur : l'identité avec `position` dans la colonne 3.

### `Translate`

Le même calcul que `Translation`.

### `Scaling`

Une matrice d'échelle pure : les trois facteurs sur la diagonale.

### `Scale`

Le même calcul que `Scaling`.

### `TRS`

La transformation complète d'un objet : `Translation(translation) * rotation.ToMat4() * Scale(scale)`. L'échelle
s'applique d'abord, puis la rotation (souvent un [[NkQuatT]]), puis le déplacement. C'est l'inverse de
`DecomposeTRS`.

### `Rotation#1`

Une rotation d'un angle autour d'un axe, normalisé pour toi. Avec un angle positif, la rotation va dans le sens
inverse des aiguilles d'une montre quand l'axe pointe vers toi.

### `RotationX`

Une rotation autour de l'axe x (le tangage).

### `RotationY`

Une rotation autour de l'axe y (le lacet).

### `RotationZ`

Une rotation autour de l'axe z (le roulis).

### `Rotation#2`

La rotation qui correspond à des angles d'Euler : `RotationZ(roll) * RotationY(yaw) * RotationX(pitch)`, donc le
tangage d'abord, puis le lacet, puis le roulis. Attention : le constructeur de [[NkQuatT]] depuis des angles d'Euler
suit un autre ordre (lacet, tangage, roulis).

### `Perspective`

Une projection en perspective : l'angle de vue vertical, le rapport largeur sur hauteur, les plans proche et
lointain. La caméra regarde vers -z. Par défaut, la profondeur va de -1 à 1 (OpenGL) ; avec `depthZeroToOne` à
`true`, de 0 à 1 (Vulkan, DirectX).

### `Orthogonal#1`

Une projection sans perspective, centrée sur l'axe de la caméra : `width` et `height` sont la taille de la zone vue.
Même règle de profondeur que `Perspective`.

### `Orthogonal#2`

Une projection sans perspective, avec ses coins : `bottomLeft` et `topRight`. Pratique pour une interface 2D, par
exemple de (0, 0) à (largeur, hauteur) de la fenêtre.

### `LookAt`

La matrice de VUE d'une caméra placée en `eyePosition` qui regarde `targetCenter`, avec `worldUp` comme haut
(convention OpenGL : dans la vue, la caméra regarde vers -z). Elle transforme le monde vers la caméra. Pour orienter
un objet vers une cible, prends plutôt `NkQuatT::LookAt`. `worldUp` ne doit pas être sur la même droite que la
direction regardée.

### `Reflection`

Un vrai reflet, à travers le plan qui passe par l'origine avec la normale `planeNormal` (normalisée pour toi). Son
déterminant vaut -1 : l'ordre des sommets d'un triangle s'inverse.

### `ToRowMajor`

Copie les 16 nombres dans `output`, rangés ligne par ligne : pour DirectX et HLSL, qui les attendent dans cet ordre.

### `AsRowMajor`

La transposée de la matrice : envoyée telle quelle, elle arrive ligne par ligne dans le GPU. Ne l'utilise pas pour
calculer.

### `ToString`

Le texte de la matrice, ligne par ligne, avec quatre décimales, pour un journal ou un message.
