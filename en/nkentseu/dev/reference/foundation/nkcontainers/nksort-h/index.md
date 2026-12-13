# NkSort.h

`#include "NKContainers/Utilities/NkSort.h"`

## Functions

### NkSort

```cpp
template <typename T, typename Compare> inline void NkSort(T *debut, T *fin, Compare avant)
```

Sorts [begin, end) in place according to `before(a, b)`: true if `a` comes before `b`.

### NkSort

```cpp
template <typename T> inline void NkSort(T *debut, T *fin)
```

Default overload: increasing order through `operator<`.

### NkStableSort

```cpp
template <typename T, typename Compare> inline void NkStableSort(T *debut, T *fin, Compare avant)
```

Sorts [begin, end) in place, in a STABLE way, according to `before(a, b)`.

### NkStableSort

```cpp
template <typename T> inline void NkStableSort(T *debut, T *fin)
```

Default overload: increasing order through `operator<`.

