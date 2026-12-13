# NkProjectedGrid.h

`#include "NKMath/NkProjectedGrid.h"`

## Types

- [nkentseu::math::NkProjectedGridParams](../nkentseu-math-nkprojectedgridparams/index.md)
- [nkentseu::math::NkProjectedGrid](../nkentseu-math-nkprojectedgrid/index.md)

## Functions

### NkUnprojectNDC

```cpp
bool NkUnprojectNDC(const NkMat4f &invVP, float32 nx, float32 ny, float32 nz, NkVec3f &out) noexcept
```



### NkSegmentPlanY

```cpp
bool NkSegmentPlanY(const NkVec3f &a, const NkVec3f &b, float32 py, NkVec3f &out) noexcept
```



### NkSommetDansPortee

```cpp
bool NkSommetDansPortee(const NkMat4f &invVP, float32 nx, float32 ny, float32 py, const NkVec3f &eye, float32 distMax) noexcept
```



### NkMargeEauVue

```cpp
float32 NkMargeEauVue(const NkMat4f &viewProj, float32 baseY, float32 dispMax, float32 x, float32 z) noexcept
```



### NkEauVueAuSol

```cpp
bool NkEauVueAuSol(const NkMat4f &viewProj, float32 baseY, float32 dispMax, float32 x, float32 z) noexcept
```



### NkProjectedGridBuild

```cpp
inline NkProjectedGrid NkProjectedGridBuild(const NkMat4f &proj, const NkMat4f &view, const NkVec3f &eye, const NkProjectedGridParams &p) noexcept
```



### NkProjectedGridVertex

```cpp
bool NkProjectedGridVertex(const NkProjectedGrid &g, const NkProjectedGridParams &p, uint32 i, uint32 j, NkVec3f &out) noexcept
```



### NkProjectedGridIndexCount

```cpp
uint32 NkProjectedGridIndexCount(uint32 cols, uint32 rows) noexcept
```



### NkProjectedGridIndices

```cpp
uint32 NkProjectedGridIndices(uint32 cols, uint32 rows, uint32 *out, uint32 capacity) noexcept
```



