# NkStack.h

`#include "NKContainers/Adapters/NkStack.h"`

## Types

- [nkentseu::NkStack](../nkentseu-nkstack/index.md)

## Functions

### NkSwap

```cpp
template <typename T, typename Container> void NkSwap(NkStack<T, Container> &lhs, NkStack<T, Container> &rhs) NKENTSEU_NOEXCEPT
```

Non-member swap function for ADL (Argument-Dependent Lookup)

### operator==

```cpp
template <typename T, typename Container> bool operator==(const NkStack<T, Container> &lhs, const NkStack<T, Container> &rhs)
```

Equality operator to compare two stacks

### operator!=

```cpp
template <typename T, typename Container> bool operator!=(const NkStack<T, Container> &lhs, const NkStack<T, Container> &rhs)
```

Inequality operator to compare two stacks

