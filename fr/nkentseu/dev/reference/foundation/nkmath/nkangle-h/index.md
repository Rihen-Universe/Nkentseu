# NkAngle.h

`#include "NKMath/NkAngle.h"`

## Types

- [nkentseu::math::NkAngleT](../nkentseu-math-nkanglet/index.md)

## Fonctions

### ShortestArc

```cpp
template <typename Precision> NkAngleT<Precision> ShortestArc(const NkAngleT<Precision> &from, const NkAngleT<Precision> &to) noexcept
```

Calcule l'arc le plus court entre deux angles (différence minimale)

### LerpAngle

```cpp
template <typename Precision> NkAngleT<Precision> LerpAngle(const NkAngleT<Precision> &start, const NkAngleT<Precision> &end, Precision t) noexcept
```

Interpolation linéaire entre deux angles avec gestion du wrap-around

### DeltaAngle

```cpp
template <typename Precision> Precision DeltaAngle(const NkAngleT<Precision> &a, const NkAngleT<Precision> &b) noexcept
```

Calcule la différence angulaire absolue minimale entre deux angles

### NormalizeTo360

```cpp
template <typename Precision> NkAngleT<Precision> NormalizeTo360(const NkAngleT<Precision> &angle) noexcept
```

Normalise un angle vers l'intervalle [0, 360) au lieu de (-180, 180]

### NkToString

```cpp
inline NkString NkToString(const math::NkAngleT<float32> &a, const NkFormatProps &props)
```



### NkToString

```cpp
inline NkString NkToString(const math::NkAngleT<float64> &a, const NkFormatProps &props)
```



## Alias

### NkAngle

```cpp
using NkAngle = NkAngleT<float32>
```

Angle en précision float32 (usage graphique, jeux, UI)

### NkAngleD

```cpp
using NkAngleD = NkAngleT<float64>
```

Angle en précision float64 (usage scientifique, haute précision)

