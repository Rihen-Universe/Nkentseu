---
classe: NkQuatT
---
# NkQuatT

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une rotation en 3D, gardée sous forme de quaternion : quatre nombres, sans blocage de cardan, faciles à combiner et à
interpoler.

## Description

`NkQuatT<T>` représente une rotation. Prends un nom court : `NkQuatf` (ou `NkQuat`) pour des `float32`, `NkQuatd`
pour des `float64`.

Tu ne lis presque jamais ses quatre nombres. Tu crées une rotation (`RotateY`, un angle et un axe, `LookAt`), tu la
combines avec une autre (`a * b`), tu l'appliques à un vecteur (`q * v`) et tu l'interpoles (`SLerp`).

L'ordre compte : dans `a * b`, `b` s'applique d'abord, puis `a`. Ainsi `(a * b) * v` vaut `a * (b * v)`, comme avec
des matrices.

Une rotation se garde avec une longueur de 1. Après beaucoup de produits, les arrondis l'en écartent : appelle
`Normalize` de temps en temps. `Inverse` suppose une longueur de 1.

Les directions suivent le repère du moteur : l'avant est +z, le haut +y, et la droite d'un objet qui regarde +z avec
+y en haut est -x (vois `Right`). Pour les angles d'Euler, vois [[NkEulerAngle]] ; pour la matrice, [[NkMat4T]].

## Membres

### `union`

Les quatre nombres, sous quatre formes : `x, y, z, w` ; `vector` (la partie x, y, z, un [[NkVec3T]]) et `scalar`
(w) ; `quat` (un [[NkVec4T]]) ; le tableau `data[4]`. Pour une rotation d'angle a autour d'un axe unitaire n, `w`
vaut cos(a / 2) et `vector` vaut n * sin(a / 2).

### `NkQuatT#1`

Crée la rotation nulle (l'identité) : (0, 0, 0, 1).

### `NkQuatT#2`

Avec `identity` à `true` (le défaut), crée (0, 0, 0, valeur). Avec `false`, met la valeur dans les quatre nombres.
Rarement utile : préfère `Identity()`.

### `NkQuatT#3`

Crée le quaternion (x, y, z, w) tel quel, sans le normaliser.

### `NkQuatT#4`

La rotation d'un angle autour d'un axe. L'axe est normalisé pour toi ; un axe nul donne l'identité. Exemple :
`NkQuatf(NkAngle::FromDeg(90.0f), NkVec3f(0.0f, 1.0f, 0.0f))` tourne d'un quart de tour autour de y.

### `NkQuatT#5`

La rotation qui correspond à des angles d'Euler : le lacet (yaw, autour de y), puis le tangage (pitch, autour de x),
puis le roulis (roll, autour de z).

### `NkQuatT#6`

Crée le quaternion depuis sa partie vecteur (x, y, z) et sa partie nombre (w), sans le normaliser.

### `NkQuatT#7`

La rotation contenue dans une matrice 4 x 4. La translation est ignorée et l'échelle retirée (les axes de la matrice
sont normalisés d'abord).

### `NkQuatT#8`

Crée le quaternion depuis un [[NkVec4T]] (x, y, z, w), sans le normaliser.

### `NkQuatT#9`

La plus petite rotation qui amène la direction `sourceVector` sur la direction `targetVector`. Les deux vecteurs n'ont
pas besoin d'être unitaires. Deux directions opposées donnent un demi-tour autour d'un axe perpendiculaire.

### `NkQuatT#10`

Copie une rotation.

### `NkQuatT#11`

Déplace une rotation (même effet qu'une copie).

### `operator=#1`

Copie une rotation.

### `operator=#2`

Déplace une rotation (même effet qu'une copie).

### `operator T *`

Donne l'adresse de `data`, dans l'ordre x, y, z, w.

### `operator const T *`

Comme la conversion précédente, en lecture seule.

### `operator[]#1`

Accès à un nombre par son indice : 0 pour x, 1 pour y, 2 pour z, 3 pour w. Seuls les deux derniers bits de l'indice
comptent : `q[4]` rend x, sans erreur.

### `operator[]#2`

Comme l'accès précédent, en lecture seule.

### `operator+`

Additionne les quatre nombres un à un. Le résultat n'est en général pas une rotation : sert surtout aux mélanges,
suivis de `Normalize`.

### `operator-`

Soustrait les quatre nombres un à un. Même remarque que `operator+`.

### `operator*#1`

Combine deux rotations (le produit de Hamilton). Dans `a * b`, `b` s'applique d'abord, puis `a`. Pour tourner d'abord
avec `roulis`, puis `tangage`, puis `lacet`, écris `lacet * tangage * roulis`.

### `operator*#2`

Multiplie les quatre nombres par un nombre. Le résultat n'est plus de longueur 1.

### `operator/`

Divise les quatre nombres par un nombre (une division, puis quatre multiplications).

### `operator+=`

Ajoute un quaternion à celui-ci, nombre par nombre.

### `operator-=`

Retire un quaternion de celui-ci, nombre par nombre.

### `operator*=#1`

Combine : `q *= r` donne `q * r`, donc `r` s'applique avant l'ancienne valeur de `q`.

### `operator*=#2`

Multiplie les quatre nombres par un nombre.

### `operator*#3`

Tourne un vecteur 3D : `q * v`. Le quaternion doit être de longueur 1, sinon le vecteur change aussi de longueur.
`v * q` donne le même résultat.

### `operator NkMat4T<T>`

La matrice 4 x 4 de la même rotation, sans translation. Elle est `explicit` : écris `static_cast<NkMat4f>(q)`, ou
plus simplement `q.ToMat4()`. Le quaternion doit être de longueur 1.

### `ToMat4`

La matrice 4 x 4 de la même rotation : le même calcul que la conversion, plus lisible.

### `operator NkEulerAngle`

Les angles d'Euler de la rotation : pitch (autour de x), yaw (autour de y), roll (autour de z). Plusieurs triplets
d'angles donnent la même rotation, et près de 90 degrés deux angles se confondent (le blocage de cardan) : un
aller-retour angles, quaternion, angles ne rend pas toujours les mêmes nombres. Si tu as besoin de tes angles, garde-les.

### `Dot`

Le produit scalaire des quatre nombres. Entre deux rotations de longueur 1, plus il est proche de 1 (ou de -1), plus
elles se ressemblent : `q` et `-q` sont la même rotation.

### `LenSq`

Le carré de la longueur (des quatre nombres).

### `Len`

La longueur. Elle vaut 0 si son carré est sous 1e-12. Une rotation valide a une longueur de 1.

### `IsNormalized`

Dit si la longueur vaut 1. La tolérance est de 2e-12 sur le carré, en `float32` : presque une égalité exacte. Un
quaternion juste normalisé peut répondre `false` à cause des arrondis.

### `GimbalPole`

Dit si la rotation est près d'un blocage de cardan pour la conversion en angles d'Euler : 1 ou -1 près d'un pôle,
0 sinon. Le test regarde x * y + z * w, avec un seuil de 0,499.

### `Angle`

L'angle de la rotation, entre 0 et 180 degrés : 2 * acos(|w|).

### `Axis`

L'axe de la rotation, de longueur 1. Pour une rotation presque nulle, l'axe n'a pas de sens et la fonction rend
(0, 1, 0).

### `Normalize`

Ramène la longueur à 1. Un quaternion presque nul (carré de la longueur sous 1e-12) reste tel quel.

### `Normalized`

Rend une copie de longueur 1 et laisse le quaternion intact.

### `Conjugate`

Le conjugué : (-x, -y, -z, w). Pour une rotation de longueur 1, c'est la rotation inverse.

### `Inverse`

La rotation inverse, qui annule celle-ci : `q.Inverse() * q` est l'identité. Le calcul rend le conjugué : il suppose
une longueur de 1. Normalise d'abord si tu n'en es pas sûr.

### `Mix`

Le mélange linéaire des quatre nombres : (1 - t) * ce quaternion + t * `target`. Le résultat n'est pas normalisé et
le chemin court n'est pas choisi pour toi.

### `Lerp`

Le même calcul que `Mix`.

### `NLerp`

`Mix` puis normalisation : rapide, avec une vitesse de rotation pas tout à fait constante. Le chemin court n'est pas
choisi pour toi : si `Dot(target)` est négatif, passe `target * -1` pour éviter le grand tour.

### `SLerp`

Tourne de cette rotation vers `target` à vitesse d'angle constante : `t = 0` rend celle-ci, `t = 1` rend `target`.
Le chemin le plus court est choisi pour toi, et deux rotations presque égales passent par `NLerp`. Le résultat est
normalisé. C'est le bon choix pour animer une caméra ou un objet.

### `Forward`

L'avant de l'objet tourné : la rotation appliquée à (0, 0, 1).

### `Back`

L'arrière de l'objet tourné : la rotation appliquée à (0, 0, -1).

### `Up`

Le haut de l'objet tourné : la rotation appliquée à (0, 1, 0).

### `Down`

Le bas de l'objet tourné : la rotation appliquée à (0, -1, 0).

### `Right`

La droite de l'objet tourné : la rotation appliquée à (-1, 0, 0). Un observateur qui regarde +z avec +y en haut a sa
droite en -x ; c'est aussi la droite de la caméra. Attention : `NkVec3T::Right()` rend (1, 0, 0), l'axe x, pas cette
droite.

### `Left`

La gauche de l'objet tourné : la rotation appliquée à (1, 0, 0), l'opposé de `Right`.

### `Identity`

La rotation nulle : (0, 0, 0, 1).

### `RotateX`

Une rotation autour de l'axe x (le tangage).

### `RotateY`

Une rotation autour de l'axe y (le lacet).

### `RotateZ`

Une rotation autour de l'axe z (le roulis).

### `LookAt#1`

La rotation qui fait regarder un objet dans la direction `lookDirection` (son avant, +z, va vers elle), avec son haut
le plus proche possible de `referenceUp`. Les deux vecteurs sont normalisés pour toi ; ils ne doivent pas être sur la
même droite.

### `LookAt#2`

Comme la précédente, avec deux points : l'objet en `eyePosition` regarde `targetPosition`.

### `Reflection`

Le demi-tour autour de `planeNormal` (normalisée pour toi) : (n, 0). Un quaternion ne sait faire que des rotations,
pas un vrai reflet. Pour le reflet d'un vecteur `v` dans le plan de normale n, prends `-(q * v)`, ou plus simplement
`v.Reflect(n)` de [[NkVec3T]].

### `ToString`

Le texte du quaternion, sous la forme `[x, y, z; w]`, pour un journal ou un message.
