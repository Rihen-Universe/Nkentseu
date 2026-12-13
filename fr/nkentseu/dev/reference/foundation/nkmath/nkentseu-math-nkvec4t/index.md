# nkentseu::math::NkVec4T

Un vecteur à quatre composantes : une couleur avec sa transparence, ou un point en coordonnées homogènes.

`#include "NKMath/NkVec.h"`


## Tutoriels

- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkVec4T

```cpp
constexpr NkVec4T() noexcept
```



### NkVec4T

```cpp
constexpr explicit NkVec4T(T scalar) noexcept
```



### NkVec4T

```cpp
constexpr NkVec4T(T x, T y, T z, T w) noexcept
```



### NkVec4T

```cpp
constexpr NkVec4T(const NkVec3T<T> &xyz, T w) noexcept
```



### NkVec4T

```cpp
constexpr NkVec4T(T x, const NkVec3T<T> &yzw) noexcept
```



### NkVec4T

```cpp
constexpr explicit NkVec4T(const T *pointer) noexcept
```



### NkVec4T

```cpp
NkVec4T(const NkVec4T &) noexcept = default
```



### operator=

```cpp
NkVec4T &operator=(const NkVec4T &) noexcept = default
```



### NkVec4T

```cpp
template <typename U> constexpr explicit NkVec4T(const NkVec4T<U> &other) noexcept
```



### operator=

```cpp
template <typename U> NkVec4T &operator=(const NkVec4T<U> &other)
```



### operator type-parameter-0-0 *

```cpp
operator T *() noexcept
```



### operator const type-parameter-0-0 *

```cpp
operator const T *() const noexcept
```



### operator nkentseu::math::NkVec4T<type-parameter-1-0>

```cpp
template <typename U> operator NkVec4T<U>() noexcept
```



### operator const nkentseu::math::NkVec4T<type-parameter-1-0>

```cpp
template <typename U> operator const NkVec4T<U>() const noexcept
```



### operator[]

```cpp
T &operator[](size_t index) noexcept
```



### operator[]

```cpp
const T &operator[](size_t index) const noexcept
```



### operator-

```cpp
NkVec4T operator-() const noexcept
```



### operator+

```cpp
NkVec4T operator+(const NkVec4T &other) const noexcept
```



### operator-

```cpp
NkVec4T operator-(const NkVec4T &other) const noexcept
```



### operator*

```cpp
NkVec4T operator*(const NkVec4T &other) const noexcept
```



### operator/

```cpp
NkVec4T operator/(const NkVec4T &other) const noexcept
```



### operator*

```cpp
NkVec4T operator*(T scalar) const noexcept
```



### operator/

```cpp
NkVec4T operator/(T scalar) const noexcept
```



### operator+=

```cpp
NkVec4T &operator+=(const NkVec4T &other) noexcept
```



### operator-=

```cpp
NkVec4T &operator-=(const NkVec4T &other) noexcept
```



### operator*=

```cpp
NkVec4T &operator*=(const NkVec4T &other) noexcept
```



### operator/=

```cpp
NkVec4T &operator/=(const NkVec4T &other) noexcept
```



### operator*=

```cpp
NkVec4T &operator*=(T scalar) noexcept
```



### operator/=

```cpp
NkVec4T &operator/=(T scalar) noexcept
```



### Dot

```cpp
T Dot(const NkVec4T &other) const noexcept
```



### LenSq

```cpp
T LenSq() const noexcept
```



### Len

```cpp
T Len() const noexcept
```



### Normalize

```cpp
void Normalize() noexcept
```



### Normalized

```cpp
NkVec4T Normalized() const noexcept
```



### Zero

```cpp
static constexpr NkVec4T Zero() noexcept
```



### ToString

```cpp
NkString ToString() const
```



### xyz

```cpp
NkVec3T<T> xyz() const
```



### xzy

```cpp
NkVec3T<T> xzy() const
```



### xyw

```cpp
NkVec3T<T> xyw() const
```



### xwy

```cpp
NkVec3T<T> xwy() const
```



### xzw

```cpp
NkVec3T<T> xzw() const
```



### xwz

```cpp
NkVec3T<T> xwz() const
```



### xyz

```cpp
void xyz(const NkVec3T<T> &vector)
```



### xyz

```cpp
void xyz(float32 newX, float32 newY, float32 newZ)
```



### xzy

```cpp
void xzy(const NkVec3T<T> &vector)
```



### xzy

```cpp
void xzy(float32 newX, float32 newZ, float32 newY)
```



### xyw

```cpp
void xyw(const NkVec3T<T> &vector)
```



### xyw

```cpp
void xyw(float32 newX, float32 newY, float32 newW)
```



### xwy

```cpp
void xwy(const NkVec3T<T> &vector)
```



### xwy

```cpp
void xwy(float32 newX, float32 newW, float32 newY)
```



### xzw

```cpp
void xzw(const NkVec3T<T> &vector)
```



### xzw

```cpp
void xzw(float32 newX, float32 newZ, float32 newW)
```



### xwz

```cpp
void xwz(const NkVec3T<T> &vector)
```



### xwz

```cpp
void xwz(float32 newX, float32 newW, float32 newZ)
```



### yxz

```cpp
NkVec3T<T> yxz() const
```



### yzx

```cpp
NkVec3T<T> yzx() const
```



### yxw

```cpp
NkVec3T<T> yxw() const
```



### ywx

```cpp
NkVec3T<T> ywx() const
```



### yzw

```cpp
NkVec3T<T> yzw() const
```



### ywz

```cpp
NkVec3T<T> ywz() const
```



### yxz

```cpp
void yxz(const NkVec3T<T> &vector)
```



### yxz

```cpp
void yxz(float32 newY, float32 newX, float32 newZ)
```



### yzx

```cpp
void yzx(const NkVec3T<T> &vector)
```



### yzx

```cpp
void yzx(float32 newY, float32 newZ, float32 newX)
```



### yxw

```cpp
void yxw(const NkVec3T<T> &vector)
```



### yxw

```cpp
void yxw(float32 newY, float32 newX, float32 newW)
```



### ywx

```cpp
void ywx(const NkVec3T<T> &vector)
```



### ywx

```cpp
void ywx(float32 newY, float32 newW, float32 newX)
```



### yzw

```cpp
void yzw(const NkVec3T<T> &vector)
```



### yzw

```cpp
void yzw(float32 newY, float32 newZ, float32 newW)
```



### ywz

```cpp
void ywz(const NkVec3T<T> &vector)
```



### ywz

```cpp
void ywz(float32 newY, float32 newW, float32 newZ)
```



### zxy

```cpp
NkVec3T<T> zxy() const
```



### zyx

```cpp
NkVec3T<T> zyx() const
```



### zxw

```cpp
NkVec3T<T> zxw() const
```



### zwx

```cpp
NkVec3T<T> zwx() const
```



### zyw

```cpp
NkVec3T<T> zyw() const
```



### zwy

```cpp
NkVec3T<T> zwy() const
```



### zxy

```cpp
void zxy(const NkVec3T<T> &vector)
```



### zxy

```cpp
void zxy(float32 newZ, float32 newX, float32 newY)
```



### zyx

```cpp
void zyx(const NkVec3T<T> &vector)
```



### zyx

```cpp
void zyx(float32 newZ, float32 newY, float32 newX)
```



### zxw

```cpp
void zxw(const NkVec3T<T> &vector)
```



### zxw

```cpp
void zxw(float32 newZ, float32 newX, float32 newW)
```



### zwx

```cpp
void zwx(const NkVec3T<T> &vector)
```



### zwx

```cpp
void zwx(float32 newZ, float32 newW, float32 newX)
```



### zyw

```cpp
void zyw(const NkVec3T<T> &vector)
```



### zyw

```cpp
void zyw(float32 newZ, float32 newY, float32 newW)
```



### zwy

```cpp
void zwy(const NkVec3T<T> &vector)
```



### zwy

```cpp
void zwy(float32 newZ, float32 newW, float32 newY)
```



### wxy

```cpp
NkVec3T<T> wxy() const
```



### wyx

```cpp
NkVec3T<T> wyx() const
```



### wxz

```cpp
NkVec3T<T> wxz() const
```



### wzx

```cpp
NkVec3T<T> wzx() const
```



### wyz

```cpp
NkVec3T<T> wyz() const
```



### wzy

```cpp
NkVec3T<T> wzy() const
```



### wxy

```cpp
void wxy(const NkVec3T<T> &vector)
```



### wxy

```cpp
void wxy(float32 newW, float32 newX, float32 newY)
```



### wyx

```cpp
void wyx(const NkVec3T<T> &vector)
```



### wyx

```cpp
void wyx(float32 newW, float32 newY, float32 newX)
```



### wxz

```cpp
void wxz(const NkVec3T<T> &vector)
```



### wxz

```cpp
void wxz(float32 newW, float32 newX, float32 newZ)
```



### wzx

```cpp
void wzx(const NkVec3T<T> &vector)
```



### wzx

```cpp
void wzx(float32 newW, float32 newZ, float32 newX)
```



### wyz

```cpp
void wyz(const NkVec3T<T> &vector)
```



### wyz

```cpp
void wyz(float32 newW, float32 newY, float32 newZ)
```



### wzy

```cpp
void wzy(const NkVec3T<T> &vector)
```



### wzy

```cpp
void wzy(float32 newW, float32 newZ, float32 newY)
```



## Descriptions des types membres

### nkentseu::math::NkVec4T::

```cpp
union
```


