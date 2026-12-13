# nkentseu::memory::NkTypedPool

Wrapper type-safe pour NkFixedPoolAllocator avec gestion C++ automatique

`#include "NKMemory/NkPoolAllocatorTyped.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### PoolType

```cpp
using PoolType = NkFixedPoolAllocator<BlockSize, NumBlocks>
```



### ElementType

```cpp
using ElementType = T
```



### Pointer

```cpp
using Pointer = T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```



### NkTypedPool

```cpp
explicit NkTypedPool(const nk_char *name = "NkTypedPool")
```

Constructeur avec nom optionnel pour le pool sous-jacent

### NkTypedPool

```cpp
NkTypedPool(const NkTypedPool &) = delete
```



### operator=

```cpp
NkTypedPool &operator=(const NkTypedPool &) = delete
```



### New

```cpp
template <typename... Args> [[nodiscard]] Pointer New(Args &&...args)
```

Alloue et construit un objet de type T avec arguments

### Delete

```cpp
void Delete(Pointer ptr) noexcept
```

Détruit et libère un objet précédemment créé via New()

### Reset

```cpp
void Reset() noexcept
```

Réinitialise le pool : tous les blocs redeviennent libres

### GetNumFreeBlocks

```cpp
[[nodiscard]] nk_size GetNumFreeBlocks() const noexcept
```

Retourne le nombre de blocs actuellement libres (délègue au pool)

### GetNumBlocks

```cpp
[[nodiscard]] static constexpr nk_size GetNumBlocks() noexcept
```

Retourne le nombre total de blocs (constante de template)

### GetBlockSize

```cpp
[[nodiscard]] static constexpr nk_size GetBlockSize() noexcept
```

Retourne la taille de chaque bloc (constante de template)

### Owns

```cpp
[[nodiscard]] bool Owns(ConstPointer ptr) const noexcept
```

Teste si un pointeur appartient à ce pool typé

### GetUsage

```cpp
[[nodiscard]] float32 GetUsage() const noexcept
```

Calcule le taux d'utilisation du pool [0.0 - 1.0]
