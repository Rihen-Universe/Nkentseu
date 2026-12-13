---
classe: NkSegment
---
# NkSegment

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A 2D segment, between two points A and B.

## Description

`NkSegment` holds two `float32` points: A, the origin, and B, the end. It serves 2D collision tests (projection on an
axis) and measures (length). Two segments are equal (`==`) when their two points are, in the same order.

## Members

### `union`

Both ends, in three forms: `points[2]` (as `NkVector2f`), `x1, y1, x2, y2`, and the array `ptr[4]`.

### `NkSegment#1`

Creates the null segment: A and B at (0, 0).

### `NkSegment#2`

Creates the segment from `startPoint` (A) to `endPoint` (B).

### `NkSegment#3`

Creates the segment from A(startX, startY) to B(endX, endY).

### `NkSegment#4`

Copies a segment.

### `operator=`

Copies a segment.

### `Project`

The shadow of the segment on an axis: the range of the projections of A and B on `axisDirection` (normalized for
you). It serves the separating axis test: two shapes do not touch if their shadows on one axis do not overlap.

### `Length`

The length of the segment: the distance from A to B.

### `Len`

The same computation as `Length`.

### `Equivalent`

Tells whether both segments are equal, or have exactly the same length, even placed elsewhere. It is not a
position test.

### `ToString`

The text of the segment, as `NkSegment[A(x1, y1); B(x2, y2)]`.
