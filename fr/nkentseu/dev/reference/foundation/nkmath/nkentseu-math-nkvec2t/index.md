# nkentseu::math::NkVec2T

Un vecteur à deux composantes : une position, une direction, une taille ou des coordonnées de texture en 2D.

`#include "NKMath/NkVec.h"`


## Tutoriels

- NKMath : les vecteurs, les matrices et les calculs

## Descriptions des méthodes

### NkVec2T

```cpp
constexpr NkVec2T() noexcept
```



### NkVec2T

```cpp
constexpr explicit NkVec2T(T scalar) noexcept
```



### NkVec2T

```cpp
constexpr NkVec2T(T x, T y) noexcept
```



### NkVec2T

```cpp
constexpr explicit NkVec2T(const T *pointer) noexcept
```



### NkVec2T

```cpp
NkVec2T(const NkVec2T &) noexcept = default
```



### operator=

```cpp
NkVec2T &operator=(const NkVec2T &) noexcept = default
```



### NkVec2T

```cpp
template <typename U> constexpr explicit NkVec2T(const NkVec2T<U> &other) noexcept
```



### operator=

```cpp
template <typename U> NkVec2T &operator=(const NkVec2T<U> &other)
```



### operator type-parameter-0-0 *

```cpp
operator T *() noexcept
```



### operator const type-parameter-0-0 *

```cpp
operator const T *() const noexcept
```



### operator nkentseu::math::NkVec2T<type-parameter-1-0>

```cpp
template <typename U> operator NkVec2T<U>() noexcept
```



### operator const nkentseu::math::NkVec2T<type-parameter-1-0>

```cpp
template <typename U> operator const NkVec2T<U>() const noexcept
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
NkVec2T operator-() const noexcept
```



### operator+

```cpp
NkVec2T operator+(const NkVec2T &other) const noexcept
```



### operator-

```cpp
NkVec2T operator-(const NkVec2T &other) const noexcept
```



### operator*

```cpp
NkVec2T operator*(const NkVec2T &other) const noexcept
```



### operator/

```cpp
NkVec2T operator/(const NkVec2T &other) const noexcept
```



### operator*

```cpp
NkVec2T operator*(T scalar) const noexcept
```



### operator/

```cpp
NkVec2T operator/(T scalar) const noexcept
```



### operator+=

```cpp
NkVec2T &operator+=(const NkVec2T &other) noexcept
```



### operator-=

```cpp
NkVec2T &operator-=(const NkVec2T &other) noexcept
```



### operator*=

```cpp
NkVec2T &operator*=(const NkVec2T &other) noexcept
```



### operator/=

```cpp
NkVec2T &operator/=(const NkVec2T &other) noexcept
```



### operator*=

```cpp
NkVec2T &operator*=(T scalar) noexcept
```



### operator/=

```cpp
NkVec2T &operator/=(T scalar) noexcept
```



### operator++

```cpp
NkVec2T &operator++() noexcept
```



### operator--

```cpp
NkVec2T &operator--() noexcept
```



### operator++

```cpp
NkVec2T operator++(int) noexcept
```



### operator--

```cpp
NkVec2T operator--(int) noexcept
```



### Dot

```cpp
T Dot(const NkVec2T &other) const noexcept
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
T Distance(const NkVec2T &other) const noexcept
```



### Normalize

```cpp
void Normalize() noexcept
```



### Normalized

```cpp
NkVec2T Normalized() const noexcept
```



### IsUnit

```cpp
bool IsUnit() const noexcept
```



### Normal

```cpp
NkVec2T Normal() const noexcept
```



### Rotate90

```cpp
NkVec2T Rotate90() const noexcept
```



### Rotate180

```cpp
NkVec2T Rotate180() const noexcept
```



### Rotate270

```cpp
NkVec2T Rotate270() const noexcept
```



### Project

```cpp
NkVec2T Project(const NkVec2T &onto) const noexcept
```



### Reject

```cpp
NkVec2T Reject(const NkVec2T &onto) const noexcept
```



### Reflect

```cpp
NkVec2T Reflect(const NkVec2T &normal) const noexcept
```



### Lerp

```cpp
NkVec2T Lerp(const NkVec2T &to, float32 t) const noexcept
```



### NLerp

```cpp
NkVec2T NLerp(const NkVec2T &to, float32 t) const noexcept
```



### SLerp

```cpp
NkVec2T SLerp(const NkVec2T &to, float32 t) const noexcept
```



### Collinear

```cpp
bool Collinear(const NkVec2T &other) const noexcept
```



### Zero

```cpp
static constexpr NkVec2T Zero() noexcept
```



### One

```cpp
static constexpr NkVec2T One() noexcept
```



### UnitX

```cpp
static constexpr NkVec2T UnitX() noexcept
```



### UnitY

```cpp
static constexpr NkVec2T UnitY() noexcept
```



### ToString

```cpp
NkString ToString() const
```



## Descriptions des types membres

### nkentseu::math::NkVec2T::

```cpp
union
```


