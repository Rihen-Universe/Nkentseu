---
classe: NkRandom
---
# NkRandom

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

The random number generator shared by the whole program: integers, floats, vectors, colors.

## Description

`NkRandom` is a single generator, shared by the whole program: `NkRandom::Instance()`, or shorter `NkRand`. It
draws random integers, floats, vectors, matrices and colors. Its seed comes from the clock at startup: each run gives
another sequence.

It relies on `rand()` from the C library. Three things to know:

- drawn integers go from 0 to `RAND_MAX`, which is only 32,767 on Windows: `NextUInt32()` never goes above it;
- the state is global: two parts of the program that draw numbers disturb each other;
- you cannot replay an exact sequence.

For a level, a scene or a test that must replay exactly, use [[NkLcg32]]: one generator per object, with its own
seed. Neither of them is fit for cryptography.

## Members

### `Instance`

The program's single generator. `NkRand` is a shortcut to it.

### `NkRandom#1`

Copying is forbidden: there is only one generator.

### `operator=`

Assignment is forbidden: there is only one generator.

### `NextUInt8#1`

An integer from 0 to 255.

### `NextUInt8#2`

An integer from 0 to `maximum` excluded. With 0, returns 0.

### `NextUInt8#3`

An integer from `minimum` to `maximum` excluded (the order of both bounds does not matter).

### `NextUInt8#4`

An integer in the range, upper bound excluded. The drawn gap never exceeds 255.

### `NextUInt32#1`

An integer from 0 to `RAND_MAX` (32,767 on Windows), not over the full 32 bits.

### `NextUInt32#2`

An integer from 0 to `maximum` excluded. With 0, returns 0. Above `RAND_MAX`, large values never come out.

### `NextUInt32#3`

An integer from `minimum` to `maximum` excluded (the order of both bounds does not matter).

### `NextUInt32#4`

An integer in the range, upper bound excluded.

### `NextInt32#1`

A signed integer, from `MinInt()` to `MaxInt()` (about -16,383 to 16,384 on Windows).

### `NextInt32#2`

A signed integer strictly between `-limit` and `limit` (the remainder of the division by `limit`). With 0,
returns 0.

### `NextInt32#3`

An integer from `minimum` to `maximum` excluded (the order of both bounds does not matter).

### `NextInt32#4`

An integer in the range, upper bound excluded.

### `NextFloat32#1`

A float from 0 to 1. The code divides `rand()` by `RAND_MAX`: 1 itself can come out.

### `NextFloat32#2`

A float from 0 to `limit`, `limit` included.

### `NextFloat32#3`

A float from `minimum` to `maximum`, bounds included (the order of both bounds does not matter).

### `NextFloat32#4`

A float in the range, bounds included.

### `MaxUInt`

The largest value `NextUInt32()` can return: `RAND_MAX`.

### `MaxInt`

The largest value `NextInt32()` can return.

### `MinInt`

The smallest value `NextInt32()` can return.

### `NextInRange`

A value in an [[NkRangeT]] of any type: min + random * length, bounds included.

### `NextVec2`

An [[NkVec2T]] whose components go from 0 to 1.

### `NextVec3`

An [[NkVec3T]] whose components go from 0 to 1. For a random direction, this is not uniform on the sphere: all
components are positive.

### `NextVec4`

An [[NkVec4T]] whose components go from 0 to 1.

### `NextMat2`

An [[NkMat2T]] whose elements go from 0 to 1.

### `NextMat3`

An [[NkMat3T]] whose elements go from 0 to 1. This is not a rotation.

### `NextMat4`

An [[NkMat4T]] whose elements go from 0 to 1. It is not a useful transform as is.

### `NextColor`

A random color, opaque (alpha at 255).

### `NextColorA`

A random color, transparency included.

### `NextHSV`

A color as hue, saturation and value, each from 0 to 1. For bright colors, fix saturation and value and draw
only the hue.
