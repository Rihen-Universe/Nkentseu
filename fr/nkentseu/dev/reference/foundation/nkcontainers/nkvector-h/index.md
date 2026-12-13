# NkVector.h

`#include "NKContainers/Sequential/NkVector.h"`

## Types

- [nkentseu::NkVector](../nkentseu-nkvector/index.md)

## Fonctions

### NkSwap

```cpp
template <typename T, typename Allocator> void NkSwap(NkVector<T, Allocator> &lhs, NkVector<T, Allocator> &rhs) NKENTSEU_NOEXCEPT
```

Échange le contenu de deux vecteurs via leur méthode membre Swap

### operator==

```cpp
template <typename T, typename Allocator> bool operator==(const NkVector<T, Allocator> &lhs, const NkVector<T, Allocator> &rhs)
```

Compare l'égalité élément par élément de deux vecteurs

### operator!=

```cpp
template <typename T, typename Allocator> bool operator!=(const NkVector<T, Allocator> &lhs, const NkVector<T, Allocator> &rhs)
```

Compare la non-égalité de deux vecteurs (négation de operator==)

