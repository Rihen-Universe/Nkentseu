# NkArray.h

`#include "NKContainers/CacheFriendly/NkArray.h"`

## Types

- [nkentseu::NkArray](../nkentseu-nkarray/index.md)

## Fonctions

### NkSwap

```cpp
template <typename T, usize N> void NkSwap(NkArray<T, N> &lhs, NkArray<T, N> &rhs) NKENTSEU_NOEXCEPT
```

Fonction swap non-membre pour ADL (Argument-Dependent Lookup)

### operator==

```cpp
template <typename T, usize N> bool operator==(const NkArray<T, N> &lhs, const NkArray<T, N> &rhs)
```

Opérateur d'égalité pour comparer deux tableaux élément par élément

### operator!=

```cpp
template <typename T, usize N> bool operator!=(const NkArray<T, N> &lhs, const NkArray<T, N> &rhs)
```

Opérateur d'inégalité pour comparer deux tableaux

