# nkentseu::memory::NkVariablePoolAllocator

Allocateur pool pour allocations de tailles variées

`#include "NKMemory/NkPoolAllocator.h"`

## Hiérarchie

- Classes de base : NkAllocator
- Classes dérivées : aucune

## Membres

### NkVariablePoolAllocator

```cpp
explicit NkVariablePoolAllocator(const nk_char *name = "NkVariablePoolAllocator")
```

Constructeur avec nom optionnel pour debugging

### ~NkVariablePoolAllocator

```cpp
~NkVariablePoolAllocator() override = default
```

Destructeur : appelle Reset() pour libérer toutes les allocations pendantes

### NkVariablePoolAllocator

```cpp
NkVariablePoolAllocator(const NkVariablePoolAllocator &) = delete
```



### operator=

```cpp
NkVariablePoolAllocator &operator=(const NkVariablePoolAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Alloue un bloc de taille variable avec alignement

### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```

Libère un bloc précédemment alloué via ce pool

### Reset

```cpp
void Reset() noexcept override
```

Libère toutes les allocations actives en un seul parcours

### GetLiveBytes

```cpp
[[nodiscard]] nk_size GetLiveBytes() const noexcept
```

Retourne le nombre total d'octets actuellement alloués

### GetLiveAllocations

```cpp
[[nodiscard]] nk_size GetLiveAllocations() const noexcept
```

Retourne le nombre d'allocations actuellement actives

### Owns

```cpp
[[nodiscard]] bool Owns(Pointer ptr) const noexcept
```

Teste si un pointeur appartient à ce pool
