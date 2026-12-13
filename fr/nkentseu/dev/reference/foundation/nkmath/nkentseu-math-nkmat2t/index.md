# nkentseu::math::NkMat2T

Une matrice 2 x 2, rangée colonne par colonne : une rotation, une échelle ou un cisaillement en 2D.

`#include "NKMath/NkMat.h"`


## Tutoriels

- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkMat2T

```cpp
NkMat2T() noexcept
```



### NkMat2T

```cpp
explicit NkMat2T(T diagonalValue) noexcept
```



### NkMat2T

```cpp
NkMat2T(const NkVec2T<T> &column0, const NkVec2T<T> &column1) noexcept
```



### NkMat2T

```cpp
NkMat2T(T element00, T element01, T element10, T element11) noexcept
```



### NkMat2T

```cpp
NkMat2T(const NkMat2T &) noexcept = default
```



### operator=

```cpp
NkMat2T &operator=(const NkMat2T &) noexcept = default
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
NkMat2T operator+(const NkMat2T &other) const noexcept
```



### operator-

```cpp
NkMat2T operator-(const NkMat2T &other) const noexcept
```



### operator*

```cpp
NkMat2T operator*(const NkMat2T &other) const noexcept
```



### operator*

```cpp
NkMat2T operator*(T scalar) const noexcept
```



### operator*

```cpp
NkVec2T<T> operator*(const NkVec2T<T> &vector) const noexcept
```



### operator+=

```cpp
NkMat2T &operator+=(const NkMat2T &other) noexcept
```



### operator-=

```cpp
NkMat2T &operator-=(const NkMat2T &other) noexcept
```



### operator*=

```cpp
NkMat2T &operator*=(const NkMat2T &other) noexcept
```



### operator*=

```cpp
NkMat2T &operator*=(T scalar) noexcept
```



### operator==

```cpp
bool operator==(const NkMat2T &other) const noexcept
```



### operator!=

```cpp
bool operator!=(const NkMat2T &other) const noexcept
```



### Identity

```cpp
static NkMat2T Identity() noexcept
```



### Transpose

```cpp
NkMat2T Transpose() const noexcept
```



### Determinant

```cpp
T Determinant() const noexcept
```



### Inverse

```cpp
NkMat2T Inverse() const noexcept
```



### Trace

```cpp
T Trace() const noexcept
```



### ToRowMajor

```cpp
void ToRowMajor(T output[4]) const noexcept
```



### ToString

```cpp
NkString ToString() const
```



## Descriptions des types membres

### nkentseu::math::NkMat2T::

```cpp
union
```


