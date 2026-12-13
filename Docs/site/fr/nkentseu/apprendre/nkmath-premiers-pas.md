---
titre: Ton premier programme avec NKMath
resume: En six étapes, tu crées des vecteurs, tu mesures des distances, tu tournes un objet, tu le places avec une matrice, tu mélanges des couleurs et tu tires des nombres au hasard.
ordre: 40
versions: dev
cles: tutoriel premiers pas vecteur matrice quaternion couleur hasard
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKMath à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKMath", "NKCore", "NKPlatform", "NKContainers", "NKMemory"])
```

En haut de ton fichier C++ :

```cpp fragment
#include "NKMath/NKMath.h"

using namespace nkentseu;
using namespace nkentseu::math;
```

## Étape 1 : un vecteur pour une position

Une position dans l'espace, ce sont trois nombres. [[NkVec3T]] les range ensemble, et sait calculer avec.

{{extrait:Foundation/NKMath/vecteurs#creer}}

## Étape 2 : déplacer et mesurer

Un objet à la position `p` qui avance à la vitesse `v` pendant 2 secondes sera à `p + v * 2`. La distance et la longueur se mesurent avec `Distance` et `Len`.

{{extrait:Foundation/NKMath/vecteurs#calculer}}

Pour avoir seulement une direction, sans longueur, appelle `Normalized()` :

{{extrait:Foundation/NKMath/vecteurs#normaliser}}

## Étape 3 : tourner avec un quaternion

Pour tourner, donne un angle puis un axe à un [[NkQuatT]]. Multiplie ensuite le quaternion par un vecteur : le vecteur tourne.

{{extrait:Foundation/NKMath/quaternions#creer}}

{{extrait:Foundation/NKMath/quaternions#tourner}}

## Étape 4 : placer un objet avec une matrice

Une matrice [[NkMat4T]] range en un seul objet la position, la rotation et la taille d'un objet. `TRS` les assemble, `TransformPoint` place un point de l'objet dans le monde, et `Inverse` fait le chemin inverse.

{{extrait:Foundation/NKMath/matrices#trs}}

{{extrait:Foundation/NKMath/matrices#inverse}}

> [!attention] L'ordre des matrices
> Dans `A * B`, c'est B qui s'applique en premier. Tourner puis déplacer n'est pas déplacer puis tourner.

{{extrait:Foundation/NKMath/matrices#ordre}}

## Étape 5 : des couleurs

{{extrait:Foundation/NKMath/couleurs#creer}}

{{extrait:Foundation/NKMath/couleurs#melanger}}

## Étape 6 : du hasard qu'on peut rejouer

Avec [[NkLcg32]], la même graine donne toujours la même suite : ton niveau se génère pareil à chaque lancement.

{{extrait:Foundation/NKMath/aleatoire#rejouable}}

## Et maintenant

- Lis [NKMath : les vecteurs, les matrices et les calculs](@/manuel/foundation/nkmath) pour les angles, les fonctions de calcul, les rectangles et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKMath](@/guides/exemples-nkmath).
