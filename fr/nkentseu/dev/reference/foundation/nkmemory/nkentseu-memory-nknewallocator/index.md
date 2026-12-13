# nkentseu::memory::NkNewAllocator

Allocateur utilisant operator new/delete avec alignement

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Tutoriels

- NKMemory : la mémoire, ses propriétaires et ses allocateurs

## Descriptions des méthodes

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


