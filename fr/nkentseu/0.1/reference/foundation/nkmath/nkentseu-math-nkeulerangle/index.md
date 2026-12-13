# nkentseu::math::NkEulerAngle



`#include "NKMath/NkEulerAngle.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### pitch

```cpp
NkAngle pitch
```



### yaw

```cpp
NkAngle yaw
```



### roll

```cpp
NkAngle roll
```



### NkEulerAngle

```cpp
constexpr NkEulerAngle() noexcept = default
```



### NkEulerAngle

```cpp
NkEulerAngle(const NkAngle &pitch, const NkAngle &yaw, const NkAngle &roll) noexcept
```



### NkEulerAngle

```cpp
NkEulerAngle(const NkEulerAngle &) noexcept = default
```



### operator=

```cpp
NkEulerAngle &operator=(const NkEulerAngle &) noexcept = default
```



### operator==

```cpp
bool operator==(const NkEulerAngle &other) const noexcept
```



### operator!=

```cpp
bool operator!=(const NkEulerAngle &other) const noexcept
```



### operator+

```cpp
NkEulerAngle operator+(const NkEulerAngle &other) const noexcept
```



### operator-

```cpp
NkEulerAngle operator-(const NkEulerAngle &other) const noexcept
```



### operator+=

```cpp
NkEulerAngle &operator+=(const NkEulerAngle &other) noexcept
```



### operator-=

```cpp
NkEulerAngle &operator-=(const NkEulerAngle &other) noexcept
```



### operator*

```cpp
NkEulerAngle operator*(float32 scalar) const noexcept
```



### operator*=

```cpp
NkEulerAngle &operator*=(float32 scalar) noexcept
```



### operator++

```cpp
NkEulerAngle &operator++() noexcept
```



### operator--

```cpp
NkEulerAngle &operator--() noexcept
```



### operator++

```cpp
NkEulerAngle operator++(int) noexcept
```



### operator--

```cpp
NkEulerAngle operator--(int) noexcept
```



### ToString

```cpp
NkString ToString() const
```


