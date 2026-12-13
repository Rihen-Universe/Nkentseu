---
classe: NkVec2T
---
# NkVec2T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A vector with two components: a position, a direction, a size or texture coordinates in 2D.

## Description

`NkVec2T<T>` holds two values of type `T`. You read them under the name that fits best: `x` and `y` for a position,
`u` and `v` for a texture, `width` and `height` for a size, `r` and `g` for a color, or `data[0]` and `data[1]`. They
are the same two slots in memory.

You almost never write `NkVec2T` in full: use a short name. `NkVec2f` (or `NkVec2`) holds `float32` values, `NkVec2d`
`float64`, `NkVec2i` `int32` and `NkVec2u` `uint32`.

Operations work component by component: `a + b`, `a * b`, `a * 2.0f`. The class also gives the dot product (`Dot`),
the length (`Len`), normalization (`Normalize`), quarter turns, projection and interpolation. For 3D, see [[NkVec3T]].

A vector shorter than 1e-6 counts as zero: `Len` returns 0 and `Normalize` leaves it unchanged.

## Members

### `union`

The two components, under five names: `x, y` (position), `u, v` (texture), `width, height` (size), `r, g` (color)
and the array `data[2]`. Writing `v.x` also changes `v.u`, `v.width`, `v.r` and `v.data[0]`.

### `NkVec2T#1`

Creates the vector (0, 0).

### `NkVec2T#2`

Puts the same value in both components: `NkVec2f(1.0f)` gives (1, 1). The constructor is `explicit`: write
`NkVec2f(1.0f)`, not `NkVec2f v = 1.0f`.

### `NkVec2T#3`

Creates the vector (x, y).

### `NkVec2T#4`

Reads the first two values of an array. The array must hold at least two values.

### `NkVec2T#5`

Copies a vector of the same type.

### `NkVec2T#6`

Creates a vector from a vector of another type, for example an `NkVec2i` from an `NkVec2f`. Each component is
converted: a `float32` turned into an `int32` loses its fractional part.

### `operator=#1`

Copies a vector of the same type.

### `operator=#2`

Copies a vector of another type, converting each component.

### `operator T *`

Gives the address of `data`: you can pass the vector to a function that expects an array of two `T`.

### `operator const T *`

Same as the previous conversion, read only.

### `operator NkVec2T<U>`

Converts the vector to another component type, without writing the conversion.

### `operator const NkVec2T<U>`

Same as the previous conversion, on a constant vector.

### `operator[]#1`

Access to a component by index, 0 for `x` and 1 for `y`. Only the last bit of the index counts: `v[2]` returns `x`
and `v[3]` returns `y`, with no error. Do not rely on this behavior.

### `operator[]#2`

Same as the previous access, read only.

### `operator-#1`

The opposite vector: (-x, -y).

### `operator+#1`

Adds component by component.

### `operator-#2`

Subtracts component by component. `b - a` is the vector that goes from `a` to `b`.

### `operator*#1`

Multiplies component by component: (a.x * b.x, a.y * b.y). This is not the dot product, which is `Dot`.

### `operator/#1`

Divides component by component. A zero component in the divisor gives infinity with floating point values.

### `operator*#2`

Multiplies both components by a number. `2.0f * v` works too.

### `operator/#2`

Divides both components by a number. The code does one division (1 / number), then two multiplications.

### `operator+=#1`

Adds a vector to this one.

### `operator-=#1`

Subtracts a vector from this one.

### `operator*=#1`

Multiplies this one by a vector, component by component.

### `operator/=#1`

Divides this one by a vector, component by component.

### `operator*=#2`

Multiplies this one by a number.

### `operator/=#2`

Divides this one by a number.

### `operator++#1`

Adds 1 to both components, then returns the changed vector (`++v`).

### `operator--#1`

Subtracts 1 from both components, then returns the changed vector (`--v`).

### `operator++#2`

Adds 1 to both components and returns the value from before (`v++`).

### `operator--#2`

Subtracts 1 from both components and returns the value from before (`v--`).

### `Dot`

The dot product: x * other.x + y * other.y. It is positive when both vectors point the same way, zero when they are
perpendicular, negative when they point opposite ways.

### `LenSq`

The squared length. It avoids a square root: to compare two distances, compare their squares.

### `Len`

The length of the vector. It is 0 when the squared length is below 1e-12 (a length below 1e-6).

### `Distance`

The distance between two points: the length of `*this - other`.

### `Normalize`

Changes the vector so its length is 1, keeping its direction. A vector shorter than 1e-6 stays as it is: check its
length first if this case matters to you.

### `Normalized`

Returns a normalized copy and leaves the vector unchanged. Same rule as `Normalize` for a nearly zero vector.

### `IsUnit`

Tells whether the length is 1. The test compares the squared length with 1, with a tolerance of 2e-12 computed in
`float32`: this is almost an exact equality, and a normalized vector can answer `false` because of rounding.

### `Normal`

The perpendicular vector, turned a quarter turn counterclockwise: (-y, x). It has the same length; normalize it if
you want a unit normal.

### `Rotate90`

Turns a quarter turn counterclockwise: (-y, x). Same result as `Normal`.

### `Rotate180`

Turns a half turn: (-x, -y).

### `Rotate270`

Turns three quarter turns counterclockwise (one quarter turn clockwise): (y, -x).

### `Project`

The projection of this vector on the line of `onto`: the part of this vector that goes in the direction of `onto`.
`onto` does not need to be a unit vector. If `onto` is nearly zero, the result is (0, 0).

### `Reject`

The part of this vector that is perpendicular to `onto`: `*this - Project(onto)`.

### `Reflect`

The bounce of this vector on a surface with normal `normal`, like a ball on a wall. `normal` must be a unit vector,
otherwise the result is wrong.

### `Lerp`

The linear blend between this vector and `to`: `t = 0` returns this vector, `t = 1` returns `to`, `t = 0.5` the
middle. `t` is not clamped: outside [0, 1], the result goes on along the same line.

### `NLerp`

`Lerp` then normalization. Use it to blend two directions quickly, with a turning speed that is not quite constant.

### `SLerp`

Turns from one direction to another at a constant angular speed, on the unit circle. Both vectors are normalized
first and the result is a unit vector. Three cases to know: for `t` below 0.01, the result is a plain `Lerp` (not
normalized); two nearly equal directions go through `NLerp`; two opposite directions have no single path and the
result is not reliable.

### `Collinear`

Tells whether both vectors lie on the same line (same way or opposite way), with the cross product x * other.y -
y * other.x. The tolerance is 1e-12: in practice, the vectors must be exactly collinear.

### `Zero`

The vector (0, 0).

### `One`

The vector (1, 1).

### `UnitX`

The unit vector of the x axis: (1, 0).

### `UnitY`

The unit vector of the y axis: (0, 1).

### `ToString`

The text of the vector, as `(x, y)`, for a log or a message.
