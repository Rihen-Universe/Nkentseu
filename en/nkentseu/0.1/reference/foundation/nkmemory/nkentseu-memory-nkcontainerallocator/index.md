# nkentseu::memory::NkContainerAllocator

High-performance allocator for containers and small frequent allocations

`#include "NKMemory/NkContainerAllocator.h"`

- Inherits : NkAllocator

## Method descriptions

### NkContainerAllocator

```cpp
explicit NkContainerAllocator(NkAllocator *backingAllocator = nullptr, nk_size pageSize = 64u * 1024u, const nk_char *name = "NkContainerAllocator")
```

Constructor with configuration parameters

### ~NkContainerAllocator

```cpp
~NkContainerAllocator() override
```

Destructor: frees all the resources and unregisters the instance

### NkContainerAllocator

```cpp
NkContainerAllocator(const NkContainerAllocator &) = delete
```



### operator=

```cpp
NkContainerAllocator &operator=(const NkContainerAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Allocates memory by size class and through the TLS cache

### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```

Frees memory previously allocated through this allocator

### Reallocate

```cpp
Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Resizes an existing memory block

### Calloc

```cpp
Pointer Calloc(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Allocates a memory block and fills it with zeros

### Name

```cpp
const nk_char *Name() const noexcept override
```

Returns the name of the allocator (inherited from NkAllocator)

### Reset

```cpp
void Reset() noexcept override
```

Resets the allocator: frees all the pages and invalidates the TLS caches

### GetStats

```cpp
[[nodiscard]] NkStats GetStats() const noexcept
```

Gets a thread-safe snapshot of the global statistics

## Constant descriptions

### NK_CONTAINER_CLASS_COUNT

```cpp
static constexpr nk_uint32 NK_CONTAINER_CLASS_COUNT = 13u
```

Number of size classes for small allocations (16B to 2048B)

### NK_CONTAINER_LARGE_CLASS

```cpp
static constexpr nk_uint32 NK_CONTAINER_LARGE_CLASS = 0xFFFFFFFFu
```

Sentinel value that marks a large allocation (>2KB)

### NK_CONTAINER_SMALL_ALIGNMENT

```cpp
static constexpr nk_size NK_CONTAINER_SMALL_ALIGNMENT = 16u
```

Default alignment for small allocations (SIMD compatibility)

### NK_CONTAINER_TLS_CACHE_LIMIT

```cpp
static constexpr nk_size NK_CONTAINER_TLS_CACHE_LIMIT = 32u
```

Upper limit of the TLS cache: maximum number of slots cached per thread

### NK_CONTAINER_TLS_CACHE_RETAIN

```cpp
static constexpr nk_size NK_CONTAINER_TLS_CACHE_RETAIN = 8u
```

Number of slots kept in the TLS cache after a partial flush

## Member type descriptions

### NkStats

```cpp
using NkStats = NkContainerAllocatorStats
```

Alias of the statistics structure (compatibility with existing code)
