# Ton premier programme avec NKMath

En six étapes, tu crées des vecteurs, tu mesures des distances, tu tournes un objet, tu le places avec une matrice, tu mélanges des couleurs et tu tires des nombres au hasard.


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

```cpp
const NkVec3f position(1.0f, 2.0f, 3.0f);
const NkVec3f vitesse(0.5f, 0.0f, -1.0f);
const NkVec3f rien;                 // sans argument : (0, 0, 0)
const NkVec3f partout(7.0f);        // un seul nombre : (7, 7, 7)
NkPrintln("position : {:.1f} {:.1f} {:.1f}", position.x, position.y, position.z);
NkPrintln("rien : {:.1f} {:.1f} {:.1f}", rien.x, rien.y, rien.z);
NkPrintln("partout : {:.1f} {:.1f} {:.1f}", partout.x, partout.y, partout.z);
```


## Étape 2 : déplacer et mesurer

Un objet à la position `p` qui avance à la vitesse `v` pendant 2 secondes sera à `p + v * 2`. La distance et la longueur se mesurent avec `Distance` et `Len`.

```cpp
const NkVec3f apres = position + vitesse * 2.0f; // où sera l'objet après 2 secondes
NkPrintln("après 2 s : {:.1f} {:.1f} {:.1f}", apres.x, apres.y, apres.z);
NkPrintln("vitesse : longueur {:.3f}, longueur au carré {:.2f}", vitesse.Len(), vitesse.LenSq());
NkPrintln("distance entre position et apres : {:.2f}", position.Distance(apres));
```


Pour avoir seulement une direction, sans longueur, appelle `Normalized()` :

```cpp
const NkVec3f direction = NkVec3f(3.0f, 0.0f, 4.0f).Normalized(); // même sens, longueur 1
NkPrintln("direction : {:.1f} {:.1f} {:.1f}, longueur {:.1f}", direction.x, direction.y, direction.z, direction.Len());
NkVec3f modifie(0.0f, 10.0f, 0.0f);
modifie.Normalize(); // change le vecteur lui-même
NkPrintln("modifié sur place : {:.1f} {:.1f} {:.1f}", modifie.x, modifie.y, modifie.z);
```


## Étape 3 : tourner avec un quaternion

Pour tourner, donne un angle puis un axe à un [[NkQuatT]]. Multiplie ensuite le quaternion par un vecteur : le vecteur tourne.

```cpp
// Un quaternion se crée avec un angle PUIS un axe.
const NkQuatf quartDeTour(NkAngle::FromDeg(90.0f), NkVec3f::Up());
const NkQuatf rien; // sans argument : l'identité, qui ne tourne pas
NkPrintln("angle de la rotation : {:.1f} degrés", quartDeTour.Angle().Deg());
NkPrintln("angle de l'identité : {:.1f} degrés", rien.Angle().Deg());
NkPrintln("longueur : {:.1f}", quartDeTour.Len()); // un quaternion de rotation a la longueur 1
```


```cpp
// Multiplier un quaternion par un vecteur tourne le vecteur.
const NkVec3f devant = NkVec3f::Forward(); // (0, 0, 1)
const NkVec3f tourne = quartDeTour * devant;
NkPrintln("devant tourné de 90 degrés autour de Y : {:.1f} {:.1f} {:.1f}", tourne.x, tourne.y, tourne.z);
// Le quaternion sait aussi dire où est son « devant ».
const NkVec3f regard = quartDeTour.Forward();
NkPrintln("son devant : {:.1f} {:.1f} {:.1f}", regard.x, regard.y, regard.z);
```


## Étape 4 : placer un objet avec une matrice

Une matrice [[NkMat4T]] range en un seul objet la position, la rotation et la taille d'un objet. `TRS` les assemble, `TransformPoint` place un point de l'objet dans le monde, et `Inverse` fait le chemin inverse.

```cpp
// TRS range « position, rotation, échelle » dans une seule matrice : c'est la matrice d'un objet du monde.
const NkQuatf rotation(NkAngle::FromDeg(90.0f), NkVec3f::Up());
const NkMat4f monde = NkMat4f::TRS(NkVec3f(5.0f, 0.0f, 0.0f), rotation, NkVec3f(2.0f, 2.0f, 2.0f));
const NkVec3f coin = monde.TransformPoint(NkVec3f(0.0f, 0.0f, 1.0f));
NkPrintln("un point de l'objet, placé dans le monde : {:.1f} {:.1f} {:.1f}", coin.x, coin.y, coin.z);
```


```cpp
// L'inverse défait la transformation : du monde vers l'objet.
const NkMat4f retour = monde.Inverse();
const NkVec3f retrouve = retour.TransformPoint(coin);
NkPrintln("retrouvé dans l'objet : {:.1f} {:.1f} {:.1f}", retrouve.x, retrouve.y, retrouve.z);
NkPrintln("déterminant de l'identité : {:.1f}", neutre.Determinant());
NkPrintln("déterminant d'un agrandissement par 2 : {:.1f}", agrandir.Determinant());
```


> [!attention] L'ordre des matrices
> Dans `A * B`, c'est B qui s'applique en premier. Tourner puis déplacer n'est pas déplacer puis tourner.

```cpp
// Un produit de matrices s'applique de droite à gauche : ici on tourne d'abord, on déplace ensuite.
const NkMat4f tournerPuisDeplacer = deplacement * quartDeTour;
const NkMat4f deplacerPuisTourner = quartDeTour * deplacement;
const NkVec3f a = tournerPuisDeplacer.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
const NkVec3f b = deplacerPuisTourner.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
NkPrintln("tourner puis déplacer : {:.1f} {:.1f} {:.1f}", a.x, a.y, a.z);
NkPrintln("déplacer puis tourner : {:.1f} {:.1f} {:.1f}", b.x, b.y, b.z);
```


## Étape 5 : des couleurs

```cpp
const NkColor orange(255, 128, 0);          // rouge, vert, bleu ; l'opacité vaut 255 par défaut
const NkColor fantome(255, 255, 255, 64);   // blanc, presque transparent
NkPrintln("orange : {} {} {} opacité {}", static_cast<nk_uint32>(orange.r), static_cast<nk_uint32>(orange.g),
          static_cast<nk_uint32>(orange.b), static_cast<nk_uint32>(orange.a));
NkPrintln("fantôme : opacité {}", static_cast<nk_uint32>(fantome.a));
const NkColor rouge = NkColor::Red; // des couleurs toutes faites
NkPrintln("rouge : {} {} {}", static_cast<nk_uint32>(rouge.r), static_cast<nk_uint32>(rouge.g), static_cast<nk_uint32>(rouge.b));
```


```cpp
const NkColor bleu = NkColor::Blue;
const NkColor milieu = rouge.Lerp(bleu, 0.5f); // à mi-chemin entre rouge et bleu
NkPrintln("rouge et bleu à parts égales : {} {} {}", static_cast<nk_uint32>(milieu.r), static_cast<nk_uint32>(milieu.g),
          static_cast<nk_uint32>(milieu.b));
```


## Étape 6 : du hasard qu'on peut rejouer

Avec [[NkLcg32]], la même graine donne toujours la même suite : ton niveau se génère pareil à chaque lancement.

```cpp
// NkLcg32 part d'une graine : la même graine redonne toujours la même suite, sur toutes les machines.
NkLcg32 premier(42u);
NkLcg32 second(42u);
NkPrintln("même graine, premier nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());
NkPrintln("même graine, deuxième nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());

NkLcg32 autre(43u);
NkPrintln("graine 43, premier nombre : {}", autre.NextUInt32());
```


## Et maintenant

- Lis [NKMath : les vecteurs, les matrices et les calculs](@/manuel/foundation/nkmath) pour les angles, les fonctions de calcul, les rectangles et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKMath](@/guides/exemples-nkmath).
