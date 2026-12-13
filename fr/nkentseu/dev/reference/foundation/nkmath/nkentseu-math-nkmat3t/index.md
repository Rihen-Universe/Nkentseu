# nkentseu::math::NkMat3T

Une matrice 3 x 3, rangée colonne par colonne : une rotation ou une échelle en 3D, sans translation.

`#include "NKMath/NkMat.h"`


## Tutoriels

- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkMat3T

```cpp
NkMat3T() noexcept
```



### NkMat3T

```cpp
explicit NkMat3T(T diagonalValue) noexcept
```



### NkMat3T

```cpp
NkMat3T(const NkVec3T<T> &column0, const NkVec3T<T> &column1, const NkVec3T<T> &column2) noexcept
```



### NkMat3T

```cpp
NkMat3T(T e00, T e01, T e02, T e10, T e11, T e12, T e20, T e21, T e22) noexcept
```



### NkMat3T

```cpp
NkMat3T(const NkMat3T &) noexcept = default
```



### operator=

```cpp
NkMat3T &operator=(const NkMat3T &) noexcept = default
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



### operator+

```cpp
NkMat3T operator+(const NkMat3T &other) const noexcept
```



### operator-

```cpp
NkMat3T operator-(const NkMat3T &other) const noexcept
```



### operator*

```cpp
NkMat3T operator*(const NkMat3T &other) const noexcept
```



### operator*

```cpp
NkMat3T operator*(T scalar) const noexcept
```



### operator*

```cpp
NkVec3T<T> operator*(const NkVec3T<T> &vector) const noexcept
```



### operator+=

```cpp
NkMat3T &operator+=(const NkMat3T &other) noexcept
```



### operator-=

```cpp
NkMat3T &operator-=(const NkMat3T &other) noexcept
```



### operator*=

```cpp
NkMat3T &operator*=(const NkMat3T &other) noexcept
```



### operator*=

```cpp
NkMat3T &operator*=(T scalar) noexcept
```



### operator==

```cpp
bool operator==(const NkMat3T &other) const noexcept
```



### operator!=

```cpp
bool operator!=(const NkMat3T &other) const noexcept
```



### Identity

```cpp
static NkMat3T Identity() noexcept
```



### Transpose

```cpp
NkMat3T Transpose() const noexcept
```



### Determinant

```cpp
T Determinant() const noexcept
```



### Inverse

```cpp
NkMat3T Inverse() const noexcept
```



### Trace

```cpp
T Trace() const noexcept
```



### Diagonal

```cpp
NkVec3T<T> Diagonal() const noexcept
```



### ToRowMajor

```cpp
void ToRowMajor(T output[9]) const noexcept
```



### ToString

```cpp
NkString ToString() const
```



## Descriptions des types membres

### nkentseu::math::NkMat3T::

```cpp
union
```


