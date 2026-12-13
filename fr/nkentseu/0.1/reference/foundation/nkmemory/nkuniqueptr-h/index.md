# NkUniquePtr.h

`#include "NKMemory/NkUniquePtr.h"`

## Types

- [nkentseu::memory::NkDefaultDelete](../nkentseu-memory-nkdefaultdelete/index.md)
- [nkentseu::memory::NkUniquePtr](../nkentseu-memory-nkuniqueptr/index.md)

## Fonctions

### NkMakeUnique

```cpp
template <typename T, typename... Args> [[nodiscard]] NkUniquePtr<T> NkMakeUnique(Args &&...args)
```

Crée un NkUniquePtr<T> avec construction in-place

### NkMakeUniqueWithAllocator

```cpp
template <typename T, typename... Args> [[nodiscard]] NkUniquePtr<T> NkMakeUniqueWithAllocator(NkAllocator &allocator, Args &&...args)
```

Crée un NkUniquePtr<T> avec allocateur personnalisé

### NkMakeUniqueArray

```cpp
template <typename T> [[nodiscard]] NkUniquePtr<T[]> NkMakeUniqueArray(nk_size count)
```

Crée un NkUniquePtr<T[]> pour un tableau d'objets

### NkMakeUniqueArrayWithAllocator

```cpp
template <typename T> [[nodiscard]] NkUniquePtr<T[]> NkMakeUniqueArrayWithAllocator(NkAllocator &allocator, nk_size count)
```

Crée un NkUniquePtr<T[]> avec allocateur personnalisé

