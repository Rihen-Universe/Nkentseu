# nkentseu::memory::NkVirtualAllocator

Allocator for low-level memory mappings (mmap/VirtualAlloc)

`#include "NKMemory/NkAllocator.h"`

## Hierarchy

- Base classes : NkAllocator
- Derived classes : none

## Members

### NkVirtualAllocator

```cpp
NkVirtualAllocator() noexcept
```



### ~NkVirtualAllocator

```cpp
~NkVirtualAllocator() override
```



### Allocate

```cpp
Pointer Allocate(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```



### Reallocate

```cpp
Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Calloc

```cpp
Pointer Calloc(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### AllocateVirtual

```cpp
[[nodiscard]] Pointer AllocateVirtual(SizeType size, const nk_char *tag = "VirtualAllocation") noexcept
```

Allocates virtual memory with explicit flags

### FreeVirtual

```cpp
void FreeVirtual(Pointer ptr) noexcept
```

Frees a region allocated through AllocateVirtual

### flags

```cpp
NkMemoryFlag flags
```

Flags active for the next virtual allocations
