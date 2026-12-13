# NkRectangle.h

`#include "NKMath/NkRectangle.h"`

## Types

- [nkentseu::math::NkRectangle](../nkentseu-math-nkrectangle/index.md)
- [nkentseu::math::NkRectT](../nkentseu-math-nkrectt/index.md)

## Functions

### NkEnglobe

```cpp
template <typename T> inline NkRectT<T> NkEnglobe(NkRectT<T> *const *rects, uint32 count)
```



### NkCentrerDans

```cpp
template <typename T> inline void NkCentrerDans(NkRectT<T> *const *rects, uint32 count, const NkRectT<T> &region)
```



### NkToString

```cpp
template <typename T> inline NkString NkToString(const math::NkRectT<T> &rectangle, const NkFormatProps &formatProperties = {})
```



### NkToString

```cpp
inline NkString NkToString(const math::NkRectangle &rectangle, const NkFormatProps &formatProperties = {})
```



## Aliases

### NkIntRect

```cpp
using NkIntRect = NkRectT<int32>
```



### NkFloatRect

```cpp
using NkFloatRect = NkRectT<float32>
```



### NkRect2i

```cpp
using NkRect2i = NkRectT<int32>
```



### NkRect2f

```cpp
using NkRect2f = NkRectT<float32>
```



### NkRect2d

```cpp
using NkRect2d = NkRectT<float64>
```



### NkRect2u

```cpp
using NkRect2u = NkRectT<uint32>
```



### NkRectF

```cpp
using NkRectF = NkRectT<float32>
```



### NkRectD

```cpp
using NkRectD = NkRectT<float64>
```



### NkRectI

```cpp
using NkRectI = NkRectT<int32>
```



### NkRectU

```cpp
using NkRectU = NkRectT<uint32>
```



### NkRectf

```cpp
using NkRectf = NkRectT<float32>
```



### NkRectd

```cpp
using NkRectd = NkRectT<float64>
```



### NkRecti

```cpp
using NkRecti = NkRectT<int32>
```



### NkRectu

```cpp
using NkRectu = NkRectT<uint32>
```



