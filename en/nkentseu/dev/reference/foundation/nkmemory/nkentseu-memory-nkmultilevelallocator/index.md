# nkentseu::memory::NkMultiLevelAllocator

Multi-level allocator with smart dispatch by size

`#include "NKMemory/NkMultiLevelAllocator.h"`

- Inherits : NkAllocator

## Method descriptions

### NkMultiLevelAllocator

```cpp
NkMultiLevelAllocator() noexcept
```

Constructor: initializes the internal pools

### ~NkMultiLevelAllocator

```cpp
~NkMultiLevelAllocator() override
```

Destructor: frees the internal pools

### NkMultiLevelAllocator

```cpp
NkMultiLevelAllocator(const NkMultiLevelAllocator &) = delete
```



### operator=

```cpp
NkMultiLevelAllocator &operator=(const NkMultiLevelAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Allocates memory with automatic dispatch by size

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

### Reset

```cpp
void Reset() noexcept override
```

Resets all the internal pools (except the LARGE allocations)

### GetStats

```cpp
[[nodiscard]] NkMultiLevelAllocatorStats GetStats() const noexcept
```

Gets a thread-safe snapshot of the global statistics

### DumpStats

```cpp
void DumpStats() const noexcept
```

Formatted dump of the statistics for debugging

## Enumeration descriptions

### NkAllocTier

```cpp
enum class NkAllocTier : nk_uint8
```

Identifier of the allocation tier used for dispatch

## Constant descriptions

### TINY_SIZE

```cpp
static constexpr nk_size TINY_SIZE = 64
```

Maximum size of the TINY tier (1-64 bytes)

### TINY_COUNT

```cpp
static constexpr nk_size TINY_COUNT = 4096
```

Number of blocks in the TINY pool

### SMALL_SIZE

```cpp
static constexpr nk_size SMALL_SIZE = 1024
```

Maximum size of the SMALL tier (65-1024 bytes)

### SMALL_COUNT

```cpp
static constexpr nk_size SMALL_COUNT = 1024
```

Number of blocks in the SMALL pool

### MEDIUM_THRESHOLD

```cpp
static constexpr nk_size MEDIUM_THRESHOLD = 1 * 1024 * 1024
```

Upper threshold of the MEDIUM tier (1KB-1MB)
