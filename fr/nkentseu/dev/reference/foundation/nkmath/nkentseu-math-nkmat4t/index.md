# nkentseu::math::NkMat4T

Une matrice 4 x 4, rangée colonne par colonne : la transformation complète d'un objet en 3D (déplacement, rotation,
échelle), une vue de caméra ou une projection.

`#include "NKMath/NkMat.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkMat4T

```cpp
NkMat4T() noexcept
```



### NkMat4T

```cpp
explicit NkMat4T(T value, bool identity = true) noexcept
```



### Zero

```cpp
static NkMat4T Zero()
```



### NkMat4T

```cpp
NkMat4T(const NkVec4T<T> &column0, const NkVec4T<T> &column1, const NkVec4T<T> &column2, const NkVec4T<T> &column3) noexcept
```



### NkMat4T

```cpp
NkMat4T(const NkVec3T<T> &rightAxis, const NkVec3T<T> &upAxis, const NkVec3T<T> &forwardAxis) noexcept
```



### NkMat4T

```cpp
NkMat4T(const NkVec3T<T> &rightAxis, const NkVec3T<T> &upAxis, const NkVec3T<T> &forwardAxis, const NkVec3T<T> &translation) noexcept
```



### NkMat4T

```cpp
NkMat4T(T e00, T e10, T e20, T e30, T e01, T e11, T e21, T e31, T e02, T e12, T e22, T e32, T e03, T e13, T e23, T e33) noexcept
```



### NkMat4T

```cpp
explicit NkMat4T(const T *values) noexcept
```



### NkMat4T

```cpp
NkMat4T(const NkMat4T &) noexcept = default
```



### operator=

```cpp
NkMat4T &operator=(const NkMat4T &) noexcept = default
```



### operator[]

```cpp
T *operator[](int columnIndex) noexcept
```



### operator[]

```cpp
const T *operator[](int columnIndex) const noexcept
```



### operator type-parameter-0-0 *

```cpp
operator T *() noexcept
```



### operator const type-parameter-0-0 *

```cpp
operator const T *() const noexcept
```



### operator==

```cpp
bool operator==(const NkMat4T &other) const noexcept
```



### operator!=

```cpp
bool operator!=(const NkMat4T &other) const noexcept
```



### operator+

```cpp
NkMat4T operator+(const NkMat4T &other) const noexcept
```



### operator-

```cpp
NkMat4T operator-(const NkMat4T &other) const noexcept
```



### operator*

```cpp
NkMat4T operator*(const NkMat4T &other) const noexcept
```



### operator*

```cpp
NkMat4T operator*(T scalar) const noexcept
```



### operator+=

```cpp
NkMat4T &operator+=(const NkMat4T &other) noexcept
```



### operator-=

```cpp
NkMat4T &operator-=(const NkMat4T &other) noexcept
```



### operator*=

```cpp
NkMat4T &operator*=(const NkMat4T &other) noexcept
```



### operator*=

```cpp
NkMat4T &operator*=(T scalar) noexcept
```



### operator*

```cpp
NkVec4T<T> operator*(const NkVec4T<T> &vector) const noexcept
```



### operator*

```cpp
NkVec3T<T> operator*(const NkVec3T<T> &vector) const noexcept
```



### Identity

```cpp
static NkMat4T Identity() noexcept
```



### Transpose

```cpp
NkMat4T Transpose() const noexcept
```



### Cofactor

```cpp
T Cofactor(int row, int col) const noexcept
```



### Determinant

```cpp
T Determinant() const noexcept
```



### Inverse

```cpp
NkMat4T Inverse() const noexcept
```



### DecomposeTRS

```cpp
void DecomposeTRS(NkVec3T<T> &outTranslation, NkMat4T<T> &outRotation, NkVec3T<T> &outScale) const noexcept
```



### OrthoNormalize

```cpp
void OrthoNormalize() noexcept
```



### OrthoNormalizeScaled

```cpp
void OrthoNormalizeScaled() noexcept
```



### OrthoNormalized

```cpp
NkMat4T OrthoNormalized() const noexcept
```



### OrthoNormalizeScaled

```cpp
NkMat4T OrthoNormalizeScaled() const noexcept
```



### TransformPoint

```cpp
NkVec3T<T> TransformPoint(const NkVec3T<T> &point) const noexcept
```



### TransformVector

```cpp
NkVec3T<T> TransformVector(const NkVec3T<T> &vector) const noexcept
```



### TransformNormal

```cpp
NkVec3T<T> TransformNormal(const NkVec3T<T> &normal) const noexcept
```



### Extract

```cpp
void Extract(NkVec3T<T> &outPosition, NkEulerAngle &outEuler, NkVec3T<T> &outScale) const noexcept
```



### Translation

```cpp
static NkMat4T Translation(const NkVec3T<T> &position) noexcept
```



### Translate

```cpp
static NkMat4T Translate(const NkVec3T<T> &position) noexcept
```



### Scaling

```cpp
static NkMat4T Scaling(const NkVec3T<T> &scaleFactors) noexcept
```



### Scale

```cpp
static NkMat4T Scale(const NkVec3T<T> &scaleFactors) noexcept
```



### TRS

```cpp
template <typename TRot> static NkMat4T TRS(const NkVec3T<T> &translation, const TRot &rotation, const NkVec3T<T> &scale) noexcept
```



### Rotation

```cpp
static NkMat4T Rotation(const NkVec3T<T> &axis, const NkAngle &angle) noexcept
```



### RotationX

```cpp
static NkMat4T RotationX(const NkAngle &pitch) noexcept
```



### RotationY

```cpp
static NkMat4T RotationY(const NkAngle &yaw) noexcept
```



### RotationZ

```cpp
static NkMat4T RotationZ(const NkAngle &roll) noexcept
```



### Rotation

```cpp
static NkMat4T Rotation(const NkEulerAngle &euler) noexcept
```



### Perspective

```cpp
static NkMat4T Perspective(const NkAngle &fieldOfViewY, T aspectRatio, T nearPlane, T farPlane, bool depthZeroToOne = false) noexcept
```



### Orthogonal

```cpp
static NkMat4T Orthogonal(T width, T height, T nearPlane, T farPlane, bool depthZeroToOne = false) noexcept
```



### Orthogonal

```cpp
static NkMat4T Orthogonal(const NkVec2T<T> &bottomLeft, const NkVec2T<T> &topRight, T nearPlane, T farPlane, bool depthZeroToOne = false) noexcept
```



### LookAt

```cpp
static NkMat4T LookAt(const NkVec3T<T> &eyePosition, const NkVec3T<T> &targetCenter, const NkVec3T<T> &worldUp) noexcept
```



### Reflection

```cpp
static NkMat4T Reflection(const NkVec3T<T> &planeNormal) noexcept
```



### ToRowMajor

```cpp
void ToRowMajor(T output[16]) const noexcept
```



### AsRowMajor

```cpp
NkMat4T AsRowMajor() const noexcept
```



### ToString

```cpp
NkString ToString() const
```



## Descriptions des types membres

### nkentseu::math::NkMat4T::

```cpp
union
```


