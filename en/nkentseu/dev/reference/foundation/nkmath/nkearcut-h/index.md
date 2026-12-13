# NkEarcut.h

`#include "NKMath/NkEarcut.h"`

## Functions

### NkEarcutVers

```cpp
template <typename T = float> inline nkentseu::uint32 NkEarcutVers(const math::NkVec2T<T> *points, nkentseu::uint32 nb, detail::NkEarcutNode<T> *noeuds, nkentseu::uint32 capN, nkentseu::uint32 *sortie, nkentseu::uint32 capS)
```

Triangulates a SIMPLE outline (no hole) WITHOUT ALLOCATING: the caller provides the buffers, the triangulator has no state and no heap.

### NkEarcut

```cpp
template <typename T = float> NkVector<std::size_t> NkEarcut(const NkVector<NkVector<math::NkVec2T<T>>> &polygon)
```

Triangulates a polygon with holes by ear clipping.

