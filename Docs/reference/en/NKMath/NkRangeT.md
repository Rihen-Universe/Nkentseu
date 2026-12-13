---
classe: NkRangeT
---
# NkRangeT

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A range of values between a lower and an upper bound: a duration, a random range, a zone on an axis.

## Description

`NkRangeT<T>` holds two bounds, always in order: the lower one, then the upper one. Use a short name: `NkRange` (or
`NkRangeFloat`) for `float32` values, `NkRangeDouble`, `NkRangeInt` and `NkRangeUInt`.

Use it to test whether a value is inside (`Contains`), to bring it inside (`Clamp`), to combine two ranges
(`Intersect`, `Union`) and to draw a random number inside with [[NkRandom]].

## Members

### `NkRangeT#1`

Creates the range [0, 0].

### `NkRangeT#2`

Creates the range between two bounds, in any order: `NkRange(5.0f, 2.0f)` gives [2, 5].

### `NkRangeT#3`

Copies a range.

### `operator=`

Copies a range.

### `GetMin`

The lower bound.

### `GetMax`

The upper bound.

### `SetMin`

Changes the lower bound. If it goes above the upper bound, both bounds swap.

### `SetMax`

Changes the upper bound. If it goes below the lower bound, both bounds swap.

### `Length`

The length: max - min.

### `Len`

The same computation as `Length`.

### `Center`

The middle: (min + max) / 2. With integers, the division rounds toward zero.

### `IsEmpty`

Tells whether the range has a zero length (min equals max). It still holds one value.

### `Contains#1`

Tells whether the value is in the range, bounds included.

### `Contains#2`

Tells whether the other range fits entirely in this one.

### `Overlaps`

Tells whether both ranges touch or overlap (one shared point is enough).

### `Clamp`

Brings the value into the range: below min, returns min; above max, returns max.

### `Shift`

Moves the whole range: adds `delta` to both bounds.

### `Expand`

Grows the range by `margin` on each side. A negative margin shrinks it; larger than half the length, it flips
the bounds.

### `Intersect`

The part shared by both ranges. If they do not overlap, the result is the gap between them (the bounds are put
back in order): check `Overlaps` first.

### `Union`

The smallest range that holds both, gap included if they do not touch.

### `Hull`

The same computation as `Union`.

### `Split`

Cuts the range in two at `cutPoint`: [min, cutPoint] and [cutPoint, max]. If `cutPoint` is outside, both outputs
get a copy of the range.

### `operator==`

Tells whether both bounds are exactly equal (no tolerance, even for floats).

### `operator!=`

The opposite of `operator==`.

### `ToString`

The text of the range, as `[min, max]`.
