# nkentseu::math::NkVec3T

Un vecteur à trois composantes : une position, une direction, une vitesse ou une couleur en 3D.

`#include "NKMath/NkVec.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkVec3T

```cpp
constexpr NkVec3T() noexcept
```



### NkVec3T

```cpp
constexpr explicit NkVec3T(T scalar) noexcept
```



### NkVec3T

```cpp
constexpr NkVec3T(T x, T y, T z) noexcept
```



### NkVec3T

```cpp
constexpr NkVec3T(const NkVec2T<T> &xy, T z) noexcept
```



### NkVec3T

```cpp
constexpr NkVec3T(T x, const NkVec2T<T> &yz) noexcept
```



### NkVec3T

```cpp
constexpr explicit NkVec3T(const T *pointer) noexcept
```



### NkVec3T

```cpp
NkVec3T(const NkVec3T &) noexcept = default
```



### operator=

```cpp
NkVec3T &operator=(const NkVec3T &) noexcept = default
```



### NkVec3T

```cpp
template <typename U> constexpr explicit NkVec3T(const NkVec3T<U> &other) noexcept
```



### operator=

```cpp
template <typename U> NkVec3T &operator=(const NkVec3T<U> &other)
```



### operator type-parameter-0-0 *

```cpp
operator T *() noexcept
```



### operator const type-parameter-0-0 *

```cpp
operator const T *() const noexcept
```



### operator nkentseu::math::NkVec3T<type-parameter-1-0>

```cpp
template <typename U> operator NkVec3T<U>() noexcept
```



### operator const nkentseu::math::NkVec3T<type-parameter-1-0>

```cpp
template <typename U> operator const NkVec3T<U>() const noexcept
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
NkVec3T operator-() const noexcept
```



### operator+

```cpp
NkVec3T operator+(const NkVec3T &other) const noexcept
```



### operator-

```cpp
NkVec3T operator-(const NkVec3T &other) const noexcept
```



### operator*

```cpp
NkVec3T operator*(const NkVec3T &other) const noexcept
```



### operator/

```cpp
NkVec3T operator/(const NkVec3T &other) const noexcept
```



### operator+

```cpp
NkVec3T operator+(T scalar) const noexcept
```



### operator-

```cpp
NkVec3T operator-(T scalar) const noexcept
```



### operator*

```cpp
NkVec3T operator*(T scalar) const noexcept
```



### operator/

```cpp
NkVec3T operator/(T scalar) const noexcept
```



### operator+=

```cpp
NkVec3T &operator+=(const NkVec3T &other) noexcept
```



### operator-=

```cpp
NkVec3T &operator-=(const NkVec3T &other) noexcept
```



### operator*=

```cpp
NkVec3T &operator*=(const NkVec3T &other) noexcept
```



### operator/=

```cpp
NkVec3T &operator/=(const NkVec3T &other) noexcept
```



### operator+=

```cpp
NkVec3T &operator+=(T scalar) noexcept
```



### operator-=

```cpp
NkVec3T &operator-=(T scalar) noexcept
```



### operator*=

```cpp
NkVec3T &operator*=(T scalar) noexcept
```



### operator/=

```cpp
NkVec3T &operator/=(T scalar) noexcept
```



### operator++

```cpp
NkVec3T &operator++() noexcept
```



### operator--

```cpp
NkVec3T &operator--() noexcept
```



### operator++

```cpp
NkVec3T operator++(int) noexcept
```



### operator--

```cpp
NkVec3T operator--(int) noexcept
```



### Dot

```cpp
T Dot(const NkVec3T &other) const noexcept
```



### LenSq

```cpp
T LenSq() const noexcept
```



### Len

```cpp
T Len() const noexcept
```



### Distance

```cpp
T Distance(const NkVec3T &other) const noexcept
```



### Cross

```cpp
NkVec3T Cross(const NkVec3T &other) const noexcept
```



### Normalize

```cpp
void Normalize() noexcept
```



### Normalized

```cpp
NkVec3T Normalized() const noexcept
```



### IsUnit

```cpp
bool IsUnit() const noexcept
```



### Project

```cpp
NkVec3T Project(const NkVec3T &onto) const noexcept
```



### Reject

```cpp
NkVec3T Reject(const NkVec3T &onto) const noexcept
```



### Reflect

```cpp
NkVec3T Reflect(const NkVec3T &normal) const noexcept
```



### Lerp

```cpp
NkVec3T Lerp(const NkVec3T &to, float32 t) const noexcept
```



### NLerp

```cpp
NkVec3T NLerp(const NkVec3T &to, float32 t) const noexcept
```



### SLerp

```cpp
NkVec3T SLerp(const NkVec3T &to, float32 t) const noexcept
```



### Collinear

```cpp
bool Collinear(const NkVec3T &other) const noexcept
```



### Zero

```cpp
static constexpr NkVec3T Zero() noexcept
```



### One

```cpp
static constexpr NkVec3T One() noexcept
```



### Up

```cpp
static constexpr NkVec3T Up() noexcept
```



### Down

```cpp
static constexpr NkVec3T Down() noexcept
```



### Left

```cpp
static constexpr NkVec3T Left() noexcept
```



### Right

```cpp
static constexpr NkVec3T Right() noexcept
```



### Forward

```cpp
static constexpr NkVec3T Forward() noexcept
```



### Backward

```cpp
static constexpr NkVec3T Backward() noexcept
```



### ToString

```cpp
NkString ToString() const
```



### xy

```cpp
NkVec2T<T> xy() const
```



### xz

```cpp
NkVec2T<T> xz() const
```



### yz

```cpp
NkVec2T<T> yz() const
```



### yx

```cpp
NkVec2T<T> yx() const
```



### zx

```cpp
NkVec2T<T> zx() const
```



### zy

```cpp
NkVec2T<T> zy() const
```



### xy

```cpp
void xy(const NkVec2T<T> &vector)
```



### xy

```cpp
void xy(float32 newX, float32 newY)
```



### xz

```cpp
void xz(const NkVec2T<T> &vector)
```



### xz

```cpp
void xz(float32 newX, float32 newZ)
```



### yz

```cpp
void yz(const NkVec2T<T> &vector)
```



### yz

```cpp
void yz(float32 newY, float32 newZ)
```



### yx

```cpp
void yx(const NkVec2T<T> &vector)
```



### yx

```cpp
void yx(float32 newY, float32 newX)
```



### zx

```cpp
void zx(const NkVec2T<T> &vector)
```



### zx

```cpp
void zx(float32 newZ, float32 newX)
```



### zy

```cpp
void zy(const NkVec2T<T> &vector)
```



### zy

```cpp
void zy(float32 newZ, float32 newY)
```



## Descriptions des types membres

### nkentseu::math::NkVec3T::

```cpp
union
```


