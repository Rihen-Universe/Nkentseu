---
classe: NkRectT
---
# NkRectT

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

An axis aligned rectangle in 2D: a screen area, a grid cell, a simple collision box.

## Description

`NkRectT<T>` holds the top left corner (`x`, `y`) and the size (`width`, `height`); y grows downward, as on a
screen. Use a short name: `NkRect2f` (or `NkFloatRect`) for `float32` values, `NkRect2i` (or `NkIntRect`) for
`int32`, `NkRect2d`, `NkRect2u`. It is the rectangle used by NKCanvas and the interface.

## Members

### `union`

Position and size, under several names: `x` or `left`, `y` or `top`, `width` or `w`, `height` or `h`; and the
two vectors `position` and `size` (as [[NkVec2T]]).

### `NkRectT#1`

Creates the null rectangle: position (0, 0), size (0, 0).

### `NkRectT#2`

Creates the rectangle from its top left corner (x, y), its width and its height.

### `NkRectT#3`

Creates the rectangle from its position and its size.

### `NkRectT#4`

Copies a rectangle of the same type.

### `NkRectT#5`

Creates the rectangle from a position and a size of another type, converted.

### `NkRectT#6`

Creates the rectangle from a rectangle of another type, for example an `NkRect2i` from an `NkRect2f`. Numbers
are converted: a float turned into an integer loses its fractional part.

### `operator=`

Copies a rectangle.

### `GetCenter`

The center of the rectangle. With integers, half the size is rounded toward zero.

### `GetCenterX`

The x of the center.

### `GetCenterY`

The y of the center.

### `Contains#1`

Tells whether the point (x, y) is in the rectangle. The left and top edges are inside, the right and bottom
edges outside: two rectangles side by side never share a point.

### `Contains#2`

Same as the previous one, with a point in an [[NkVec2T]] of any type.

### `ToString`

The text of the rectangle, as `NkRectT[pos(x, y); size(w, h)]`.
