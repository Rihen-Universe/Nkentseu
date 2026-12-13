# nkentseu::memory::NkContainerAllocator

Allocateur haute performance pour conteneurs et petites allocations fréquentes

`#include "NKMemory/NkContainerAllocator.h"`

- Hérite de : NkAllocator

## Descriptions des méthodes

### NkContainerAllocator

```cpp
explicit NkContainerAllocator(NkAllocator *backingAllocator = nullptr, nk_size pageSize = 64u * 1024u, const nk_char *name = "NkContainerAllocator")
```

Constructeur avec paramètres de configuration

### ~NkContainerAllocator

```cpp
~NkContainerAllocator() override
```

Destructeur : libère toutes les ressources et désenregistre l'instance

### NkContainerAllocator

```cpp
NkContainerAllocator(const NkContainerAllocator &) = delete
```



### operator=

```cpp
NkContainerAllocator &operator=(const NkContainerAllocator &) = delete
```



### Allocate

```cpp
Pointer Allocate(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Alloue de la mémoire avec dispatch par size class et cache TLS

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

### Calloc

```cpp
Pointer Calloc(SizeType size, SizeType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```

Alloue et zero-initialise un bloc mémoire

### Name

```cpp
const nk_char *Name() const noexcept override
```

Retourne le nom de l'allocateur (hérité de NkAllocator)

### Reset

```cpp
void Reset() noexcept override
```

Réinitialise l'allocateur : libère toutes les pages et invalide les caches TLS

### GetStats

```cpp
[[nodiscard]] NkStats GetStats() const noexcept
```

Obtient un snapshot thread-safe des statistiques globales

## Descriptions des constantes

### NK_CONTAINER_CLASS_COUNT

```cpp
static constexpr nk_uint32 NK_CONTAINER_CLASS_COUNT = 13u
```

Nombre de size classes pour petites allocations (16B à 2048B)

### NK_CONTAINER_LARGE_CLASS

```cpp
static constexpr nk_uint32 NK_CONTAINER_LARGE_CLASS = 0xFFFFFFFFu
```

Valeur sentinel pour indiquer une allocation large (>2KB)

### NK_CONTAINER_SMALL_ALIGNMENT

```cpp
static constexpr nk_size NK_CONTAINER_SMALL_ALIGNMENT = 16u
```

Alignement par défaut pour les petites allocations (compatibilité SIMD)

### NK_CONTAINER_TLS_CACHE_LIMIT

```cpp
static constexpr nk_size NK_CONTAINER_TLS_CACHE_LIMIT = 32u
```

Limite supérieure du cache TLS : nombre max de slots mis en cache par thread

### NK_CONTAINER_TLS_CACHE_RETAIN

```cpp
static constexpr nk_size NK_CONTAINER_TLS_CACHE_RETAIN = 8u
```

Nombre de slots conservés dans le cache TLS après flush partiel

## Descriptions des types membres

### NkStats

```cpp
using NkStats = NkContainerAllocatorStats
```

Alias pour la structure de stats (compatibilité avec code existant)
