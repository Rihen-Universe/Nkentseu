# nkentseu::math::NkEulerAngle

Trois angles qui décrivent une orientation en 3D : le tangage (pitch), le lacet (yaw) et le roulis (roll).

`#include "NKMath/NkEulerAngle.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs
- Les exemples de NKMath

## Descriptions des propriétés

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



## Descriptions des méthodes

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


