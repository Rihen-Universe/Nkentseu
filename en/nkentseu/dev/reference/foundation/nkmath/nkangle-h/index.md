# NkAngle.h

`#include "NKMath/NkAngle.h"`

## Types

- [nkentseu::math::NkAngleT](../nkentseu-math-nkanglet/index.md)

## Functions

### ShortestArc

```cpp
template <typename Precision> NkAngleT<Precision> ShortestArc(const NkAngleT<Precision> &from, const NkAngleT<Precision> &to) noexcept
```

Computes the shortest arc between two angles (minimal difference)

### LerpAngle

```cpp
template <typename Precision> NkAngleT<Precision> LerpAngle(const NkAngleT<Precision> &start, const NkAngleT<Precision> &end, Precision t) noexcept
```

Linear interpolation between two angles, handling the wrap-around

### DeltaAngle

```cpp
template <typename Precision> Precision DeltaAngle(const NkAngleT<Precision> &a, const NkAngleT<Precision> &b) noexcept
```

Computes the minimal absolute angular difference between two angles

### NormalizeTo360

```cpp
template <typename Precision> NkAngleT<Precision> NormalizeTo360(const NkAngleT<Precision> &angle) noexcept
```

Normalizes an angle to the interval [0, 360) instead of (-180, 180]

### NkToString

```cpp
inline NkString NkToString(const math::NkAngleT<float32> &a, const NkFormatProps &props)
```



### NkToString

```cpp
inline NkString NkToString(const math::NkAngleT<float64> &a, const NkFormatProps &props)
```



## Aliases

### NkAngle

```cpp
using NkAngle = NkAngleT<float32>
```

Angle with float32 precision (graphics, games, UI)

### NkAngleD

```cpp
using NkAngleD = NkAngleT<float64>
```

Angle with float64 precision (science, high precision)

