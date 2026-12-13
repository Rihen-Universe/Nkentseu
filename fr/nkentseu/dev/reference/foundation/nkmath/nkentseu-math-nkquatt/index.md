# nkentseu::math::NkQuatT

Une rotation en 3D, gardée sous forme de quaternion : quatre nombres, sans blocage de cardan, faciles à combiner et à
interpoler.

`#include "NKMath/NkQuat.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkQuatT

```cpp
NkQuatT() noexcept
```



### NkQuatT

```cpp
explicit NkQuatT(T value, bool identity = true) noexcept
```



### NkQuatT

```cpp
NkQuatT(T componentX, T componentY, T componentZ, T componentW) noexcept
```



### NkQuatT

```cpp
NkQuatT(const NkAngle &rotationAngle, const NkVec3T<T> &rotationAxis) noexcept
```



### NkQuatT

```cpp
NkQuatT(const NkEulerAngle &eulerAngles) noexcept
```



### NkQuatT

```cpp
NkQuatT(const NkVec3T<T> &vectorPart, T scalarPart) noexcept
```



### NkQuatT

```cpp
explicit NkQuatT(const NkMat4T<T> &rotationMatrix) noexcept
```



### NkQuatT

```cpp
explicit NkQuatT(const NkVec4T<T> &components) noexcept
```



### NkQuatT

```cpp
NkQuatT(const NkVec3T<T> &sourceVector, const NkVec3T<T> &targetVector) noexcept
```



### NkQuatT

```cpp
NkQuatT(const NkQuatT &) noexcept = default
```



### NkQuatT

```cpp
NkQuatT(NkQuatT &&) noexcept = default
```



### operator=

```cpp
NkQuatT &operator=(const NkQuatT &) noexcept = default
```



### operator=

```cpp
NkQuatT &operator=(NkQuatT &&) noexcept = default
```



### operator type-parameter-0-0 *

```cpp
operator T *() noexcept
```



### operator const type-parameter-0-0 *

```cpp
operator const T *() const noexcept
```



### operator[]

```cpp
T &operator[](size_t index) noexcept
```



### operator[]

```cpp
const T &operator[](size_t index) const noexcept
```



### operator+

```cpp
NkQuatT operator+(const NkQuatT &other) const noexcept
```



### operator-

```cpp
NkQuatT operator-(const NkQuatT &other) const noexcept
```



### operator*

```cpp
NkQuatT operator*(const NkQuatT &other) const noexcept
```



### operator*

```cpp
NkQuatT operator*(T scalar) const noexcept
```



### operator/

```cpp
NkQuatT operator/(T scalar) const noexcept
```



### operator+=

```cpp
NkQuatT &operator+=(const NkQuatT &other) noexcept
```



### operator-=

```cpp
NkQuatT &operator-=(const NkQuatT &other) noexcept
```



### operator*=

```cpp
NkQuatT &operator*=(const NkQuatT &other) noexcept
```



### operator*=

```cpp
NkQuatT &operator*=(T scalar) noexcept
```



### operator*

```cpp
NkVec3T<T> operator*(const NkVec3T<T> &vector) const noexcept
```



### operator nkentseu::math::NkMat4T<type-parameter-0-0>

```cpp
explicit operator NkMat4T<T>() const noexcept
```



### ToMat4

```cpp
NkMat4T<T> ToMat4() const noexcept
```



### operator NkEulerAngle

```cpp
explicit operator NkEulerAngle() const noexcept
```



### Dot

```cpp
T Dot(const NkQuatT &other) const noexcept
```



### LenSq

```cpp
T LenSq() const noexcept
```



### Len

```cpp
T Len() const noexcept
```



### IsNormalized

```cpp
bool IsNormalized() const noexcept
```



### GimbalPole

```cpp
int GimbalPole() const noexcept
```



### Angle

```cpp
NkAngle Angle() const noexcept
```



### Axis

```cpp
NkVec3T<T> Axis() const noexcept
```



### Normalize

```cpp
void Normalize() noexcept
```



### Normalized

```cpp
NkQuatT Normalized() const noexcept
```



### Conjugate

```cpp
NkQuatT Conjugate() const noexcept
```



### Inverse

```cpp
NkQuatT Inverse() const noexcept
```



### Mix

```cpp
NkQuatT Mix(const NkQuatT &target, T interpolationFactor) const noexcept
```



### Lerp

```cpp
NkQuatT Lerp(const NkQuatT &target, T interpolationFactor) const noexcept
```



### NLerp

```cpp
NkQuatT NLerp(const NkQuatT &target, T interpolationFactor) const noexcept
```



### SLerp

```cpp
NkQuatT SLerp(const NkQuatT &target, T interpolationFactor) const noexcept
```



### Forward

```cpp
NkVec3T<T> Forward() const noexcept
```



### Back

```cpp
NkVec3T<T> Back() const noexcept
```



### Up

```cpp
NkVec3T<T> Up() const noexcept
```



### Down

```cpp
NkVec3T<T> Down() const noexcept
```



### Right

```cpp
NkVec3T<T> Right() const noexcept
```



### Left

```cpp
NkVec3T<T> Left() const noexcept
```



### Identity

```cpp
static NkQuatT Identity() noexcept
```



### RotateX

```cpp
static NkQuatT RotateX(const NkAngle &pitchAngle) noexcept
```



### RotateY

```cpp
static NkQuatT RotateY(const NkAngle &yawAngle) noexcept
```



### RotateZ

```cpp
static NkQuatT RotateZ(const NkAngle &rollAngle) noexcept
```



### LookAt

```cpp
static NkQuatT LookAt(const NkVec3T<T> &lookDirection, const NkVec3T<T> &referenceUp) noexcept
```



### LookAt

```cpp
static NkQuatT LookAt(const NkVec3T<T> &eyePosition, const NkVec3T<T> &targetPosition, const NkVec3T<T> &referenceUp) noexcept
```



### Reflection

```cpp
static NkQuatT Reflection(const NkVec3T<T> &planeNormal) noexcept
```



### ToString

```cpp
NkString ToString() const
```



## Descriptions des types membres

### nkentseu::math::NkQuatT::

```cpp
union
```


