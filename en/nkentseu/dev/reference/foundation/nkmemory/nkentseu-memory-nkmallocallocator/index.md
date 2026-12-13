# nkentseu::memory::NkMallocAllocator

Allocator that uses malloc/free with platform alignment

`#include "NKMemory/NkAllocator.h"`

- Inherits : NkAllocator

## Tutorials

- NKMemory: memory, its owners and its allocators

## Method descriptions

### NkMallocAllocator

```cpp
NkMallocAllocator() noexcept
```



### ~NkMallocAllocator

```cpp
~NkMallocAllocator() override = default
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


