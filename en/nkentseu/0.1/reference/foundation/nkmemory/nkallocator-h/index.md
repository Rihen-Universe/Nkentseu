# NkAllocator.h

`#include "NKMemory/NkAllocator.h"`

## Types

- [nkentseu::memory::NkMemoryFlag](../nkentseu-memory-nkmemoryflag/index.md)
- [nkentseu::memory::NkAllocatorBase](../nkentseu-memory-nkallocatorbase/index.md)
- [nkentseu::memory::NkAllocator](../nkentseu-memory-nkallocator/index.md)
- [nkentseu::memory::NkNewAllocator](../nkentseu-memory-nknewallocator/index.md)
- [nkentseu::memory::NkMallocAllocator](../nkentseu-memory-nkmallocallocator/index.md)
- [nkentseu::memory::NkVirtualAllocator](../nkentseu-memory-nkvirtualallocator/index.md)
- [nkentseu::memory::NkLinearAllocator](../nkentseu-memory-nklinearallocator/index.md)
- [nkentseu::memory::NkArenaAllocator](../nkentseu-memory-nkarenaallocator/index.md)
- [nkentseu::memory::NkStackAllocator](../nkentseu-memory-nkstackallocator/index.md)
- [nkentseu::memory::NkPoolAllocator](../nkentseu-memory-nkpoolallocator/index.md)
- [nkentseu::memory::NkFreeListAllocator](../nkentseu-memory-nkfreelistallocator/index.md)
- [nkentseu::memory::NkBuddyAllocator](../nkentseu-memory-nkbuddyallocator/index.md)

## Functions

### operator|

```cpp
constexpr NkMemoryFlag operator|(NkMemoryFlag a, NkMemoryFlag b) noexcept
```



### operator&

```cpp
constexpr NkMemoryFlag operator&(NkMemoryFlag a, NkMemoryFlag b) noexcept
```



### operator|=

```cpp
constexpr NkMemoryFlag &operator|=(NkMemoryFlag &a, NkMemoryFlag b) noexcept
```



### NkGetDefaultAllocator

```cpp
NkAllocator &NkGetDefaultAllocator() noexcept
```

Returns the default allocator of the memory module

### NkGetMallocAllocator

```cpp
NkAllocator &NkGetMallocAllocator() noexcept
```

Returns the global instance of NkMallocAllocator

### NkGetNewAllocator

```cpp
NkAllocator &NkGetNewAllocator() noexcept
```

Returns the global instance of NkNewAllocator

### NkGetVirtualAllocator

```cpp
NkAllocator &NkGetVirtualAllocator() noexcept
```

Returns the global instance of NkVirtualAllocator

### NkSetDefaultAllocator

```cpp
void NkSetDefaultAllocator(NkAllocator *allocator) noexcept
```

Sets the default allocator for global calls

### NkAlloc

```cpp
void *NkAlloc(nk_size size, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Allocates a memory block through the given allocator or the default one

### NkAllocZero

```cpp
void *NkAllocZero(nk_size count, nk_size size, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Allocates count * size bytes and fills them with zeros

### NkRealloc

```cpp
void *NkRealloc(void *ptr, nk_size oldSize, nk_size newSize, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Resizes an existing memory block

### NkFree

```cpp
void NkFree(void *ptr, NkAllocator *allocator = nullptr)
```

Frees a block through the given allocator or the default one

### NkFree

```cpp
void NkFree(void *ptr, nk_size size, NkAllocator *allocator = nullptr)
```

Frees a block whose size is known (for sized deallocation)

## Aliases

### NkIAllocator

```cpp
using NkIAllocator = NkAllocator
```

Compatibility alias for legacy code

## Variables

### NK_MEMORY_DEFAULT_ALIGNMENT

```cpp
inline constexpr nk_size NK_MEMORY_DEFAULT_ALIGNMENT = alignof(std::max_align_t)
```

Default memory alignment for allocations

