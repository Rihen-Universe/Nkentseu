# NkUniquePtr.h

`#include "NKMemory/NkUniquePtr.h"`

## Types

- [nkentseu::memory::NkDefaultDelete](../nkentseu-memory-nkdefaultdelete/index.md)
- [nkentseu::memory::NkUniquePtr](../nkentseu-memory-nkuniqueptr/index.md)

## Functions

### NkMakeUnique

```cpp
template <typename T, typename... Args> [[nodiscard]] NkUniquePtr<T> NkMakeUnique(Args &&...args)
```

Creates a NkUniquePtr<T> with in-place construction

### NkMakeUniqueWithAllocator

```cpp
template <typename T, typename... Args> [[nodiscard]] NkUniquePtr<T> NkMakeUniqueWithAllocator(NkAllocator &allocator, Args &&...args)
```

Creates a NkUniquePtr<T> with a custom allocator

### NkMakeUniqueArray

```cpp
template <typename T> [[nodiscard]] NkUniquePtr<T[]> NkMakeUniqueArray(nk_size count)
```

Creates a NkUniquePtr<T[]> for an array of objects

### NkMakeUniqueArrayWithAllocator

```cpp
template <typename T> [[nodiscard]] NkUniquePtr<T[]> NkMakeUniqueArrayWithAllocator(NkAllocator &allocator, nk_size count)
```

Creates a NkUniquePtr<T[]> with a custom allocator

