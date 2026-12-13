# nkentseu::memory::NkFixedPoolAllocator

Allocateur pool ultra-rapide pour blocs de taille fixe

`#include "NKMemory/NkPoolAllocator.h"`

## Hiérarchie

- Classes de base : NkAllocator
- Classes dérivées : aucune

## Membres

### NkFixedPoolAllocator

```cpp
explicit NkFixedPoolAllocator(const nk_char *name = "NkFixedPoolAllocator")
```

Constructeur avec nom optionnel pour debugging

### ~NkFixedPoolAllocator

```cpp
~NkFixedPoolAllocator() override
```

Destructeur : libère la mémoire du pool via ::operator delete

### NkFixedPoolAllocator

```cpp
NkFixedPoolAllocator(const NkFixedPoolAllocator &) = delete
```



### operator=

```cpp
NkFixedPoolAllocator &operator=(const NkFixedPoolAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Alloue un bloc depuis le pool (O(1))

### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```

Libère un bloc vers le pool (O(1))

### Reset

```cpp
void Reset() noexcept override
```

Réinitialise le pool : tous les blocs redeviennent libres

### GetNumFreeBlocks

```cpp
[[nodiscard]] nk_size GetNumFreeBlocks() const noexcept
```

Retourne le nombre de blocs actuellement libres

### GetNumBlocks

```cpp
[[nodiscard]] static constexpr nk_size GetNumBlocks() noexcept
```

Retourne le nombre total de blocs dans le pool (constante de template)

### GetBlockSize

```cpp
[[nodiscard]] static constexpr nk_size GetBlockSize() noexcept
```

Retourne la taille de chaque bloc (constante de template)

### Owns

```cpp
[[nodiscard]] bool Owns(Pointer ptr) const noexcept
```

Teste si un pointeur appartient à ce pool

### GetUsage

```cpp
[[nodiscard]] float32 GetUsage() const noexcept
```

Calcule le taux d'utilisation du pool [0.0 - 1.0]
