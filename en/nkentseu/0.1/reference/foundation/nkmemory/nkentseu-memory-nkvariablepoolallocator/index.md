# nkentseu::memory::NkVariablePoolAllocator

Pool allocator for allocations of various sizes

`#include "NKMemory/NkPoolAllocator.h"`

## Hierarchy

- Base classes : NkAllocator
- Derived classes : none

## Members

### NkVariablePoolAllocator

```cpp
explicit NkVariablePoolAllocator(const nk_char *name = "NkVariablePoolAllocator")
```

Constructor with an optional name for debugging

### ~NkVariablePoolAllocator

```cpp
~NkVariablePoolAllocator() override = default
```

Destructor: calls Reset() to free all the pending allocations

### NkVariablePoolAllocator

```cpp
NkVariablePoolAllocator(const NkVariablePoolAllocator &) = delete
```



### operator=

```cpp
NkVariablePoolAllocator &operator=(const NkVariablePoolAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Allocates a block of variable size with an alignment

### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```

Frees a block previously allocated through this pool

### Reset

```cpp
void Reset() noexcept override
```

Frees all the active allocations in a single pass

### GetLiveBytes

```cpp
[[nodiscard]] nk_size GetLiveBytes() const noexcept
```

Returns the total number of bytes currently allocated

### GetLiveAllocations

```cpp
[[nodiscard]] nk_size GetLiveAllocations() const noexcept
```

Returns the number of allocations currently active

### Owns

```cpp
[[nodiscard]] bool Owns(Pointer ptr) const noexcept
```

Tests whether a pointer belongs to this pool
