# nkentseu::memory::NkStackAllocator

Allocateur LIFO avec deallocation du dernier bloc uniquement

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Tutoriels

- NKMemory : la mémoire, ses propriétaires et ses allocateurs

## Descriptions des méthodes

### NkStackAllocator

```cpp
explicit NkStackAllocator(SizeType capacityBytes, NkAllocator *backingAllocator = nullptr)
```



### ~NkStackAllocator

```cpp
~NkStackAllocator() override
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



### Used

```cpp
[[nodiscard]] SizeType Used() const noexcept
```


