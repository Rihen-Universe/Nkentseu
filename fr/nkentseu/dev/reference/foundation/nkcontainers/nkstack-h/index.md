# NkStack.h

`#include "NKContainers/Adapters/NkStack.h"`

## Types

- [nkentseu::NkStack](../nkentseu-nkstack/index.md)

## Fonctions

### NkSwap

```cpp
template <typename T, typename Container> void NkSwap(NkStack<T, Container> &lhs, NkStack<T, Container> &rhs) NKENTSEU_NOEXCEPT
```

Fonction swap non-membre pour ADL (Argument-Dependent Lookup)

### operator==

```cpp
template <typename T, typename Container> bool operator==(const NkStack<T, Container> &lhs, const NkStack<T, Container> &rhs)
```

Opérateur d'égalité pour comparer deux piles

### operator!=

```cpp
template <typename T, typename Container> bool operator!=(const NkStack<T, Container> &lhs, const NkStack<T, Container> &rhs)
```

Opérateur d'inégalité pour comparer deux piles

