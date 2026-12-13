# NkSort.h

`#include "NKContainers/Utilities/NkSort.h"`

## Fonctions

### NkSort

```cpp
template <typename T, typename Compare> inline void NkSort(T *debut, T *fin, Compare avant)
```

Trie [debut, fin) en place selon `avant(a, b)` : vrai si `a` précède `b`.

### NkSort

```cpp
template <typename T> inline void NkSort(T *debut, T *fin)
```

Surcharge par défaut : ordre croissant via `operator<`.

### NkStableSort

```cpp
template <typename T, typename Compare> inline void NkStableSort(T *debut, T *fin, Compare avant)
```

Trie [debut, fin) en place, de façon STABLE, selon `avant(a, b)`.

### NkStableSort

```cpp
template <typename T> inline void NkStableSort(T *debut, T *fin)
```

Surcharge par défaut : ordre croissant via `operator<`.

