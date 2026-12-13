---
classe: NkVec3T
---
# NkVec3T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A vector with three components: a position, a direction, a velocity or a color in 3D.

## Description

`NkVec3T<T>` holds three values of type `T`. You read them under the name that fits best: `x, y, z` for a position,
`r, g, b` for a color, `u, v, w` for texture coordinates, `pitch, yaw, roll` for angles, or `data[0]` to `data[2]`.
They are the same three slots in memory.

Use a short name: `NkVec3f` (or `NkVec3`) holds `float32` values, `NkVec3d` `float64`, `NkVec3i` `int32` and
`NkVec3u` `uint32`.

Operations work component by component (`a + b`, `a * b`, `a * 2.0f`, `a + 1.0f`). The class also gives the dot
product (`Dot`), the cross product (`Cross`), the length, normalization, projection, interpolation, ready made
directions (`Up`, `Forward`...) and two component reads (`xy`, `xz`...). For 2D, see [[NkVec2T]]; for four
components, [[NkVec4T]].

A vector shorter than 1e-6 counts as zero: `Len` returns 0 and `Normalize` leaves it unchanged.

## Members

### `union`

The three components, under five names: `x, y, z` (position), `r, g, b` (color), `u, v, w` (texture),
`pitch, yaw, roll` (angles) and the array `data[3]`. Writing `v.x` also changes `v.r`, `v.u`, `v.pitch` and
`v.data[0]`.

### `NkVec3T#1`

Creates the vector (0, 0, 0).

### `NkVec3T#2`

Puts the same value in all three components: `NkVec3f(1.0f)` gives (1, 1, 1). The constructor is `explicit`.

### `NkVec3T#3`

Creates the vector (x, y, z).

### `NkVec3T#4`

Creates (xy.x, xy.y, z): a 2D vector plus a height, for example.

### `NkVec3T#5`

Creates (x, yz.x, yz.y).

### `NkVec3T#6`

Reads the first three values of an array. The array must hold at least three values.

### `NkVec3T#7`

Copies a vector of the same type.

### `NkVec3T#8`

Creates a vector from a vector of another type, for example an `NkVec3i` from an `NkVec3f`. Each component is
converted: a `float32` turned into an `int32` loses its fractional part.

### `operator=#1`

Copies a vector of the same type.

### `operator=#2`

Copies a vector of another type, converting each component.

### `operator T *`

Gives the address of `data`: you can pass the vector to a function that expects an array of three `T`.

### `operator const T *`

Same as the previous conversion, read only.

### `operator NkVec3T<U>`

Converts the vector to another component type, without writing the conversion.

### `operator const NkVec3T<U>`

Same as the previous conversion, on a constant vector.

### `operator[]#1`

Access to a component by index: 0 for `x`, 1 for `y`, 2 for `z`. A larger index returns `z`, with no error. Do not
rely on this behavior.

### `operator[]#2`

Same as the previous access, read only.

### `operator-#1`

The opposite vector: (-x, -y, -z).

### `operator+#1`

Adds component by component.

### `operator-#2`

Subtracts component by component. `b - a` is the vector that goes from `a` to `b`.

### `operator*#1`

Multiplies component by component. This is neither the dot product (`Dot`) nor the cross product (`Cross`).

### `operator/#1`

Divides component by component. A zero component in the divisor gives infinity with floating point values.

### `operator+#2`

Adds the same number to all three components. `1.0f + v` works too.

### `operator-#3`

Subtracts the same number from all three components. `1.0f - v` gives (1 - x, 1 - y, 1 - z).

### `operator*#2`

Multiplies all three components by a number. `2.0f * v` works too.

### `operator/#2`

Divides all three components by a number (one division, then three multiplications). `1.0f / v` gives
(1 / x, 1 / y, 1 / z).

### `operator+=#1`

Adds a vector to this one.

### `operator-=#1`

Subtracts a vector from this one.

### `operator*=#1`

Multiplies this one by a vector, component by component.

### `operator/=#1`

Divides this one by a vector, component by component.

### `operator+=#2`

Adds a number to all three components.

### `operator-=#2`

Subtracts a number from all three components.

### `operator*=#2`

Multiplies this one by a number.

### `operator/=#2`

Divides this one by a number.

### `operator++#1`

Adds 1 to all three components, then returns the changed vector (`++v`).

### `operator--#1`

Subtracts 1 from all three components, then returns the changed vector (`--v`).

### `operator++#2`

Adds 1 to all three components and returns the value from before (`v++`).

### `operator--#2`

Subtracts 1 from all three components and returns the value from before (`v--`).

### `Dot`

The dot product: x * other.x + y * other.y + z * other.z. It is positive when both vectors point the same way, zero
when they are perpendicular, negative when they point opposite ways. With two unit vectors, it is the cosine of their
angle.

### `LenSq`

The squared length. It avoids a square root: to compare two distances, compare their squares.

### `Len`

The length of the vector. It is 0 when the squared length is below 1e-12 (a length below 1e-6).

### `Distance`

The distance between two points: the length of `*this - other`.

### `Cross`

The cross product: a vector perpendicular to both others. Its length is the area of the parallelogram they form; it
is zero when both vectors lie on the same line. Order matters: `b.Cross(a)` is the opposite of `a.Cross(b)`. This is
how you compute the normal of a triangle.

### `Normalize`

Changes the vector so its length is 1, keeping its direction. A vector shorter than 1e-6 stays as it is: check its
length first if this case matters to you.

### `Normalized`

Returns a normalized copy and leaves the vector unchanged. Same rule as `Normalize` for a nearly zero vector.

### `IsUnit`

Tells whether the length is 1. The test compares the squared length with 1, with a tolerance of 2e-12 computed in
`float32`: this is almost an exact equality, and a normalized vector can answer `false` because of rounding.

### `Project`

The projection of this vector on the line of `onto`: the part of this vector that goes in the direction of `onto`.
`onto` does not need to be a unit vector. If `onto` is nearly zero, the result is (0, 0, 0).

### `Reject`

The part of this vector that is perpendicular to `onto`: `*this - Project(onto)`. For example, the velocity that
slides along a floor.

### `Reflect`

The bounce of this vector on a surface with normal `normal`, like a ball on a wall. `normal` must be a unit vector,
otherwise the result is wrong.

### `Lerp`

The linear blend between this vector and `to`: `t = 0` returns this vector, `t = 1` returns `to`, `t = 0.5` the
middle. `t` is not clamped: outside [0, 1], the result goes on along the same line.

### `NLerp`

`Lerp` then normalization. Use it to blend two directions quickly, with a turning speed that is not quite constant.

### `SLerp`

Turns from one direction to another at a constant angular speed, on the unit sphere. Both vectors are normalized
first and the result is a unit vector. Three cases to know: for `t` below 0.01, the result is a plain `Lerp` (not
normalized); two nearly equal directions go through `NLerp`; two opposite directions have no single path and the
result is not reliable.

### `Collinear`

Tells whether both vectors lie on the same line (same way or opposite way): the squared length of their cross product
must be below 1e-12. In practice, the vectors must be almost exactly collinear.

### `Zero`

The vector (0, 0, 0).

### `One`

The vector (1, 1, 1).

### `Up`

Up: (0, 1, 0).

### `Down`

Down: (0, -1, 0).

### `Left`

The -x axis: (-1, 0, 0). Watch out: `NkQuatT::Left()` at identity returns (1, 0, 0), the left of a viewer who
looks toward +z with +y up.

### `Right`

The x axis: (1, 0, 0). Watch out: `NkQuatT::Right()` at identity returns (-1, 0, 0), the right of a viewer who
looks toward +z with +y up (the camera's right).

### `Forward`

Forward: (0, 0, 1). Check the convention of your camera or engine: some look toward -z.

### `Backward`

Backward: (0, 0, -1).

### `ToString`

The text of the vector, as `(x, y, z)`, for a log or a message.

### `xy`

With no argument, returns (x, y) in an [[NkVec2T]]. With a 2D vector or two numbers, replaces x and y and keeps z.

### `xz`

With no argument, returns (x, z) in an [[NkVec2T]]: the position on the ground when y is the height. With a 2D vector
or two numbers, replaces x and z and keeps y.

### `yz`

With no argument, returns (y, z). With a 2D vector or two numbers, replaces y and z and keeps x.

### `yx`

With no argument, returns (y, x). With a 2D vector or two numbers, puts the first in y and the second in x.

### `zx`

With no argument, returns (z, x). With a 2D vector or two numbers, puts the first in z and the second in x.

### `zy`

With no argument, returns (z, y). With a 2D vector or two numbers, puts the first in z and the second in y.
