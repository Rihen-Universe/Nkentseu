# nkentseu::memory::NkPoolAllocator

Allocateur de pool à blocs fixes de taille identique

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkPoolAllocator

```cpp
NkPoolAllocator(SizeType blockSize, SizeType blockCount, NkAllocator *backingAllocator = nullptr)
```

Constructeur avec paramètres de pool

### ~NkPoolAllocator

```cpp
~NkPoolAllocator() override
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



### BlockSize

```cpp
[[nodiscard]] SizeType BlockSize() const noexcept
```



### BlockCount

```cpp
[[nodiscard]] SizeType BlockCount() const noexcept
```


