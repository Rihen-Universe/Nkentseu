# nkentseu::math::NkRandom

Le générateur de nombres au hasard partagé par tout le programme : entiers, flottants, vecteurs, couleurs.

`#include "NKMath/NkRandom.h"`


## Tutoriels

- Ton premier programme avec NKMath
- NKMath : les vecteurs, les matrices et les calculs
- Les exemples de NKMath

## Descriptions des méthodes

### Instance

```cpp
static NkRandom &Instance() noexcept
```



### NkRandom

```cpp
NkRandom(const NkRandom &) = delete
```



### operator=

```cpp
NkRandom &operator=(const NkRandom &) = delete
```



### NextUInt8

```cpp
uint8 NextUInt8() noexcept
```



### NextUInt8

```cpp
uint8 NextUInt8(uint8 maximum) noexcept
```



### NextUInt8

```cpp
uint8 NextUInt8(uint8 minimum, uint8 maximum) noexcept
```



### NextUInt8

```cpp
uint8 NextUInt8(const NkRangeUInt &range) noexcept
```



### NextUInt32

```cpp
uint32 NextUInt32() noexcept
```



### NextUInt32

```cpp
uint32 NextUInt32(uint32 maximum) noexcept
```



### NextUInt32

```cpp
uint32 NextUInt32(uint32 minimum, uint32 maximum) noexcept
```



### NextUInt32

```cpp
uint32 NextUInt32(const NkRangeUInt &range) noexcept
```



### NextInt32

```cpp
int32 NextInt32() noexcept
```



### NextInt32

```cpp
int32 NextInt32(int32 limit) noexcept
```



### NextInt32

```cpp
int32 NextInt32(int32 minimum, int32 maximum) noexcept
```



### NextInt32

```cpp
int32 NextInt32(const NkRangeInt &range) noexcept
```



### NextFloat32

```cpp
float32 NextFloat32() noexcept
```



### NextFloat32

```cpp
float32 NextFloat32(float32 limit) noexcept
```



### NextFloat32

```cpp
float32 NextFloat32(float32 minimum, float32 maximum) noexcept
```



### NextFloat32

```cpp
float32 NextFloat32(const NkRangeFloat &range) noexcept
```



### MaxUInt

```cpp
uint32 MaxUInt() const noexcept
```



### MaxInt

```cpp
int32 MaxInt() const noexcept
```



### MinInt

```cpp
int32 MinInt() const noexcept
```



### NextInRange

```cpp
template <typename T> T NextInRange(const NkRangeT<T> &range) noexcept
```



### NextVec2

```cpp
template <typename T> NkVec2T<T> NextVec2() noexcept
```



### NextVec3

```cpp
template <typename T> NkVec3T<T> NextVec3() noexcept
```



### NextVec4

```cpp
template <typename T> NkVec4T<T> NextVec4() noexcept
```



### NextMat2

```cpp
template <typename T> NkMat2T<T> NextMat2() noexcept
```



### NextMat3

```cpp
template <typename T> NkMat3T<T> NextMat3() noexcept
```



### NextMat4

```cpp
template <typename T> NkMat4T<T> NextMat4() noexcept
```



### NextColor

```cpp
NkColor NextColor() noexcept
```



### NextColorA

```cpp
NkColor NextColorA() noexcept
```



### NextHSV

```cpp
NkHSV NextHSV() noexcept
```


