# NkArray.h

`#include "NKContainers/CacheFriendly/NkArray.h"`

## Types

- [nkentseu::NkArray](../nkentseu-nkarray/index.md)

## Functions

### NkSwap

```cpp
template <typename T, usize N> void NkSwap(NkArray<T, N> &lhs, NkArray<T, N> &rhs) NKENTSEU_NOEXCEPT
```

Non-member swap function for ADL (Argument-Dependent Lookup)

### operator==

```cpp
template <typename T, usize N> bool operator==(const NkArray<T, N> &lhs, const NkArray<T, N> &rhs)
```

Equality operator to compare two arrays element by element

### operator!=

```cpp
template <typename T, usize N> bool operator!=(const NkArray<T, N> &lhs, const NkArray<T, N> &rhs)
```

Inequality operator to compare two arrays

