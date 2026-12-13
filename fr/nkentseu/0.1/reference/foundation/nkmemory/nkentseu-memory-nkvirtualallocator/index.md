# nkentseu::memory::NkVirtualAllocator

Allocateur pour mappings mémoire bas niveau (mmap/VirtualAlloc)

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Descriptions des propriétés

### flags

```cpp
NkMemoryFlag flags
```

Flags actifs pour les prochaines allocations virtuelles

## Descriptions des méthodes

### NkVirtualAllocator

```cpp
NkVirtualAllocator() noexcept
```



### ~NkVirtualAllocator

```cpp
~NkVirtualAllocator() override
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



### AllocateVirtual

```cpp
[[nodiscard]] Pointer AllocateVirtual(SizeType size, const nk_char *tag = "VirtualAllocation") noexcept
```

Alloue de la mémoire virtuelle avec flags explicites

### FreeVirtual

```cpp
void FreeVirtual(Pointer ptr) noexcept
```

Libère une région allouée via AllocateVirtual
