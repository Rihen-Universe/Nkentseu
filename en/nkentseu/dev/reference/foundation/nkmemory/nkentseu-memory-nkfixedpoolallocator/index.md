# nkentseu::memory::NkFixedPoolAllocator

Very fast pool allocator for fixed-size blocks

`#include "NKMemory/NkPoolAllocator.h"`

## Hierarchy

- Base classes : NkAllocator
- Derived classes : none

## Members

### NkFixedPoolAllocator

```cpp
explicit NkFixedPoolAllocator(const nk_char *name = "NkFixedPoolAllocator")
```

Constructor with an optional name for debugging

### ~NkFixedPoolAllocator

```cpp
~NkFixedPoolAllocator() override
```

Destructor: frees the memory of the pool through ::operator delete

### NkFixedPoolAllocator

```cpp
NkFixedPoolAllocator(const NkFixedPoolAllocator &) = delete
```



### operator=

```cpp
NkFixedPoolAllocator &operator=(const NkFixedPoolAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Allocates a block from the pool (O(1))

### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```

Gives a block back to the pool (O(1))

### Reset

```cpp
void Reset() noexcept override
```

Resets the pool: all the blocks become free again

### GetNumFreeBlocks

```cpp
[[nodiscard]] nk_size GetNumFreeBlocks() const noexcept
```

Returns the number of blocks that are currently free

### GetNumBlocks

```cpp
[[nodiscard]] static constexpr nk_size GetNumBlocks() noexcept
```

Returns the total number of blocks in the pool (template constant)

### GetBlockSize

```cpp
[[nodiscard]] static constexpr nk_size GetBlockSize() noexcept
```

Returns the size of each block (template constant)

### Owns

```cpp
[[nodiscard]] bool Owns(Pointer ptr) const noexcept
```

Tests whether a pointer belongs to this pool

### GetUsage

```cpp
[[nodiscard]] float32 GetUsage() const noexcept
```

Computes the usage ratio of the pool [0.0 - 1.0]
