# nkentseu::memory::NkFreeListAllocator

General-purpose allocator with a free list and coalescing

`#include "NKMemory/NkAllocator.h"`

- Inherits : NkAllocator

## Tutorials

- NKMemory: memory, its owners and its allocators

## Method descriptions

### NkFreeListAllocator

```cpp
explicit NkFreeListAllocator(SizeType capacityBytes, NkAllocator *backingAllocator = nullptr)
```



### ~NkFreeListAllocator

```cpp
~NkFreeListAllocator() override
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


