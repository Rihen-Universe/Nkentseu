---
classe: NkEulerAngle
---
# NkEulerAngle

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

Three angles that describe an orientation in 3D: pitch, yaw and roll.

## Description

`NkEulerAngle` holds three [[NkAngle]] values: `pitch` (around the x axis, look up or down), `yaw` (around the y
axis, turn left or right) and `roll` (around the z axis, tilt the head). Each angle stays between -180 and 180
degrees.

Euler angles are easy to read and to set in an editor. To compute and interpolate rotations, switch to an
[[NkQuatT]]: `NkQuatf(angles)`. Watch the order: `NkQuatT(angles)` applies yaw, then pitch, then roll, while
`NkMat4T::Rotation(angles)` applies pitch, then yaw, then roll.

Near 90 degrees of pitch, two axes merge (gimbal lock): this is a limit of Euler angles, not a bug in your code.

## Members

### `pitch`

Pitch: the rotation around the x axis (look up or down).

### `yaw`

Yaw: the rotation around the y axis (turn left or right).

### `roll`

Roll: the rotation around the z axis (tilt to the side).

### `NkEulerAngle#1`

Creates three zero angles: no rotation.

### `NkEulerAngle#2`

Creates the angles in the order `pitch`, `yaw`, `roll`. Example:
`NkEulerAngle(NkAngle::FromDeg(30), NkAngle::FromDeg(45), NkAngle::FromDeg(0))`.

### `NkEulerAngle#3`

Copies the three angles.

### `operator=`

Copies the three angles.

### `operator==`

Tells whether the three angles are equal, each within the tolerance of [[NkAngle]]. Two different triplets can
still give the same rotation.

### `operator!=`

The opposite of `operator==`.

### `operator+`

Adds angle by angle; each result comes back between -180 and 180 degrees.

### `operator-`

Subtracts angle by angle; each result comes back between -180 and 180 degrees.

### `operator+=`

Adds angles to these, angle by angle.

### `operator-=`

Subtracts angles from these, angle by angle.

### `operator*`

Multiplies the three angles by a number. `2.0f * angles` works too.

### `operator*=`

Multiplies the three angles by a number.

### `operator++#1`

Adds 1 degree to each angle, then returns the result (`++a`).

### `operator--#1`

Subtracts 1 degree from each angle, then returns the result (`--a`).

### `operator++#2`

Adds 1 degree to each angle and returns the value from before (`a++`).

### `operator--#2`

Subtracts 1 degree from each angle and returns the value from before (`a--`).

### `ToString`

The text of the angles in degrees, as `euler(pitch, yaw, roll)`.
