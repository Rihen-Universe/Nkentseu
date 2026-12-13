---
classe: NkVec4T
---
# NkVec4T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A vector with four components: a color with its transparency, or a point in homogeneous coordinates.

## Description

`NkVec4T<T>` holds four values of type `T`. You read them under the name that fits best: `x, y, z, w` for a point or
a direction, `r, g, b, a` for a color with its transparency, or `data[0]` to `data[3]`. They are the same four slots
in memory.

Use a short name: `NkVec4f` (or `NkVec4`) holds `float32` values, `NkVec4d` `float64`, `NkVec4i` `int32` and
`NkVec4u` `uint32`.

Watch `w`: the constructor with no argument gives (0, 0, 0, 1), and the one value constructor puts that value in x,
y and z but 1 in `w`. This is the origin point in homogeneous coordinates. `Zero()` gives (0, 0, 0, 0).

A 3D point is written with `w = 1` and a direction with `w = 0`: a 4 x 4 matrix applies its translation to the point,
not to the direction. The three component reads (`xyz`, `xzw`...) return an [[NkVec3T]].

## Members

### `union`

The four components, under three names: `x, y, z, w`, `r, g, b, a` (color) and the array `data[4]`. Writing `v.x`
also changes `v.r` and `v.data[0]`.

### `NkVec4T#1`

Creates the vector (0, 0, 0, 1): `w` is 1, not 0.

### `NkVec4T#2`

Puts the same value in x, y and z, and 1 in `w`: `NkVec4f(2.0f)` gives (2, 2, 2, 1). The constructor is `explicit`.

### `NkVec4T#3`

Creates the vector (x, y, z, w).

### `NkVec4T#4`

Creates (xyz.x, xyz.y, xyz.z, w): a 3D vector plus `w`. Write `NkVec4f(p, 1.0f)` for a point and `NkVec4f(d, 0.0f)`
for a direction.

### `NkVec4T#5`

Creates (x, yzw.x, yzw.y, yzw.z).

### `NkVec4T#6`

Reads the first four values of an array. The array must hold at least four values.

### `NkVec4T#7`

Copies a vector of the same type.

### `NkVec4T#8`

Creates a vector from a vector of another type. Each component is converted: a `float32` turned into an `int32` loses
its fractional part.

### `operator=#1`

Copies a vector of the same type.

### `operator=#2`

Copies a vector of another type, converting each component.

### `operator T *`

Gives the address of `data`: you can pass the vector to a function that expects an array of four `T`, for example to
send a color to a shader.

### `operator const T *`

Same as the previous conversion, read only.

### `operator NkVec4T<U>`

Converts the vector to another component type, without writing the conversion.

### `operator const NkVec4T<U>`

Same as the previous conversion, on a constant vector.

### `operator[]#1`

Access to a component by index: 0 for `x`, 1 for `y`, 2 for `z`, 3 for `w`. A larger index returns `w`, with no
error. Do not rely on this behavior.

### `operator[]#2`

Same as the previous access, read only.

### `operator-#1`

The opposite vector: all four components change sign, `w` included.

### `operator+#1`

Adds component by component, `w` included: two points (w = 1) give w = 2.

### `operator-#2`

Subtracts component by component. A point minus a point (w = 1 each) gives a direction (w = 0).

### `operator*#1`

Multiplies component by component: use it to tint a color with another.

### `operator/#1`

Divides component by component. A zero component in the divisor gives infinity with floating point values.

### `operator*#2`

Multiplies all four components by a number, `w` included. `2.0f * v` works too.

### `operator/#2`

Divides all four components by a number (one division, then four multiplications). To go from a homogeneous point
back to a 3D point, divide by `w` then read `xyz()`.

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

### `Dot`

The dot product over the four components, `w` included. For the angle between two 3D directions, take `xyz()` of
each instead.

### `LenSq`

The squared length, over the four components.

### `Len`

The length, over the four components. It is 0 when the squared length is below 1e-12.

### `Normalize`

Changes the vector so its length, `w` included, is 1. A vector shorter than 1e-6 stays as it is. To normalize a 3D
direction, go through `xyz()`.

### `Normalized`

Returns a normalized copy and leaves the vector unchanged.

### `Zero`

The vector (0, 0, 0, 0). Unlike the constructor with no argument, `w` is 0 here.

### `ToString`

The text of the vector, as `(x, y, z, w)`, for a log or a message.

### `xyz`

With no argument, returns (x, y, z) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to x, y and z, in this order; `w` does not change.

### `xzy`

With no argument, returns (x, z, y) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to x, z and y, in this order; `w` does not change.

### `xyw`

With no argument, returns (x, y, w) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to x, y and w, in this order; `z` does not change.

### `xwy`

With no argument, returns (x, w, y) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to x, w and y, in this order; `z` does not change.

### `xzw`

With no argument, returns (x, z, w) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to x, z and w, in this order; `y` does not change.

### `xwz`

With no argument, returns (x, w, z) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to x, w and z, in this order; `y` does not change.

### `yxz`

With no argument, returns (y, x, z) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to y, x and z, in this order; `w` does not change.

### `yzx`

With no argument, returns (y, z, x) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to y, z and x, in this order; `w` does not change.

### `yxw`

With no argument, returns (y, x, w) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to y, x and w, in this order; `z` does not change.

### `ywx`

With no argument, returns (y, w, x) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to y, w and x, in this order; `z` does not change.

### `yzw`

With no argument, returns (y, z, w) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to y, z and w, in this order; `x` does not change.

### `ywz`

With no argument, returns (y, w, z) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to y, w and z, in this order; `x` does not change.

### `zxy`

With no argument, returns (z, x, y) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to z, x and y, in this order; `w` does not change.

### `zyx`

With no argument, returns (z, y, x) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to z, y and x, in this order; `w` does not change.

### `zxw`

With no argument, returns (z, x, w) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to z, x and w, in this order; `y` does not change.

### `zwx`

With no argument, returns (z, w, x) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to z, w and x, in this order; `y` does not change.

### `zyw`

With no argument, returns (z, y, w) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to z, y and w, in this order; `x` does not change.

### `zwy`

With no argument, returns (z, w, y) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to z, w and y, in this order; `x` does not change.

### `wxy`

With no argument, returns (w, x, y) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to w, x and y, in this order; `z` does not change.

### `wyx`

With no argument, returns (w, y, x) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to w, y and x, in this order; `z` does not change.

### `wxz`

With no argument, returns (w, x, z) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to w, x and z, in this order; `y` does not change.

### `wzx`

With no argument, returns (w, z, x) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to w, z and x, in this order; `y` does not change.

### `wyz`

With no argument, returns (w, y, z) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to w, y and z, in this order; `x` does not change.

### `wzy`

With no argument, returns (w, z, y) in an [[NkVec3T]]. With an [[NkVec3T]] or three numbers, writes them to w, z and y, in this order; `x` does not change.
