---
titre: NKMath : les vecteurs, les matrices et les calculs
resume: Des vecteurs, des angles, des matrices, des quaternions, des couleurs, du hasard, des rectangles et les fonctions de calcul de tous les jours. Tout ce qu'il faut pour placer, tourner et dessiner des objets.
ordre: 40
versions: dev
cles: vecteur matrice quaternion angle couleur hasard random rectangle segment plage lerp clamp sqrt rotation camera hsv
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

NKMath est la boîte à outils de calcul de Nkentseu. Un jeu, un éditeur ou une simulation place des objets dans l'espace, les tourne, les déplace et leur donne des couleurs. NKMath fait ces calculs.

Tu y trouves huit familles d'outils.

- **Des vecteurs.** [[NkVec3T]] est un point ou une direction dans l'espace, avec trois nombres : `x`, `y`, `z`. Il existe aussi en 2D ([[NkVec2T]]) et en 4D ([[NkVec4T]]). Les noms courts sont `NkVec2f`, `NkVec3f`, `NkVec4f` (nombres réels), `NkVec3i` (entiers), `NkVec3d` (réels doubles), `NkVec3u` (entiers sans signe).
- **Des angles.** [[NkAngle]] garde un angle, en degrés ou en radians, sans que tu aies à te souvenir de l'unité. [[NkEulerAngle]] regroupe trois angles : tangage, lacet et roulis.
- **Des fonctions.** `NkSqrt`, `NkClamp`, `NkLerp`, `NkSin`... Les calculs de tous les jours, sans la bibliothèque standard.
- **Des matrices.** [[NkMat4T]] (nom court `NkMat4f`) range un déplacement, une rotation et un agrandissement dans un seul objet. Il existe aussi en 2x2 ([[NkMat2T]]) et 3x3 ([[NkMat3T]]).
- **Des quaternions.** [[NkQuatT]] (nom court `NkQuatf`) représente une rotation. Il se mélange mieux que des angles.
- **Des couleurs.** [[NkColor]] (huit bits par canal), [[NkColorF]] (réels entre 0 et 1) et [[NkHSV]] (teinte, saturation, valeur).
- **Du hasard.** [[NkRandom]] donne des nombres différents à chaque lancement. [[NkLcg32]] donne la même suite à chaque fois, pour une scène que tu veux rejouer.
- **Des formes simples.** Des rectangles ([[NkRectT]]), des segments ([[NkSegment]]) et des plages de valeurs ([[NkRangeT]]).

## Quand l'utiliser

- Tu places un objet dans un monde 3D : `NkVec3f` pour sa position, `NkQuatf` pour son orientation, `NkMat4f` pour envoyer le tout à la carte graphique.
- Tu déplaces quelque chose en douceur : `NkLerp` ou `Lerp` entre deux valeurs.
- Tu écris une interface : `NkRect2i` donne la zone d'un bouton, et `Contains` dit si la souris est dedans.
- Tu veux un monde qui se génère de la même façon à chaque fois : `NkLcg32` avec une graine fixe.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKMath"])
```

Dans un fichier C++ :

```cpp fragment
#include "NKMath/NKMath.h"   // tout NKMath : vecteurs, angles, matrices, quaternions, couleurs, hasard, formes

using namespace nkentseu;
using namespace nkentseu::math;   // les noms de NKMath vivent dans nkentseu::math
```

> [!attention] Deux espaces de noms
> Les types de NKMath sont dans `nkentseu::math`. Les types de taille fixe de NKCore (`nk_uint32`...) sont dans `nkentseu`. Écris les deux lignes `using namespace` ci-dessus, ou préfixe chaque nom.

## Les repères à connaître

- **Y est en haut, Z est devant, X est à droite.** `NkVec3f::Up()` vaut `(0, 1, 0)`, `Forward()` vaut `(0, 0, 1)`, `Right()` vaut `(1, 0, 0)`.
- **Une rotation positive suit la règle de la main droite** : le pouce sur l'axe, les doigts montrent le sens.
- **`M * v` applique la matrice `M` au vecteur `v`.** Dans un produit `A * B`, B s'applique en premier.
- **Les angles sont en degrés quand tu les écris, et gardés dans `]-180, 180]`.**

## Les vecteurs

Un vecteur se crée avec ses nombres, ou sans argument (tout à zéro), ou avec un seul nombre (le même partout). Tu lis ses composantes avec `x`, `y`, `z` (et `w` pour la 4D). Pour une couleur, les mêmes cases s'appellent aussi `r`, `g`, `b`.

{{extrait:Foundation/NKMath/vecteurs#creer}}

Les opérateurs `+`, `-`, `*` (par un nombre) et `/` marchent comme sur des nombres.

{{extrait:Foundation/NKMath/vecteurs#calculer}}

Les méthodes les plus utiles :

- `Len()` et `LenSq()` : la longueur, et la longueur au carré (plus rapide, sans racine carrée : utile pour comparer deux distances).
- `Distance(autre)` : la distance entre deux points.
- `Normalized()` rend un vecteur de même sens et de longueur 1. `Normalize()` change le vecteur lui-même.
- `Dot(autre)` : le produit scalaire. Il vaut 0 pour deux directions perpendiculaires.
- `Cross(autre)` (3D seulement) : le produit vectoriel, un vecteur perpendiculaire aux deux.
- `Lerp(vers, t)` : le point à la fraction `t` du chemin (0 donne le départ, 1 donne l'arrivée). `NLerp` et `SLerp` font la même chose pour des directions.
- `Reflect(normale)` : le rebond sur une surface. `Project(sur)` et `Reject(sur)` : la part d'un vecteur dans une direction, et le reste.
- `Zero()`, `One()`, `Up()`, `Down()`, `Left()`, `Right()`, `Forward()`, `Backward()` : les vecteurs courants.

{{extrait:Foundation/NKMath/vecteurs#normaliser}}

{{extrait:Foundation/NKMath/vecteurs#produits}}

{{extrait:Foundation/NKMath/vecteurs#milieu}}

Les vecteurs 2D ont aussi `Rotate90()`, `Rotate180()`, `Rotate270()` et `Normal()`. Un `NkVec4f` sans argument vaut `(0, 0, 0, 1)` : son `w` est 1, pas 0.

{{extrait:Foundation/NKMath/vecteurs#autres}}

{{exemple:Foundation/NKMath/vecteurs}}

> [!attention] Une comparaison avec == est large
> Pour des réels, `a == b` dit « oui » quand chaque composante est très proche (moins de 1e-12 d'écart). Ce n'est pas une égalité de bits.

> [!attention] Normaliser un vecteur nul
> `Normalized()` d'un vecteur de longueur nulle (ou presque) rend ce vecteur tel quel : pas d'erreur, mais pas de direction non plus, la longueur reste 0. Vérifie `LenSq()` avant si ton vecteur peut être nul.

## Les angles

[[NkAngle]] se crée avec `NkAngle::FromDeg(degrés)` ou `NkAngle::FromRad(radians)`. Tu relis la valeur avec `Deg()` ou `Rad()`. Il garde l'angle entre -180 (exclu) et 180 degrés : 370 degrés devient 10, et 90 plus 180 devient -90.

{{extrait:Foundation/NKMath/angles_et_fonctions#angle}}

{{extrait:Foundation/NKMath/angles_et_fonctions#tour}}

[[NkEulerAngle]] regroupe trois angles : `pitch` (tangage, autour de X), `yaw` (lacet, autour de Y) et `roll` (roulis, autour de Z).

{{extrait:Foundation/NKMath/angles_et_fonctions#euler}}

## Les fonctions de calcul

Les fonctions de NKMath s'écrivent avec le préfixe `Nk` : `NkSqrt`, `NkPow`, `NkSin`, `NkCos`, `NkTan`, `NkAtan2`, `NkFloor`, `NkCeil`, `NkRound`, `NkAbs`, `NkMin`, `NkMax`, `NkClamp`, `NkLerp`, `NkSmoothstep`... Elles existent pour des réels de 32 bits et de 64 bits. Les constantes s'appellent `NK_PI_F`, `NK_2PI_F`, `NK_PI_2_F` (la version `_F` est en réel de 32 bits).

{{extrait:Foundation/NKMath/angles_et_fonctions#bornes}}

{{extrait:Foundation/NKMath/angles_et_fonctions#interpoler}}

{{extrait:Foundation/NKMath/angles_et_fonctions#puissances}}

Pour comparer deux réels, n'utilise pas `==`. Les réels ont de petites erreurs d'arrondi. Utilise `NkNearlyEqual(a, b)` ou `NkIsNearlyZero(x)`.

{{extrait:Foundation/NKMath/angles_et_fonctions#comparer}}

Quelques fonctions travaillent sur des entiers : `NkGcd` et `NkLcm` (plus grand diviseur et plus petit multiple communs), `NkIsPowerOf2`, `NkNextPowerOf2`, `NkPopcount`, `NkClz`, `NkCtz`.

{{extrait:Foundation/NKMath/angles_et_fonctions#entiers}}

{{exemple:Foundation/NKMath/angles_et_fonctions}}

## Les matrices

Une matrice [[NkMat4T]] de 4 lignes et 4 colonnes range un déplacement, une rotation et un agrandissement. Tu la crées avec une fonction :

- `NkMat4f::Identity()` : la matrice qui ne change rien.
- `NkMat4f::Translation(vec3)` : un déplacement.
- `NkMat4f::RotationX(angle)`, `RotationY(angle)`, `RotationZ(angle)`, `Rotation(axe, angle)` : une rotation.
- `NkMat4f::Scaling(vec3)` : un agrandissement.
- `NkMat4f::TRS(position, rotation, échelle)` : les trois d'un coup, pour un objet du monde. La rotation est un quaternion.
- `NkMat4f::LookAt(oeil, cible, haut)` : la matrice de vue d'une caméra.
- `NkMat4f::Perspective(champ de vision vertical, rapport largeur/hauteur, plan proche, plan lointain)` : la projection en perspective. `NkMat4f::Orthogonal(...)` : la projection sans perspective.

Pour appliquer une matrice, `TransformPoint(point)` déplace, tourne et agrandit un point. `TransformVector(direction)` tourne et agrandit une direction sans la déplacer.

{{extrait:Foundation/NKMath/matrices#identite}}

{{extrait:Foundation/NKMath/matrices#transformer}}

L'ordre compte. Le produit `A * B` applique B d'abord, puis A.

{{extrait:Foundation/NKMath/matrices#ordre}}

{{extrait:Foundation/NKMath/matrices#trs}}

`Inverse()` rend la matrice qui défait l'autre. `Transpose()` échange lignes et colonnes. `Determinant()` donne un nombre qui vaut 0 si la matrice ne peut pas être inversée.

{{extrait:Foundation/NKMath/matrices#inverse}}

{{extrait:Foundation/NKMath/matrices#camera}}

{{exemple:Foundation/NKMath/matrices}}

> [!attention] Une matrice sans argument est nulle
> `NkMat4f m;` remplit la matrice de zéros, pas d'une identité. Une matrice nulle écrase tout ce qu'elle touche. Écris `NkMat4f::Identity()`.

> [!attention] Inverse d'une matrice qui ne s'inverse pas
> Si la matrice ne peut pas être inversée (son déterminant est nul), `Inverse()` rend l'identité sans rien dire. Si ça peut arriver chez toi, teste `Determinant()` avant.

Les données sont rangées par colonnes (c'est la convention d'OpenGL). `m.data` donne les 16 nombres à la suite, `m.mat[colonne][ligne]` un nombre. `m.position` est la dernière colonne : l'endroit où la matrice place l'origine.

## Les quaternions

Un quaternion [[NkQuatT]] décrit une rotation avec quatre nombres. Tu n'as pas à les lire : tu le crées avec un angle et un axe, et tu l'utilises.

Pourquoi pas seulement trois angles ? Avec trois angles, certaines orientations se « bloquent » (le blocage de cardan), et mélanger deux orientations donne de drôles de trajets. Un quaternion n'a pas ces défauts.

{{extrait:Foundation/NKMath/quaternions#creer}}

> [!attention] L'angle d'abord, puis l'axe
> Le constructeur est `NkQuatf(angle, axe)` : l'angle en premier, puis l'axe.

Multiplier un quaternion par un vecteur tourne le vecteur. Multiplier deux quaternions compose deux rotations : comme pour les matrices, la rotation de droite s'applique d'abord.

{{extrait:Foundation/NKMath/quaternions#tourner}}

{{extrait:Foundation/NKMath/quaternions#composer}}

`SLerp(autre, t)` mélange deux rotations : c'est le bon outil pour animer une orientation de l'une à l'autre. `NLerp` est plus rapide et un peu moins régulier.

{{extrait:Foundation/NKMath/quaternions#melanger}}

On passe d'une forme à l'autre facilement :

{{extrait:Foundation/NKMath/quaternions#conversions}}

`NkQuatf::LookAt(direction, haut)` oriente un objet pour qu'il regarde dans une direction. Utilise-la avec une direction horizontale.

{{extrait:Foundation/NKMath/quaternions#regarder}}

> [!attention] Problème connu : LookAt avec une direction inclinée
> `NkQuatf::LookAt(direction, haut)` donne un mauvais résultat quand la direction n'est pas horizontale : le quaternion rendu ne regarde pas exactement vers la direction demandée. Pour une direction horizontale, le résultat est juste. Pour une direction inclinée, compose toi-même un cap (une rotation autour de Y) et une inclinaison (une rotation autour de X), comme dans l'exemple ci-dessus.

{{exemple:Foundation/NKMath/quaternions}}

## Les couleurs

[[NkColor]] garde quatre nombres entre 0 et 255 : rouge, vert, bleu et opacité (255 est opaque). Des couleurs toutes faites existent : `NkColor::Red`, `NkColor::Blue`, `NkColor::SkyBlue`...

{{extrait:Foundation/NKMath/couleurs#creer}}

`NkColor::RGBf(r, g, b)` prend des réels entre 0 et 1 (comme dans un shader). [[NkColorF]] garde des réels entre 0 et 1 : `ToColorF()` y mène.

{{extrait:Foundation/NKMath/couleurs#flottant}}

Pour changer une couleur : `Lighten(quantité)`, `Darken(quantité)`, `WithAlpha(opacité)`, `ToGrayscale()`, et `Lerp(autre, t)` pour mélanger deux couleurs.

{{extrait:Foundation/NKMath/couleurs#ajuster}}

{{extrait:Foundation/NKMath/couleurs#melanger}}

[[NkHSV]] décrit une couleur par sa teinte (0 à 360 degrés), sa saturation et sa valeur (0 à 100). C'est pratique pour faire défiler les couleurs de l'arc-en-ciel : tu ne changes que la teinte.

{{extrait:Foundation/NKMath/couleurs#teinte}}

{{exemple:Foundation/NKMath/couleurs}}

## Le hasard

Deux outils, pour deux besoins.

[[NkRandom]] est unique dans le programme. Tu l'appelles par `NkRand` : `NkRand.NextInt32(1, 7)` rend un entier de 1 à 6 (la borne haute est exclue), `NkRand.NextFloat32(a, b)` un réel de `a` inclus à `b` exclu. Sa suite est différente à chaque lancement.

[[NkLcg32]] est un petit générateur que tu crées toi-même avec une graine : `NkLcg32 hasard(42u);`. La même graine redonne toujours la même suite de nombres, sur toutes les machines. C'est ce qu'il te faut pour un niveau, un terrain ou un test que tu veux rejouer. `Seed(graine)` revient au début ; `State()` donne la position pour reprendre plus tard.

{{extrait:Foundation/NKMath/aleatoire#hasard}}

{{extrait:Foundation/NKMath/aleatoire#rejouable}}

{{extrait:Foundation/NKMath/aleatoire#reprendre}}

{{exemple:Foundation/NKMath/aleatoire}}

> [!attention] Ne tire pas un secret avec ces outils
> `NkRandom` et `NkLcg32` ne sont pas faits pour la sécurité. Ne les utilise pas pour un mot de passe, un jeton ou une clé.

## Rectangles, segments et plages

Un rectangle [[NkRectT]] (`NkRect2i` pour des entiers, `NkRect2f` pour des réels) a une position `x`, `y` (son coin en haut à gauche) et une taille `width`, `height`. `Contains(x, y)` dit si un point est dedans (le bord du bas et celui de droite sont exclus). `GetCenter()` donne le centre.

{{extrait:Foundation/NKMath/formes_2d#rectangle}}

Un segment [[NkSegment]] relie deux points : `points[0]` et `points[1]`. `Length()` donne sa longueur.

{{extrait:Foundation/NKMath/formes_2d#segment}}

Une plage [[NkRangeT]] (`NkRange` pour des réels, `NkRangeInt` pour des entiers) va d'un minimum à un maximum. `Contains`, `Clamp`, `Overlaps`, `Length` et `Center` répondent aux questions courantes. `NkRange::Intersect(a, b)` rend la partie commune de deux plages.

{{extrait:Foundation/NKMath/formes_2d#plage}}

{{exemple:Foundation/NKMath/formes_2d}}

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKMath](@/apprendre/nkmath-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKMath](@/guides/exemples-nkmath).
- La [référence de NKMath](@/reference/foundation/nkmath) liste chaque type et chaque fonction, avec sa signature.
- NKMath contient aussi des outils plus spécialisés (calcul vectoriel accéléré, enveloppe convexe, découpage de polygones, surfaces d'eau). Ils sont dans la référence.
