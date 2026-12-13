# NkConvexHull2D.h

`#include "NKMath/NkConvexHull2D.h"`

## Functions

### NkConvexHull2D

```cpp
inline void NkConvexHull2D(const NkVec2f *points, usize n, NkVector<NkVec2f> &sortie)
```

Convex hull of `n` points; `sortie` receives the vertices in counter-clockwise order.

### NkConvexHull2D

```cpp
inline void NkConvexHull2D(const NkVector<NkVec2f> &points, NkVector<NkVec2f> &sortie)
```

Variant that takes a NkVector.

