# nkentseu::memory::NkLinearAllocator

Linear allocator (bump pointer) for sequential allocations

`#include "NKMemory/NkAllocator.h"`

- Inherits : NkAllocator

## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Method descriptions

### NkLinearAllocator

```cpp
explicit NkLinearAllocator(SizeType capacityBytes, NkAllocator *backingAllocator = nullptr)
```

Constructor with a pre-allocated buffer

### ~NkLinearAllocator

```cpp
~NkLinearAllocator() override
```



### Allocate

```cpp
Pointer Allocate(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```



### Deallocate

```cpp
void Deallocate(Pointer ptr, SizeType size) override
```



### Reallocate

```cpp
Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Calloc

```cpp
Pointer Calloc(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Name

```cpp
const nk_char *Name() const noexcept override
```



### Reset

```cpp
void Reset() noexcept override
```



### Capacity

```cpp
[[nodiscard]] SizeType Capacity() const noexcept
```

Total capacity of the buffer in bytes

### Used

```cpp
[[nodiscard]] SizeType Used() const noexcept
```

Bytes currently used

### Available

```cpp
[[nodiscard]] SizeType Available() const noexcept
```

Bytes still available
