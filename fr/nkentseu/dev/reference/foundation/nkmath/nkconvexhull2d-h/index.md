# NkConvexHull2D.h

`#include "NKMath/NkConvexHull2D.h"`

## Fonctions

### NkConvexHull2D

```cpp
inline void NkConvexHull2D(const NkVec2f *points, usize n, NkVector<NkVec2f> &sortie)
```

Enveloppe convexe de `n` points ; `sortie` recoit les sommets en ordre anti-horaire.

### NkConvexHull2D

```cpp
inline void NkConvexHull2D(const NkVector<NkVec2f> &points, NkVector<NkVec2f> &sortie)
```

Variante sur un NkVector.

