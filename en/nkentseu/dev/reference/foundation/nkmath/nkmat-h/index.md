# NkMat.h

`#include "NKMath/NkMat.h"`

## Types

- [nkentseu::math::NkMat2T](../nkentseu-math-nkmat2t/index.md)
- [nkentseu::math::NkMat3T](../nkentseu-math-nkmat3t/index.md)
- [nkentseu::math::NkMat4T](../nkentseu-math-nkmat4t/index.md)

## Functions

### NkMatSinguliere

```cpp
template <typename T> bool NkMatSinguliere(const T *donnees, int n, float64 determinant) noexcept
```



### NkToString

```cpp
template <typename T> inline NkString NkToString(const math::NkMat2T<T> &matrix, const NkFormatProps &formatProperties = {})
```



### NkToString

```cpp
template <typename T> inline NkString NkToString(const math::NkMat3T<T> &matrix, const NkFormatProps &formatProperties = {})
```



### NkToString

```cpp
template <typename T> inline NkString NkToString(const math::NkMat4T<T> &matrix, const NkFormatProps &formatProperties = {})
```



## Aliases

### NkMatrix2f

```cpp
using NkMatrix2f = NkMat2T<float32>
```



### NkMatrix2d

```cpp
using NkMatrix2d = NkMat2T<float64>
```



### NkMatrix3f

```cpp
using NkMatrix3f = NkMat3T<float32>
```



### NkMatrix3d

```cpp
using NkMatrix3d = NkMat3T<float64>
```



### NkMatrix4f

```cpp
using NkMatrix4f = NkMat4T<float32>
```



### NkMatrix4d

```cpp
using NkMatrix4d = NkMat4T<float64>
```



### NkMat2f

```cpp
using NkMat2f = NkMatrix2f
```



### NkMat2d

```cpp
using NkMat2d = NkMatrix2d
```



### NkMat3f

```cpp
using NkMat3f = NkMatrix3f
```



### NkMat3d

```cpp
using NkMat3d = NkMatrix3d
```



### NkMat4f

```cpp
using NkMat4f = NkMatrix4f
```



### NkMat4d

```cpp
using NkMat4d = NkMatrix4d
```



### NkMatrix2

```cpp
using NkMatrix2 = NkMatrix2f
```



### NkMatrix3

```cpp
using NkMatrix3 = NkMatrix3f
```



### NkMatrix4

```cpp
using NkMatrix4 = NkMatrix4f
```



### NkMatrice4

```cpp
using NkMatrice4 = NkMatrix4f
```



### NkMat2

```cpp
using NkMat2 = NkMatrix2f
```



### NkMat3

```cpp
using NkMat3 = NkMatrix3f
```



### NkMat4

```cpp
using NkMat4 = NkMatrix4f
```



