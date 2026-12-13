---
classe: NkMat2T
---
# NkMat2T

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A 2 x 2 matrix, stored column by column: a rotation, a scale or a shear in 2D.

## Description

`NkMat2T<T>` holds 4 numbers, stored column by column in memory. Use a short name: `NkMat2f` (or
`NkMat2`) for `float32` values, `NkMat2d` for `float64`.

Elements are named `m` followed by the column then the row: `m01` is row 1 of column 0. `M[c]` returns column
`c`, so `M[c][r]` is the element at column `c` and row `r`.

The matrix applies to a column vector: `M * v`. In `A * B`, `B` applies first, then `A`.

## Members

### `union`

The 4 numbers, in three forms: the array `data[4]`, the named elements (m00, m01, m10, m11) and the columns `col[2]`
(as [[NkVec2T]]).

### `NkMat2T#1`

Creates the identity matrix: 1 on the diagonal, 0 elsewhere.

### `NkMat2T#2`

Creates a diagonal matrix: the value on the diagonal, 0 elsewhere. `NkMat2f(2.0f)` scales everything by 2.

### `NkMat2T#3`

Creates the matrix from its 2 columns.

### `NkMat2T#4`

Creates the matrix from its 4 elements, given column by column: m00, m01, m10, m11.

### `NkMat2T#5`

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

### `operator+`

Adds the elements one by one.

### `operator-`

Subtracts the elements one by one.

### `operator*#1`

The product of two matrices. In `A * B`, `B` applies first, then `A`.

### `operator*#2`

Multiplies each element by a number. `2.0f * M` works too.

### `operator*#3`

Applies the matrix to a column vector: `M * v`.

### `operator+=`

Adds a matrix to this one, element by element.

### `operator-=`

Subtracts a matrix from this one, element by element.

### `operator*=#1`

`M *= B` gives `M * B`: `B` applies before the old value of `M`.

### `operator*=#2`

Multiplies each element by a number.

### `operator==`

Tells whether both matrices are equal, element by element, within 1e-12: almost an exact equality.

### `operator!=`

The opposite of `operator==`.

### `Identity`

The identity matrix.

### `Transpose`

The transpose: rows become columns.

### `Determinant`

The determinant: the factor by which the matrix multiplies areas. If it is zero, the matrix has no inverse.

### `Inverse`

The inverse matrix, which undoes this one. Watch out: if the matrix has no inverse (zero determinant, judged at
the scale of the matrix), the function returns the identity, silently. Check `Determinant()` first if this case
matters to you.

### `Trace`

The trace: the sum of the diagonal elements.

### `ToRowMajor`

Copies the 4 numbers into `output`, stored row by row: for DirectX and HLSL, which expect them in this order.

### `ToString`

The text of the matrix, row by row, for a log or a message.
