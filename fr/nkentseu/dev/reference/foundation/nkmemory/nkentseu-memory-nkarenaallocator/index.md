# nkentseu::memory::NkArenaAllocator

Allocateur arena avec support de markers pour libération partielle

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkArenaAllocator

```cpp
explicit NkArenaAllocator(SizeType capacityBytes, NkAllocator *backingAllocator = nullptr)
```



### ~NkArenaAllocator

```cpp
~NkArenaAllocator() override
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



### CreateMarker

```cpp
[[nodiscard]] Marker CreateMarker() const noexcept
```

Capture l'état courant pour libération future

### FreeToMarker

```cpp
void FreeToMarker(Marker marker) noexcept
```

Libère toutes les allocations après le marker

## Descriptions des types membres

### Marker

```cpp
using Marker = SizeType
```


