# NkVector.h

`#include "NKContainers/Sequential/NkVector.h"`

## Types

- [nkentseu::NkVector](../nkentseu-nkvector/index.md)

## Functions

### NkSwap

```cpp
template <typename T, typename Allocator> void NkSwap(NkVector<T, Allocator> &lhs, NkVector<T, Allocator> &rhs) NKENTSEU_NOEXCEPT
```

Swaps the content of two vectors through their member Swap method

### operator==

```cpp
template <typename T, typename Allocator> bool operator==(const NkVector<T, Allocator> &lhs, const NkVector<T, Allocator> &rhs)
```

Compares two vectors for equality, element by element

### operator!=

```cpp
template <typename T, typename Allocator> bool operator!=(const NkVector<T, Allocator> &lhs, const NkVector<T, Allocator> &rhs)
```

Compares two vectors for inequality (negation of operator==)

