---
titre: NKMath: vectors, matrices and math
resume: Vectors, angles, matrices, quaternions, colors, random numbers, rectangles and the everyday math functions. Everything you need to place, turn and draw objects.
ordre: 40
versions: dev
cles: vector matrix quaternion angle color random rectangle segment range lerp clamp sqrt rotation camera hsv
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

NKMath is the math toolbox of Nkentseu. A game, an editor or a simulation puts objects in space, turns them, moves them and gives them colors. NKMath does these calculations.

You find eight families of tools.

- **Vectors.** [[NkVec3T]] is a point or a direction in space, with three numbers: `x`, `y`, `z`. It also exists in 2D ([[NkVec2T]]) and in 4D ([[NkVec4T]]). The short names are `NkVec2f`, `NkVec3f`, `NkVec4f` (real numbers), `NkVec3i` (integers), `NkVec3d` (double reals), `NkVec3u` (unsigned integers).
- **Angles.** [[NkAngle]] keeps an angle, in degrees or in radians, so you do not have to remember the unit. [[NkEulerAngle]] groups three angles: pitch, yaw and roll.
- **Functions.** `NkSqrt`, `NkClamp`, `NkLerp`, `NkSin`... The everyday calculations, without the standard library.
- **Matrices.** [[NkMat4T]] (short name `NkMat4f`) keeps a move, a rotation and a scale in one object. It also exists as 2x2 ([[NkMat2T]]) and 3x3 ([[NkMat3T]]).
- **Quaternions.** [[NkQuatT]] (short name `NkQuatf`) is a rotation. It blends better than angles.
- **Colors.** [[NkColor]] (eight bits per channel), [[NkColorF]] (reals between 0 and 1) and [[NkHSV]] (hue, saturation, value).
- **Random numbers.** [[NkRandom]] gives different numbers at each launch. [[NkLcg32]] gives the same sequence every time, for a scene you want to replay.
- **Simple shapes.** Rectangles ([[NkRectT]]), segments ([[NkSegment]]) and ranges of values ([[NkRangeT]]).

## When to use it

- You place an object in a 3D world: `NkVec3f` for its position, `NkQuatf` for its orientation, `NkMat4f` to send both to the graphics card.
- You move something smoothly: `NkLerp` or `Lerp` between two values.
- You write an interface: `NkRect2i` gives the area of a button, and `Contains` tells whether the mouse is inside.
- You want a world that is built the same way every time: `NkLcg32` with a fixed seed.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKMath"])
```

In a C++ file:

```cpp fragment
#include "NKMath/NKMath.h"   // all of NKMath: vectors, angles, matrices, quaternions, colors, random numbers, shapes

using namespace nkentseu;
using namespace nkentseu::math;   // the names of NKMath live in nkentseu::math
```

> [!attention] Two namespaces
> The NKMath types are in `nkentseu::math`. The fixed-size types of NKCore (`nk_uint32`...) are in `nkentseu`. Write the two `using namespace` lines above, or put a prefix before each name.

## The conventions to know

- **Y is up, Z is forward, X is right.** `NkVec3f::Up()` is `(0, 1, 0)`, `Forward()` is `(0, 0, 1)`, `Right()` is `(1, 0, 0)`.
- **A positive rotation follows the right-hand rule**: thumb on the axis, the fingers show the direction.
- **`M * v` applies the matrix `M` to the vector `v`.** In a product `A * B`, B is applied first.
- **Angles are in degrees when you write them, and are kept in `]-180, 180]`.**

## Vectors

You create a vector with its numbers, or with no argument (all zero), or with one number (the same everywhere). You read its parts with `x`, `y`, `z` (and `w` for 4D). For a color, the same slots are also called `r`, `g`, `b`.

{{extrait:Foundation/NKMath/vecteurs#creer}}

The operators `+`, `-`, `*` (by a number) and `/` work as they do on numbers.

{{extrait:Foundation/NKMath/vecteurs#calculer}}

The most useful methods:

- `Len()` and `LenSq()`: the length, and the length squared (faster, with no square root: useful to compare two distances).
- `Distance(other)`: the distance between two points.
- `Normalized()` returns a vector with the same direction and a length of 1. `Normalize()` changes the vector itself.
- `Dot(other)`: the dot product. It is 0 for two perpendicular directions.
- `Cross(other)` (3D only): the cross product, a vector perpendicular to both.
- `Lerp(to, t)`: the point at fraction `t` of the way (0 gives the start, 1 gives the end). `NLerp` and `SLerp` do the same for directions.
- `Reflect(normal)`: the bounce off a surface. `Project(onto)` and `Reject(onto)`: the part of a vector along a direction, and the rest.
- `Zero()`, `One()`, `Up()`, `Down()`, `Left()`, `Right()`, `Forward()`, `Backward()`: the common vectors.

{{extrait:Foundation/NKMath/vecteurs#normaliser}}

{{extrait:Foundation/NKMath/vecteurs#produits}}

{{extrait:Foundation/NKMath/vecteurs#milieu}}

2D vectors also have `Rotate90()`, `Rotate180()`, `Rotate270()` and `Normal()`. A `NkVec4f` with no argument is `(0, 0, 0, 1)`: its `w` is 1, not 0.

{{extrait:Foundation/NKMath/vecteurs#autres}}

{{exemple:Foundation/NKMath/vecteurs}}

> [!attention] A comparison with == is wide
> For reals, `a == b` says "yes" when every part is very close (less than 1e-12 apart). It is not a bit-for-bit equality.

> [!attention] Normalizing a zero vector
> `Normalized()` of a vector with a length of zero (or almost zero) returns that vector unchanged: no error, but no direction either, the length stays 0. Check `LenSq()` first if your vector can be zero.

## Angles

[[NkAngle]] is created with `NkAngle::FromDeg(degrees)` or `NkAngle::FromRad(radians)`. You read the value back with `Deg()` or `Rad()`. It keeps the angle between -180 (excluded) and 180 degrees: 370 degrees becomes 10, and 90 plus 180 becomes -90.

{{extrait:Foundation/NKMath/angles_et_fonctions#angle}}

{{extrait:Foundation/NKMath/angles_et_fonctions#tour}}

[[NkEulerAngle]] groups three angles: `pitch` (around X), `yaw` (around Y) and `roll` (around Z).

{{extrait:Foundation/NKMath/angles_et_fonctions#euler}}

## Math functions

The functions of NKMath are written with the `Nk` prefix: `NkSqrt`, `NkPow`, `NkSin`, `NkCos`, `NkTan`, `NkAtan2`, `NkFloor`, `NkCeil`, `NkRound`, `NkAbs`, `NkMin`, `NkMax`, `NkClamp`, `NkLerp`, `NkSmoothstep`... They exist for 32-bit and 64-bit reals. The constants are `NK_PI_F`, `NK_2PI_F`, `NK_PI_2_F` (the `_F` version is a 32-bit real).

{{extrait:Foundation/NKMath/angles_et_fonctions#bornes}}

{{extrait:Foundation/NKMath/angles_et_fonctions#interpoler}}

{{extrait:Foundation/NKMath/angles_et_fonctions#puissances}}

Do not compare two reals with `==`. Reals have small rounding errors. Use `NkNearlyEqual(a, b)` or `NkIsNearlyZero(x)`.

{{extrait:Foundation/NKMath/angles_et_fonctions#comparer}}

A few functions work on integers: `NkGcd` and `NkLcm` (greatest common divisor and least common multiple), `NkIsPowerOf2`, `NkNextPowerOf2`, `NkPopcount`, `NkClz`, `NkCtz`.

{{extrait:Foundation/NKMath/angles_et_fonctions#entiers}}

{{exemple:Foundation/NKMath/angles_et_fonctions}}

## Matrices

A matrix [[NkMat4T]] with 4 rows and 4 columns keeps a move, a rotation and a scale. You create it with a function:

- `NkMat4f::Identity()`: the matrix that changes nothing.
- `NkMat4f::Translation(vec3)`: a move.
- `NkMat4f::RotationX(angle)`, `RotationY(angle)`, `RotationZ(angle)`, `Rotation(axis, angle)`: a rotation.
- `NkMat4f::Scaling(vec3)`: a scale.
- `NkMat4f::TRS(position, rotation, scale)`: the three at once, for an object of the world. The rotation is a quaternion.
- `NkMat4f::LookAt(eye, target, up)`: the view matrix of a camera.
- `NkMat4f::Perspective(vertical field of view, width/height ratio, near plane, far plane)`: the perspective projection. `NkMat4f::Orthogonal(...)`: the projection without perspective.

To apply a matrix, `TransformPoint(point)` moves, turns and scales a point. `TransformVector(direction)` turns and scales a direction without moving it.

{{extrait:Foundation/NKMath/matrices#identite}}

{{extrait:Foundation/NKMath/matrices#transformer}}

The order matters. The product `A * B` applies B first, then A.

{{extrait:Foundation/NKMath/matrices#ordre}}

{{extrait:Foundation/NKMath/matrices#trs}}

`Inverse()` returns the matrix that undoes the other one. `Transpose()` swaps rows and columns. `Determinant()` gives a number that is 0 if the matrix cannot be inverted.

{{extrait:Foundation/NKMath/matrices#inverse}}

{{extrait:Foundation/NKMath/matrices#camera}}

{{exemple:Foundation/NKMath/matrices}}

> [!attention] A matrix with no argument is zero
> `NkMat4f m;` fills the matrix with zeros, not with an identity. A zero matrix flattens everything it touches. Write `NkMat4f::Identity()`.

> [!attention] Inverse of a matrix that cannot be inverted
> If the matrix cannot be inverted (its determinant is zero), `Inverse()` returns the identity without saying anything. If this can happen in your code, check `Determinant()` first.

The data is stored by columns (this is the OpenGL convention). `m.data` gives the 16 numbers in a row, `m.mat[column][row]` gives one number. `m.position` is the last column: the place where the matrix puts the origin.

## Quaternions

A quaternion [[NkQuatT]] describes a rotation with four numbers. You do not have to read them: you create it with an angle and an axis, and you use it.

Why not only three angles? With three angles, some orientations get "stuck" (gimbal lock), and blending two orientations gives strange paths. A quaternion does not have these problems.

{{extrait:Foundation/NKMath/quaternions#creer}}

> [!attention] The angle first, then the axis
> The constructor is `NkQuatf(angle, axis)`: the angle first, then the axis.

Multiplying a quaternion by a vector turns the vector. Multiplying two quaternions composes two rotations: as with matrices, the rotation on the right is applied first.

{{extrait:Foundation/NKMath/quaternions#tourner}}

{{extrait:Foundation/NKMath/quaternions#composer}}

`SLerp(other, t)` blends two rotations: it is the right tool to animate an orientation from one to the other. `NLerp` is faster and a little less regular.

{{extrait:Foundation/NKMath/quaternions#melanger}}

You can go from one form to the other easily:

{{extrait:Foundation/NKMath/quaternions#conversions}}

`NkQuatf::LookAt(direction, up)` orients an object so that it looks in a direction. Use it with a horizontal direction.

{{extrait:Foundation/NKMath/quaternions#regarder}}

> [!attention] Known problem: LookAt with a tilted direction
> `NkQuatf::LookAt(direction, up)` gives a wrong result when the direction is not horizontal: the returned quaternion does not look exactly toward the requested direction. For a horizontal direction, the result is right. For a tilted direction, build a heading (a rotation around Y) and a tilt (a rotation around X) yourself, as in the example above.

{{exemple:Foundation/NKMath/quaternions}}

## Colors

[[NkColor]] keeps four numbers between 0 and 255: red, green, blue and opacity (255 is opaque). Ready-made colors exist: `NkColor::Red`, `NkColor::Blue`, `NkColor::SkyBlue`...

{{extrait:Foundation/NKMath/couleurs#creer}}

`NkColor::RGBf(r, g, b)` takes reals between 0 and 1 (as in a shader). [[NkColorF]] keeps reals between 0 and 1: `ToColorF()` leads to it.

{{extrait:Foundation/NKMath/couleurs#flottant}}

To change a color: `Lighten(amount)`, `Darken(amount)`, `WithAlpha(opacity)`, `ToGrayscale()`, and `Lerp(other, t)` to mix two colors.

{{extrait:Foundation/NKMath/couleurs#ajuster}}

{{extrait:Foundation/NKMath/couleurs#melanger}}

[[NkHSV]] describes a color by its hue (0 to 360 degrees), its saturation and its value (0 to 100). It is handy to run through the colors of the rainbow: you change only the hue.

{{extrait:Foundation/NKMath/couleurs#teinte}}

{{exemple:Foundation/NKMath/couleurs}}

## Random numbers

Two tools, for two needs.

[[NkRandom]] is unique in the program. You call it through `NkRand`: `NkRand.NextInt32(1, 7)` returns an integer from 1 to 6 (the upper limit is excluded), `NkRand.NextFloat32(a, b)` returns a real from `a` included to `b` excluded. Its sequence is different at each launch.

[[NkLcg32]] is a small generator that you create yourself with a seed: `NkLcg32 random(42u);`. The same seed always gives the same sequence of numbers, on every machine. This is what you need for a level, a terrain or a test that you want to replay. `Seed(seed)` goes back to the start; `State()` gives the position so you can resume later.

{{extrait:Foundation/NKMath/aleatoire#hasard}}

{{extrait:Foundation/NKMath/aleatoire#rejouable}}

{{extrait:Foundation/NKMath/aleatoire#reprendre}}

{{exemple:Foundation/NKMath/aleatoire}}

> [!attention] Do not draw a secret with these tools
> `NkRandom` and `NkLcg32` are not made for security. Do not use them for a password, a token or a key.

## Rectangles, segments and ranges

A rectangle [[NkRectT]] (`NkRect2i` for integers, `NkRect2f` for reals) has a position `x`, `y` (its top-left corner) and a size `width`, `height`. `Contains(x, y)` tells whether a point is inside (the bottom edge and the right edge are excluded). `GetCenter()` gives the center.

{{extrait:Foundation/NKMath/formes_2d#rectangle}}

A segment [[NkSegment]] joins two points: `points[0]` and `points[1]`. `Length()` gives its length.

{{extrait:Foundation/NKMath/formes_2d#segment}}

A range [[NkRangeT]] (`NkRange` for reals, `NkRangeInt` for integers) goes from a minimum to a maximum. `Contains`, `Clamp`, `Overlaps`, `Length` and `Center` answer the usual questions. `NkRange::Intersect(a, b)` returns the common part of two ranges.

{{extrait:Foundation/NKMath/formes_2d#plage}}

{{exemple:Foundation/NKMath/formes_2d}}

## Going further

- The tutorial [Your first program with NKMath](@/apprendre/nkmath-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKMath examples](@/guides/exemples-nkmath).
- The [NKMath reference](@/reference/foundation/nkmath) lists every type and function, with its signature.
- NKMath also contains more specialized tools (accelerated vector math, convex hull, polygon cutting, water surfaces). They are in the reference.
