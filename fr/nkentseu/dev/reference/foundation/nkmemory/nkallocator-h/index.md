# NkAllocator.h

`#include "NKMemory/NkAllocator.h"`

## Types

- [nkentseu::memory::NkMemoryFlag](../nkentseu-memory-nkmemoryflag/index.md)
- [nkentseu::memory::NkAllocatorBase](../nkentseu-memory-nkallocatorbase/index.md)
- [nkentseu::memory::NkAllocator](../nkentseu-memory-nkallocator/index.md)
- [nkentseu::memory::NkNewAllocator](../nkentseu-memory-nknewallocator/index.md)
- [nkentseu::memory::NkMallocAllocator](../nkentseu-memory-nkmallocallocator/index.md)
- [nkentseu::memory::NkVirtualAllocator](../nkentseu-memory-nkvirtualallocator/index.md)
- [nkentseu::memory::NkLinearAllocator](../nkentseu-memory-nklinearallocator/index.md)
- [nkentseu::memory::NkArenaAllocator](../nkentseu-memory-nkarenaallocator/index.md)
- [nkentseu::memory::NkStackAllocator](../nkentseu-memory-nkstackallocator/index.md)
- [nkentseu::memory::NkPoolAllocator](../nkentseu-memory-nkpoolallocator/index.md)
- [nkentseu::memory::NkFreeListAllocator](../nkentseu-memory-nkfreelistallocator/index.md)
- [nkentseu::memory::NkBuddyAllocator](../nkentseu-memory-nkbuddyallocator/index.md)

## Fonctions

### operator|

```cpp
constexpr NkMemoryFlag operator|(NkMemoryFlag a, NkMemoryFlag b) noexcept
```



### operator&

```cpp
constexpr NkMemoryFlag operator&(NkMemoryFlag a, NkMemoryFlag b) noexcept
```



### operator|=

```cpp
constexpr NkMemoryFlag &operator|=(NkMemoryFlag &a, NkMemoryFlag b) noexcept
```



### NkGetDefaultAllocator

```cpp
NkAllocator &NkGetDefaultAllocator() noexcept
```

Retourne l'allocateur par défaut pour le module mémoire

### NkGetMallocAllocator

```cpp
NkAllocator &NkGetMallocAllocator() noexcept
```

Retourne l'instance globale de NkMallocAllocator

### NkGetNewAllocator

```cpp
NkAllocator &NkGetNewAllocator() noexcept
```

Retourne l'instance globale de NkNewAllocator

### NkGetVirtualAllocator

```cpp
NkAllocator &NkGetVirtualAllocator() noexcept
```

Retourne l'instance globale de NkVirtualAllocator

### NkSetDefaultAllocator

```cpp
void NkSetDefaultAllocator(NkAllocator *allocator) noexcept
```

Définit l'allocateur par défaut pour les appels globaux

### NkAlloc

```cpp
void *NkAlloc(nk_size size, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Alloue un bloc mémoire via l'allocateur spécifié ou par défaut

### NkAllocZero

```cpp
void *NkAllocZero(nk_size count, nk_size size, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Alloue et zero-initialise count * size octets

### NkRealloc

```cpp
void *NkRealloc(void *ptr, nk_size oldSize, nk_size newSize, NkAllocator *allocator = nullptr, nk_size alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Redimensionne un bloc mémoire existant

### NkFree

```cpp
void NkFree(void *ptr, NkAllocator *allocator = nullptr)
```

Libère un bloc via l'allocateur spécifié ou par défaut

### NkFree

```cpp
void NkFree(void *ptr, nk_size size, NkAllocator *allocator = nullptr)
```

Libère un bloc avec taille connue (pour sized deallocation)

## Alias

### NkIAllocator

```cpp
using NkIAllocator = NkAllocator
```

Alias de compatibilité pour code legacy

## Variables

### NK_MEMORY_DEFAULT_ALIGNMENT

```cpp
inline constexpr nk_size NK_MEMORY_DEFAULT_ALIGNMENT = alignof(std::max_align_t)
```

Alignement mémoire par défaut pour les allocations

