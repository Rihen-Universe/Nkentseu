# NkWetnessMap.h

`#include "NKMath/NkWetnessMap.h"`

## Types

- [nkentseu::math::NkWetMaterial](../nkentseu-math-nkwetmaterial/index.md)
- [nkentseu::math::NkWetShading](../nkentseu-math-nkwetshading/index.md)
- [nkentseu::math::NkWetnessMap](../nkentseu-math-nkwetnessmap/index.md)
- [nkentseu::math::NkPlanarProjector](../nkentseu-math-nkplanarprojector/index.md)

## Functions

### NkWetSand

```cpp
NkWetMaterial NkWetSand() noexcept
```



### NkWetLeather

```cpp
NkWetMaterial NkWetLeather() noexcept
```



### NkWetCloth

```cpp
NkWetMaterial NkWetCloth() noexcept
```



### NkWetStone

```cpp
NkWetMaterial NkWetStone() noexcept
```



### NkApplyWetness

```cpp
NkWetShading NkApplyWetness(const NkVec3f &albedoDry, float32 roughnessDry, float32 f0Dry, float32 wet, const NkWetMaterial &mat) noexcept
```



