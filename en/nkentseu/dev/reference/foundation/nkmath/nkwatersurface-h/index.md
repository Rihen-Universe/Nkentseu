# NkWaterSurface.h

`#include "NKMath/NkWaterSurface.h"`

## Types

- [nkentseu::math::NkGerstnerWave](../nkentseu-math-nkgerstnerwave/index.md)
- [nkentseu::math::NkWaterParams](../nkentseu-math-nkwaterparams/index.md)
- [nkentseu::math::NkWaterPoint](../nkentseu-math-nkwaterpoint/index.md)
- [nkentseu::math::NkWaterOptics](../nkentseu-math-nkwateroptics/index.md)

## Functions

### NkWaveNumber

```cpp
float32 NkWaveNumber(float32 wavelength) noexcept
```



### NkPhaseSpeed

```cpp
float32 NkPhaseSpeed(float32 wavelength, float32 depth, float32 g = NK_GRAVITE_NORMALE) noexcept
```



### NkWaterEval

```cpp
inline NkWaterPoint NkWaterEval(const NkWaterParams &p, float32 x, float32 z, float32 t, float32 depthOverride = -1.f, const NkWaterDisturbance *disturbance = nullptr) noexcept
```



### NkWaterInverseXZ

```cpp
bool NkWaterInverseXZ(const NkWaterParams &p, float32 tx, float32 tz, float32 t, float32 &outX, float32 &outZ, uint32 &iterations, float32 toleranceRelative = 1e-6f, uint32 maxIter = 24u) noexcept
```



### NkWaterHeight

```cpp
float32 NkWaterHeight(const NkWaterParams &p, float32 x, float32 z, float32 t, float32 depthOverride = -1.f, const NkWaterDisturbance *disturbance = nullptr) noexcept
```



### NkWaterDepth

```cpp
float32 NkWaterDepth(float32 surfaceY, float32 terrainY) noexcept
```



### NkBeerLambert

```cpp
NkVec3f NkBeerLambert(const NkVec3f &sigma, float32 depth) noexcept
```



### NkWaterShade

```cpp
NkVec3f NkWaterShade(const NkWaterOptics &o, const NkVec3f &bottomColor, float32 depth) noexcept
```



### NkWaterFoam

```cpp
float32 NkWaterFoam(const NkWaterOptics &o, float32 depth, float32 surfaceY, float32 jacobian = 1.f) noexcept
```



## Variables

### NK_GRAVITE_NORMALE

```cpp
constexpr float32 NK_GRAVITE_NORMALE = 9.80665f
```



