# nkentseu::memory::NkMultiLevelAllocator

Allocateur multi-niveaux avec dispatch intelligent par taille

`#include "NKMemory/NkMultiLevelAllocator.h"`

- Hérite de : NkAllocator

## Descriptions des méthodes

### NkMultiLevelAllocator

```cpp
NkMultiLevelAllocator() noexcept
```

Constructeur : initialise les pools internes

### ~NkMultiLevelAllocator

```cpp
~NkMultiLevelAllocator() override
```

Destructeur : libère les pools internes

### NkMultiLevelAllocator

```cpp
NkMultiLevelAllocator(const NkMultiLevelAllocator &) = delete
```



### operator=

```cpp
NkMultiLevelAllocator &operator=(const NkMultiLevelAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Alloue de la mémoire avec dispatch automatique par taille

### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```

Libère de la mémoire précédemment allouée via cet allocateur

### Reallocate

```cpp
Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Redimensionne un bloc mémoire existant

### Reset

```cpp
void Reset() noexcept override
```

Réinitialise tous les pools internes (sauf allocations LARGE)

### GetStats

```cpp
[[nodiscard]] NkMultiLevelAllocatorStats GetStats() const noexcept
```

Obtient un snapshot thread-safe des statistiques globales

### DumpStats

```cpp
void DumpStats() const noexcept
```

Dump formaté des statistiques pour debugging

## Descriptions des énumérations

### NkAllocTier

```cpp
enum class NkAllocTier : nk_uint8
```

Identifiant du tier d'allocation pour dispatch

## Descriptions des constantes

### TINY_SIZE

```cpp
static constexpr nk_size TINY_SIZE = 64
```

Taille maximale du tier TINY (1-64 bytes)

### TINY_COUNT

```cpp
static constexpr nk_size TINY_COUNT = 4096
```

Nombre de blocs dans le pool TINY

### SMALL_SIZE

```cpp
static constexpr nk_size SMALL_SIZE = 1024
```

Taille maximale du tier SMALL (65-1024 bytes)

### SMALL_COUNT

```cpp
static constexpr nk_size SMALL_COUNT = 1024
```

Nombre de blocs dans le pool SMALL

### MEDIUM_THRESHOLD

```cpp
static constexpr nk_size MEDIUM_THRESHOLD = 1 * 1024 * 1024
```

Seuil supérieur du tier MEDIUM (1KB-1MB)
