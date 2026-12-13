# NkBuoyancy.h

`#include "NKMath/NkBuoyancy.h"`

## Types

- [nkentseu::math::NkBuoyancyParams](../nkentseu-math-nkbuoyancyparams/index.md)
- [nkentseu::math::NkBuoyancyResult](../nkentseu-math-nkbuoyancyresult/index.md)

## Fonctions

### NkSphereVolumeBelow

```cpp
float32 NkSphereVolumeBelow(float32 r, float32 c) noexcept
```



### NkSphereMomentBelow

```cpp
float32 NkSphereMomentBelow(float32 r, float32 c) noexcept
```



### NkSphereImmersedVolume

```cpp
float32 NkSphereImmersedVolume(float32 r, float32 d) noexcept
```



### NkBuoyancySphere

```cpp
inline NkBuoyancyResult NkBuoyancySphere(const NkBuoyancyParams &bp, const NkWaterParams &waves, const NkVec3f &center, float32 radius, const NkVec3f &velocity, float32 time, const NkWaterDisturbance *disturbance = nullptr, float32 baseY = 0.f, uint32 excludeOwner = 0u) noexcept
```



### NkBuoyancyEquilibriumSphere

```cpp
inline bool NkBuoyancyEquilibriumSphere(float32 radius, float32 mass, float32 waterDensity, float32 &outC, uint32 iterations = 60u) noexcept
```



### NkSphereWaterlineRadius

```cpp
float32 NkSphereWaterlineRadius(float32 radius, float32 c) noexcept
```



