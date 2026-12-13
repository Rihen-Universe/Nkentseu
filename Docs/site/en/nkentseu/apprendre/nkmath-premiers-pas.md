---
titre: Your first program with NKMath
resume: In six steps, you create vectors, measure distances, turn an object, place it with a matrix, mix colors and draw random numbers.
ordre: 40
versions: dev
cles: tutorial first steps vector matrix quaternion color random
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:Foundation/NKMath/vecteurs#creer}}

## Step 2: move and measure

An object at position `p` that moves at speed `v` for 2 seconds will be at `p + v * 2`. You measure distance and length with `Distance` and `Len`.

{{extrait:Foundation/NKMath/vecteurs#calculer}}

To get only a direction, without a length, call `Normalized()`:

{{extrait:Foundation/NKMath/vecteurs#normaliser}}

## Step 3: turn with a quaternion

To turn, give an angle and then an axis to an [[NkQuatT]]. Then multiply the quaternion by a vector: the vector turns.

{{extrait:Foundation/NKMath/quaternions#creer}}

{{extrait:Foundation/NKMath/quaternions#tourner}}

## Step 4: place an object with a matrix

A matrix [[NkMat4T]] keeps the position, the rotation and the size of an object in one value. `TRS` builds it, `TransformPoint` places a point of the object in the world, and `Inverse` goes the other way.

{{extrait:Foundation/NKMath/matrices#trs}}

{{extrait:Foundation/NKMath/matrices#inverse}}

> [!attention] The order of matrices
> In `A * B`, B is applied first. Turning then moving is not the same as moving then turning.

{{extrait:Foundation/NKMath/matrices#ordre}}

## Step 5: colors

{{extrait:Foundation/NKMath/couleurs#creer}}

{{extrait:Foundation/NKMath/couleurs#melanger}}

## Step 6: random numbers you can replay

With [[NkLcg32]], the same seed always gives the same sequence: your level is built the same way at every launch.

{{extrait:Foundation/NKMath/aleatoire#rejouable}}

## What next

- Read [NKMath: vectors, matrices and math](@/manuel/foundation/nkmath) for angles, math functions, rectangles and pitfalls.
- All the complete examples are in [The NKMath examples](@/guides/exemples-nkmath).
