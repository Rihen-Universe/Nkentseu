# NkEarcut.h

`#include "NKMath/NkEarcut.h"`

## Fonctions

### NkEarcutVers

```cpp
template <typename T = float> inline nkentseu::uint32 NkEarcutVers(const math::NkVec2T<T> *points, nkentseu::uint32 nb, detail::NkEarcutNode<T> *noeuds, nkentseu::uint32 capN, nkentseu::uint32 *sortie, nkentseu::uint32 capS)
```

Triangule un contour SIMPLE (sans trou) SANS ALLOUER : l'appelant fournit ses tampons, le triangulateur n'a ni état ni tas.

### NkEarcut

```cpp
template <typename T = float> NkVector<std::size_t> NkEarcut(const NkVector<NkVector<math::NkVec2T<T>>> &polygon)
```

Triangule un polygone avec trous par ear-clipping.

