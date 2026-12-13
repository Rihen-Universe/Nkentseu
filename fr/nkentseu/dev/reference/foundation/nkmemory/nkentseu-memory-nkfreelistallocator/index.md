# nkentseu::memory::NkFreeListAllocator

Allocateur généraliste avec free-list et coalescing

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Tutoriels

- NKMemory : la mémoire, ses propriétaires et ses allocateurs

## Descriptions des méthodes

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


