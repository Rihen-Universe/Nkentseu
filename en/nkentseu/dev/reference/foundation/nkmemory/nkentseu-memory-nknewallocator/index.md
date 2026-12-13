# nkentseu::memory::NkNewAllocator

Allocator that uses operator new/delete with alignment

`#include "NKMemory/NkAllocator.h"`

- Inherits : NkAllocator

## Tutorials

- NKMemory: memory, its owners and its allocators

## Method descriptions

### NkNewAllocator

```cpp
NkNewAllocator() noexcept
```



### ~NkNewAllocator

```cpp
~NkNewAllocator() override = default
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


