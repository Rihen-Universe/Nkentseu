# nkentseu::memory::NkTypedPool

Type-safe wrapper of NkFixedPoolAllocator with automatic C++ handling

`#include "NKMemory/NkPoolAllocatorTyped.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### PoolType

```cpp
using PoolType = NkFixedPoolAllocator<BlockSize, NumBlocks>
```



### ElementType

```cpp
using ElementType = T
```



### Pointer

```cpp
using Pointer = T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```



### NkTypedPool

```cpp
explicit NkTypedPool(const nk_char *name = "NkTypedPool")
```

Constructor with an optional name for the underlying pool

### NkTypedPool

```cpp
NkTypedPool(const NkTypedPool &) = delete
```



### operator=

```cpp
NkTypedPool &operator=(const NkTypedPool &) = delete
```



### New

```cpp
template <typename... Args> [[nodiscard]] Pointer New(Args &&...args)
```

Allocates and constructs an object of type T with arguments

### Delete

```cpp
void Delete(Pointer ptr) noexcept
```

Destroys and frees an object previously created through New()

### Reset

```cpp
void Reset() noexcept
```

Resets the pool: all the blocks become free again

### GetNumFreeBlocks

```cpp
[[nodiscard]] nk_size GetNumFreeBlocks() const noexcept
```

Returns the number of blocks that are currently free (delegates to the pool)

### GetNumBlocks

```cpp
[[nodiscard]] static constexpr nk_size GetNumBlocks() noexcept
```

Returns the total number of blocks (template constant)

### GetBlockSize

```cpp
[[nodiscard]] static constexpr nk_size GetBlockSize() noexcept
```

Returns the size of each block (template constant)

### Owns

```cpp
[[nodiscard]] bool Owns(ConstPointer ptr) const noexcept
```

Tests whether a pointer belongs to this typed pool

### GetUsage

```cpp
[[nodiscard]] float32 GetUsage() const noexcept
```

Computes the usage ratio of the pool [0.0 - 1.0]
