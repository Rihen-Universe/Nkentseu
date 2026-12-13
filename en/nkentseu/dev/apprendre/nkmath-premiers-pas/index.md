# Your first program with NKMath

In six steps, you create vectors, measure distances, turn an object, place it with a matrix, mix colors and draw random numbers.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, built and run every time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKMath to the list:

```jenga
with project("MyFirstProgram"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKMath", "NKCore", "NKPlatform", "NKContainers", "NKMemory"])
```

At the top of your C++ file:

```cpp fragment
#include "NKMath/NKMath.h"

using namespace nkentseu;
using namespace nkentseu::math;
```

## Step 1: a vector for a position

A position in space is three numbers. [[NkVec3T]] keeps them together and knows how to compute with them.

```cpp
const NkVec3f position(1.0f, 2.0f, 3.0f);
const NkVec3f vitesse(0.5f, 0.0f, -1.0f);
const NkVec3f rien;                 // sans argument : (0, 0, 0)
const NkVec3f partout(7.0f);        // un seul nombre : (7, 7, 7)
NkPrintln("position : {:.1f} {:.1f} {:.1f}", position.x, position.y, position.z);
NkPrintln("rien : {:.1f} {:.1f} {:.1f}", rien.x, rien.y, rien.z);
NkPrintln("partout : {:.1f} {:.1f} {:.1f}", partout.x, partout.y, partout.z);
```


## Step 2: move and measure

An object at position `p` that moves at speed `v` for 2 seconds will be at `p + v * 2`. You measure distance and length with `Distance` and `Len`.

```cpp
const NkVec3f apres = position + vitesse * 2.0f; // où sera l'objet après 2 secondes
NkPrintln("après 2 s : {:.1f} {:.1f} {:.1f}", apres.x, apres.y, apres.z);
NkPrintln("vitesse : longueur {:.3f}, longueur au carré {:.2f}", vitesse.Len(), vitesse.LenSq());
NkPrintln("distance entre position et apres : {:.2f}", position.Distance(apres));
```


To get only a direction, without a length, call `Normalized()`:

```cpp
const NkVec3f direction = NkVec3f(3.0f, 0.0f, 4.0f).Normalized(); // même sens, longueur 1
NkPrintln("direction : {:.1f} {:.1f} {:.1f}, longueur {:.1f}", direction.x, direction.y, direction.z, direction.Len());
NkVec3f modifie(0.0f, 10.0f, 0.0f);
modifie.Normalize(); // change le vecteur lui-même
NkPrintln("modifié sur place : {:.1f} {:.1f} {:.1f}", modifie.x, modifie.y, modifie.z);
```


## Step 3: turn with a quaternion

To turn, give an angle and then an axis to an [[NkQuatT]]. Then multiply the quaternion by a vector: the vector turns.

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


## Step 4: place an object with a matrix

A matrix [[NkMat4T]] keeps the position, the rotation and the size of an object in one value. `TRS` builds it, `TransformPoint` places a point of the object in the world, and `Inverse` goes the other way.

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


> [!attention] The order of matrices
> In `A * B`, B is applied first. Turning then moving is not the same as moving then turning.

```cpp
// Un produit de matrices s'applique de droite à gauche : ici on tourne d'abord, on déplace ensuite.
const NkMat4f tournerPuisDeplacer = deplacement * quartDeTour;
const NkMat4f deplacerPuisTourner = quartDeTour * deplacement;
const NkVec3f a = tournerPuisDeplacer.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
const NkVec3f b = deplacerPuisTourner.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
NkPrintln("tourner puis déplacer : {:.1f} {:.1f} {:.1f}", a.x, a.y, a.z);
NkPrintln("déplacer puis tourner : {:.1f} {:.1f} {:.1f}", b.x, b.y, b.z);
```


## Step 5: colors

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


## Step 6: random numbers you can replay

With [[NkLcg32]], the same seed always gives the same sequence: your level is built the same way at every launch.

```cpp
// NkLcg32 part d'une graine : la même graine redonne toujours la même suite, sur toutes les machines.
NkLcg32 premier(42u);
NkLcg32 second(42u);
NkPrintln("même graine, premier nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());
NkPrintln("même graine, deuxième nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());

NkLcg32 autre(43u);
NkPrintln("graine 43, premier nombre : {}", autre.NextUInt32());
```


## What next

- Read [NKMath: vectors, matrices and math](@/manuel/foundation/nkmath) for angles, math functions, rectangles and pitfalls.
- All the complete examples are in [The NKMath examples](@/guides/exemples-nkmath).
