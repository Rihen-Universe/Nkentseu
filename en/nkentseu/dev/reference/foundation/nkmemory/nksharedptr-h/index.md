# NkSharedPtr.h

`#include "NKMemory/NkSharedPtr.h"`

## Types

- [nkentseu::memory::NkSharedControlBlockBase](../nkentseu-memory-nksharedcontrolblockbase/index.md)
- [nkentseu::memory::NkSharedControlBlock](../nkentseu-memory-nksharedcontrolblock/index.md)
- [nkentseu::memory::NkPointeurConvertible](../nkentseu-memory-nkpointeurconvertible/index.md)
- [nkentseu::memory::NkSharedPtr](../nkentseu-memory-nksharedptr/index.md)
- [nkentseu::memory::NkWeakPtr](../nkentseu-memory-nkweakptr/index.md)

## Functions

### NkMakeShared

```cpp
template <typename T, typename... Args> [[nodiscard]] NkSharedPtr<T> NkMakeShared(Args &&...args)
```

Creates a NkSharedPtr<T> with in-place construction

### NkMakeSharedWithAllocator

```cpp
template <typename T, typename... Args> [[nodiscard]] NkSharedPtr<T> NkMakeSharedWithAllocator(NkAllocator &allocator, Args &&...args)
```

Creates a NkSharedPtr<T> with a custom allocator

