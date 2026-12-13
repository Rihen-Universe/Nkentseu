# NkQuat.h

`#include "NKMath/NkQuat.h"`

## Types

- [nkentseu::math::NkQuatT](../nkentseu-math-nkquatt/index.md)

## Fonctions

### operator^

```cpp
template <typename T> NkQuatT<T> operator^(const NkQuatT<T> &quaternion, T exponent) noexcept
```



### NkToString

```cpp
template <typename T> inline NkString NkToString(const math::NkQuatT<T> &quaternion, const NkFormatProps &formatProperties = {})
```



## Alias

### NkQuatf

```cpp
using NkQuatf = NkQuatT<float32>
```



### NkQuatd

```cpp
using NkQuatd = NkQuatT<float64>
```



### NkQuaternion

```cpp
using NkQuaternion = NkQuatf
```



### NkQuat

```cpp
using NkQuat = NkQuatf
```



### NkQuaternionf

```cpp
using NkQuaternionf = NkQuatf
```



### NkQuaterniond

```cpp
using NkQuaterniond = NkQuatd
```



