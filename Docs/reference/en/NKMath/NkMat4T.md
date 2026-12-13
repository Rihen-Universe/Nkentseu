---
classe: NkMat4T
---
# NkMat4T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A 4 x 4 matrix, stored column by column: the full transform of an object in 3D (translation, rotation, scale), a
camera view or a projection.

## Description

`NkMat4T<T>` holds 16 numbers, stored column by column in memory, as OpenGL and Vulkan shaders expect them. Use a
short name: `NkMat4f` (or `NkMat4`) for `float32` values, `NkMat4d` for `float64`.

The four columns have a meaning: `right` (the local x axis), `up` (the y axis), `forward` (the z axis) and
`position` (the translation). Elements are named `m` followed by the column then the row: `m30` is the x
translation. `M[c][r]` is the element at column `c` and row `r`.

The matrix applies to a column vector: `M * v`. In `A * B`, `B` applies first, then `A`. An object transform is
therefore written `Translation(p) * rotation * Scale(s)`: scale first, then rotation, then translation. `TRS` does it
for you.

Watch the constructor with no argument: it returns the ZERO matrix, not the identity (unlike [[NkMat3T]]). Write
`NkMat4f::Identity()` or `NkMat4f(1.0f)`.

## Members

### `union`

The 16 numbers, in five forms: the array `data[16]`, the array `mat[4][4]` (column then row), the named elements
`m00` to `m33`, the axes `right`, `up`, `forward`, `position` and the columns `col[4]` (as [[NkVec4T]]).

### `NkMat4T#1`

Creates the ZERO matrix: all 16 numbers are 0. For the identity, use `Identity()`.

### `NkMat4T#2`

With `identity` set to `true` (the default), creates a diagonal matrix: the value on the diagonal, 0 elsewhere.
`NkMat4f(1.0f)` is the identity. With `false`, puts the value in all 16 numbers.

### `Zero`

The zero matrix: all 16 numbers are 0.

### `NkMat4T#3`

Creates the matrix from its four columns.

### `NkMat4T#4`

Creates a rotation matrix from its three axes: `right`, `up` and `forward` become columns 0, 1 and 2, with no
translation. The axes are neither normalized nor checked.

### `NkMat4T#5`

Same as the previous one, with a translation in column 3.

### `NkMat4T#6`

Creates the matrix from its 16 elements, written ROW BY ROW, as you read it on paper: the first four numbers are
row 0. Watch out: the 9 number constructor of [[NkMat3T]] takes them column by column.

### `NkMat4T#7`

Reads 16 numbers stored column by column, for example a matrix read from a glTF file.

### `NkMat4T#8`

Copies a matrix.

### `operator=`

Copies a matrix.

### `operator[]#1`

Returns the address of column `c`: `M[c][r]` is the element at column `c` and row `r`. The index is not checked.

### `operator[]#2`

Same as the previous access, read only.

### `operator T *`

Gives the address of `data`, stored column by column: ready for an OpenGL or Vulkan shader.

### `operator const T *`

Same as the previous conversion, read only.

### `operator==`

Tells whether both matrices are equal, element by element, within 1e-12: almost an exact equality.

### `operator!=`

The opposite of `operator==`.

### `operator+`

Adds the elements one by one.

### `operator-`

Subtracts the elements one by one.

### `operator*#1`

The product of two matrices. In `A * B`, `B` applies first, then `A`.

### `operator*#2`

Multiplies each element by a number. `2.0f * M` works too.

### `operator+=`

Adds a matrix to this one, element by element.

### `operator-=`

Subtracts a matrix from this one, element by element.

### `operator*=#1`

`M *= B` gives `M * B`: `B` applies before the old value of `M`.

### `operator*=#2`

Multiplies each element by a number.

### `operator*#3`

Applies the matrix to a 4D column vector: `M * v`. With `w = 1`, the vector is a point and the translation applies;
with `w = 0`, it is a direction and it does not.

### `operator*#4`

Applies the matrix to a 3D point (with an implied `w = 1`): the translation applies. There is no division by `w`:
for a point that went through a projection, use `TransformPoint`.

### `Identity`

The identity matrix: it changes nothing.

### `Transpose`

The transpose: rows become columns. For a pure rotation, it is also its inverse.

### `Cofactor`

The cofactor of element (row, column): the determinant of the 3 x 3 matrix left after removing that row and that
column, with its sign. It serves `Determinant` and `Inverse`.

### `Determinant`

The determinant: the factor by which the matrix multiplies volumes. Negative, the matrix flips space like a mirror;
zero, it has no inverse.

### `Inverse`

The inverse matrix, which undoes this one: for example, the view matrix of a camera is the inverse of its transform.
Watch out: if the matrix has no inverse (zero determinant, judged at the scale of the matrix), the function returns
the identity, silently.

### `DecomposeTRS`

Splits the matrix into translation, rotation (a matrix, which `NkQuatT(rotation)` turns into a quaternion) and scale.
Use it to interpolate two transforms: interpolate each part, not the 16 numbers. The matrix must not contain shear or
projection.

### `OrthoNormalize`

Straightens the three axes so they are perpendicular with a length of 1: `right` keeps its direction, `up` is
straightened against `right`, then `forward` against both. The scale is lost; the translation does not change.

### `OrthoNormalizeScaled#1`

Same as `OrthoNormalize`, but each axis keeps its length, so the scale is kept. Changes the matrix.

### `OrthoNormalized`

Returns a copy straightened by `OrthoNormalize` and leaves the matrix unchanged.

### `OrthoNormalizeScaled#2`

On a constant matrix, returns a copy straightened by `OrthoNormalizeScaled`. On a matrix that is not constant, the
other version is called, and it changes the matrix.

### `TransformPoint`

Transforms a 3D point, translation included, then divides by `w`: the right choice after a projection. If `w` is 0
or 1, there is no division.

### `TransformVector`

Transforms a 3D direction: rotation and scale, without translation.

### `TransformNormal`

Transforms a surface normal and returns it with a length of 1. The computation goes through the inverse transpose,
so the normal stays perpendicular to the surface even with a different scale on each axis.

### `Extract`

Splits the matrix into position, Euler angles and scale. The rotation goes through a quaternion; the same caveats as
for converting a quaternion to angles apply: several triplets give the same rotation.

### `Translation`

A pure translation matrix: the identity with `position` in column 3.

### `Translate`

The same computation as `Translation`.

### `Scaling`

A pure scale matrix: the three factors on the diagonal.

### `Scale`

The same computation as `Scaling`.

### `TRS`

The full transform of an object: `Translation(translation) * rotation.ToMat4() * Scale(scale)`. Scale applies first,
then rotation (often an [[NkQuatT]]), then translation. It is the inverse of `DecomposeTRS`.

### `Rotation#1`

A rotation by an angle around an axis, normalized for you. With a positive angle, the rotation goes
counterclockwise when the axis points toward you.

### `RotationX`

A rotation around the x axis (pitch).

### `RotationY`

A rotation around the y axis (yaw).

### `RotationZ`

A rotation around the z axis (roll).

### `Rotation#2`

The rotation that matches Euler angles: `RotationZ(roll) * RotationY(yaw) * RotationX(pitch)`, so pitch first, then
yaw, then roll. Watch out: the [[NkQuatT]] constructor from Euler angles follows another order (yaw, pitch, roll).

### `Perspective`

A perspective projection: the vertical field of view, the width to height ratio, the near and far planes. The camera
looks toward -z. By default, depth goes from -1 to 1 (OpenGL); with `depthZeroToOne` set to `true`, from 0 to 1
(Vulkan, DirectX).

### `Orthogonal#1`

A projection without perspective, centered on the camera axis: `width` and `height` are the size of the visible
area. Same depth rule as `Perspective`.

### `Orthogonal#2`

A projection without perspective, given by its corners: `bottomLeft` and `topRight`. Handy for a 2D interface, for
example from (0, 0) to (width, height) of the window.

### `LookAt`

The VIEW matrix of a camera placed at `eyePosition` that looks at `targetCenter`, with `worldUp` as up (OpenGL
convention: in view space, the camera looks toward -z). It transforms the world into the camera. To turn an object
toward a target, use `NkQuatT::LookAt` instead. `worldUp` must not lie on the same line as the view direction.

### `Reflection`

A true mirror, through the plane that goes through the origin with normal `planeNormal` (normalized for you). Its
determinant is -1: the vertex order of a triangle flips.

### `ToRowMajor`

Copies the 16 numbers into `output`, stored row by row: for DirectX and HLSL, which expect them in this order.

### `AsRowMajor`

The transpose of the matrix: sent as is, it reaches the GPU row by row. Do not use it for computations.

### `ToString`

The text of the matrix, row by row, with four decimals, for a log or a message.
