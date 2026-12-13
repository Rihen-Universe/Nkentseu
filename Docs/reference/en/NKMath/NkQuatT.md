---
classe: NkQuatT
---
# NkQuatT

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A 3D rotation, stored as a quaternion: four numbers, with no gimbal lock, easy to combine and to interpolate.

## Description

`NkQuatT<T>` stands for a rotation. Use a short name: `NkQuatf` (or `NkQuat`) for `float32` values, `NkQuatd` for
`float64`.

You almost never read its four numbers. You create a rotation (`RotateY`, an angle and an axis, `LookAt`), combine it
with another (`a * b`), apply it to a vector (`q * v`) and interpolate it (`SLerp`).

Order matters: in `a * b`, `b` applies first, then `a`. So `(a * b) * v` equals `a * (b * v)`, as with matrices.

A rotation is kept with a length of 1. After many products, rounding moves it away: call `Normalize` from time to
time. `Inverse` assumes a length of 1.

Directions follow the engine frame: forward is +z, up is +y, and the right of an object that looks toward +z with +y
up is -x (see `Right`). For Euler angles, see [[NkEulerAngle]]; for the matrix, [[NkMat4T]].

## Members

### `union`

The four numbers, in four forms: `x, y, z, w`; `vector` (the x, y, z part, an [[NkVec3T]]) and `scalar` (w); `quat`
(an [[NkVec4T]]); the array `data[4]`. For a rotation of angle a around a unit axis n, `w` is cos(a / 2) and `vector`
is n * sin(a / 2).

### `NkQuatT#1`

Creates the null rotation (the identity): (0, 0, 0, 1).

### `NkQuatT#2`

With `identity` set to `true` (the default), creates (0, 0, 0, value). With `false`, puts the value in all four
numbers. Rarely useful: prefer `Identity()`.

### `NkQuatT#3`

Creates the quaternion (x, y, z, w) as is, without normalizing it.

### `NkQuatT#4`

The rotation by an angle around an axis. The axis is normalized for you; a zero axis gives the identity. Example:
`NkQuatf(NkAngle::FromDeg(90.0f), NkVec3f(0.0f, 1.0f, 0.0f))` turns a quarter turn around y.

### `NkQuatT#5`

The rotation that matches Euler angles: yaw (around y), then pitch (around x), then roll (around z).

### `NkQuatT#6`

Creates the quaternion from its vector part (x, y, z) and its number part (w), without normalizing it.

### `NkQuatT#7`

The rotation held in a 4 x 4 matrix. The translation is ignored and the scale removed (the matrix axes are
normalized first).

### `NkQuatT#8`

Creates the quaternion from an [[NkVec4T]] (x, y, z, w), without normalizing it.

### `NkQuatT#9`

The smallest rotation that brings the direction `sourceVector` onto the direction `targetVector`. Both vectors do not
need to be unit vectors. Two opposite directions give a half turn around a perpendicular axis.

### `NkQuatT#10`

Copies a rotation.

### `NkQuatT#11`

Moves a rotation (same effect as a copy).

### `operator=#1`

Copies a rotation.

### `operator=#2`

Moves a rotation (same effect as a copy).

### `operator T *`

Gives the address of `data`, in the order x, y, z, w.

### `operator const T *`

Same as the previous conversion, read only.

### `operator[]#1`

Access to a number by index: 0 for x, 1 for y, 2 for z, 3 for w. Only the last two bits of the index count: `q[4]`
returns x, with no error.

### `operator[]#2`

Same as the previous access, read only.

### `operator+`

Adds the four numbers one by one. The result is usually not a rotation: it mostly serves blends, followed by
`Normalize`.

### `operator-`

Subtracts the four numbers one by one. Same remark as `operator+`.

### `operator*#1`

Combines two rotations (the Hamilton product). In `a * b`, `b` applies first, then `a`. To turn first with `roll`,
then `pitch`, then `yaw`, write `yaw * pitch * roll`.

### `operator*#2`

Multiplies the four numbers by a number. The result no longer has a length of 1.

### `operator/`

Divides the four numbers by a number (one division, then four multiplications).

### `operator+=`

Adds a quaternion to this one, number by number.

### `operator-=`

Subtracts a quaternion from this one, number by number.

### `operator*=#1`

Combines: `q *= r` gives `q * r`, so `r` applies before the old value of `q`.

### `operator*=#2`

Multiplies the four numbers by a number.

### `operator*#3`

Turns a 3D vector: `q * v`. The quaternion must have a length of 1, otherwise the vector also changes length.
`v * q` gives the same result.

### `operator NkMat4T<T>`

The 4 x 4 matrix of the same rotation, with no translation. It is `explicit`: write `static_cast<NkMat4f>(q)`, or
simply `q.ToMat4()`. The quaternion must have a length of 1.

### `ToMat4`

The 4 x 4 matrix of the same rotation: the same computation as the conversion, easier to read.

### `operator NkEulerAngle`

The Euler angles of the rotation: pitch (around x), yaw (around y), roll (around z). Several angle triplets give the
same rotation, and near 90 degrees two angles merge (gimbal lock): a round trip angles, quaternion, angles does not
always give back the same numbers. If you need your angles, keep them.

### `Dot`

The dot product of the four numbers. Between two rotations of length 1, the closer it is to 1 (or to -1), the more
alike they are: `q` and `-q` are the same rotation.

### `LenSq`

The squared length (of the four numbers).

### `Len`

The length. It is 0 when its square is below 1e-12. A valid rotation has a length of 1.

### `IsNormalized`

Tells whether the length is 1. The tolerance is 2e-12 on the square, in `float32`: almost an exact equality. A
quaternion that was just normalized can answer `false` because of rounding.

### `GimbalPole`

Tells whether the rotation is near a gimbal lock for the conversion to Euler angles: 1 or -1 near a pole, 0
otherwise. The test looks at x * y + z * w, with a threshold of 0.499.

### `Angle`

The angle of the rotation, between 0 and 180 degrees: 2 * acos(|w|).

### `Axis`

The axis of the rotation, with a length of 1. For a nearly null rotation, the axis has no meaning and the function
returns (0, 1, 0).

### `Normalize`

Brings the length back to 1. A nearly zero quaternion (squared length below 1e-12) stays as it is.

### `Normalized`

Returns a copy with a length of 1 and leaves the quaternion unchanged.

### `Conjugate`

The conjugate: (-x, -y, -z, w). For a rotation of length 1, this is the inverse rotation.

### `Inverse`

The inverse rotation, which undoes this one: `q.Inverse() * q` is the identity. The code returns the conjugate: it
assumes a length of 1. Normalize first if you are not sure.

### `Mix`

The linear blend of the four numbers: (1 - t) * this quaternion + t * `target`. The result is not normalized and the
short path is not chosen for you.

### `Lerp`

The same computation as `Mix`.

### `NLerp`

`Mix` then normalization: fast, with a turning speed that is not quite constant. The short path is not chosen for
you: if `Dot(target)` is negative, pass `target * -1` to avoid the long way round.

### `SLerp`

Turns from this rotation to `target` at a constant angular speed: `t = 0` returns this one, `t = 1` returns
`target`. The shortest path is chosen for you, and two nearly equal rotations go through `NLerp`. The result is
normalized. This is the right choice to animate a camera or an object.

### `Forward`

The forward direction of the turned object: the rotation applied to (0, 0, 1).

### `Back`

The back direction of the turned object: the rotation applied to (0, 0, -1).

### `Up`

The up direction of the turned object: the rotation applied to (0, 1, 0).

### `Down`

The down direction of the turned object: the rotation applied to (0, -1, 0).

### `Right`

The right of the turned object: the rotation applied to (-1, 0, 0). A viewer who looks toward +z with +y up has
their right toward -x; this is also the camera's right. Watch out: `NkVec3T::Right()` returns (1, 0, 0), the x axis,
not this right.

### `Left`

The left of the turned object: the rotation applied to (1, 0, 0), the opposite of `Right`.

### `Identity`

The null rotation: (0, 0, 0, 1).

### `RotateX`

A rotation around the x axis (pitch).

### `RotateY`

A rotation around the y axis (yaw).

### `RotateZ`

A rotation around the z axis (roll).

### `LookAt#1`

The rotation that makes an object look in the direction `lookDirection` (its forward, +z, goes toward it), with its
up as close as possible to `referenceUp`. Both vectors are normalized for you; they must not lie on the same line.

### `LookAt#2`

Same as the previous one, with two points: the object at `eyePosition` looks at `targetPosition`.

### `Reflection`

The half turn around `planeNormal` (normalized for you): (n, 0). A quaternion can only do rotations, not a true
mirror. For the mirror image of a vector `v` in the plane with normal n, take `-(q * v)`, or simply `v.Reflect(n)`
from [[NkVec3T]].

### `ToString`

The text of the quaternion, as `[x, y, z; w]`, for a log or a message.
