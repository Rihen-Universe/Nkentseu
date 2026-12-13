# nkentseu::math::NkWaterDisturbance



`#include "NKMath/NkWaterDisturbance.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkWaterDisturbance

```cpp
NkWaterDisturbance() = default
```



### Reserve

```cpp
void Reserve(uint32 n)
```



### Clear

```cpp
void Clear() noexcept
```



### Count

```cpp
uint32 Count() const noexcept
```



### Dropped

```cpp
uint32 Dropped() const noexcept
```



### ShedTotal

```cpp
uint32 ShedTotal() const noexcept
```



### PrunedTotal

```cpp
uint32 PrunedTotal() const noexcept
```



### Data

```cpp
const NkWaterSource *Data() const noexcept
```



### SetHull

```cpp
bool SetHull(uint32 owner, const NkVec2f &center, float32 radius, float32 volume)
```



### RemoveHull

```cpp
bool RemoveHull(uint32 owner) noexcept
```



### Shed

```cpp
bool Shed(const NkVec2f &center, float32 radius, float32 volume, float32 time, float32 damping, float32 spread = 0.f, uint32 owner = 0u)
```



### Prune

```cpp
uint32 Prune(float32 time, float32 floorRatio = 1e-3f) noexcept
```



### Sample

```cpp
NkWaterDisturbanceSample Sample(float32 x, float32 z, float32 time, uint32 excludeOwner = 0u) const noexcept
```



### Height

```cpp
float32 Height(float32 x, float32 z, float32 time, uint32 excludeOwner = 0u) const noexcept
```


