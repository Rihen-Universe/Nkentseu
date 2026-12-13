# nkentseu::memory::NkSharedControlBlock

Implémentation concrète du bloc de contrôle pour un type T

`#include "NKMemory/NkSharedPtr.h"`

## Hiérarchie

- Classes de base : NkSharedControlBlockBase
- Classes dérivées : aucune

## Membres

### NkSharedControlBlock

```cpp
NkSharedControlBlock(T *ptr, NkAllocator *allocator, nk_bool useAllocatorForObject) noexcept
```

Constructeur avec paramètres de gestion mémoire
