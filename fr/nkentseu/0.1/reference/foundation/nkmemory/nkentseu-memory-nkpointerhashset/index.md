# nkentseu::memory::NkPointerHashSet

HashSet optimisé pour clés de type pointeur (const void*)

`#include "NKMemory/NkHash.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkPointerHashSet

```cpp
explicit NkPointerHashSet(NkAllocator *allocator = nullptr) noexcept
```

Constructeur avec allocateur optionnel

### ~NkPointerHashSet

```cpp
~NkPointerHashSet()
```

Destructeur : appelle Shutdown() pour libérer la mémoire

### NkPointerHashSet

```cpp
NkPointerHashSet(const NkPointerHashSet &) = delete
```



### operator=

```cpp
NkPointerHashSet &operator=(const NkPointerHashSet &) = delete
```



### Initialize

```cpp
nk_bool Initialize(nk_size initialCapacity = 64u, NkAllocator *allocator = nullptr) noexcept
```

Alloue et initialise la table de hachage

### Shutdown

```cpp
void Shutdown() noexcept
```

Libère toute la mémoire interne et réinitialise l'état

### Reserve

```cpp
nk_bool Reserve(nk_size requestedCapacity) noexcept
```

Réserve de la capacité pour au moins N éléments sans rehash

### Clear

```cpp
void Clear() noexcept
```

Supprime toutes les entrées mais conserve la capacité allouée

### Insert

```cpp
nk_bool Insert(const void *key) noexcept
```

Insère une clé dans le set (ignore les doublons)

### Contains

```cpp
[[nodiscard]] nk_bool Contains(const void *key) const noexcept
```

Teste si une clé est présente dans le set

### Erase

```cpp
nk_bool Erase(const void *key) noexcept
```

Supprime une clé du set (marquage tombstone)

### IsInitialized

```cpp
[[nodiscard]] nk_bool IsInitialized() const noexcept
```

Teste si la structure est initialisée (buffer alloué)

### Size

```cpp
[[nodiscard]] nk_size Size() const noexcept
```

Nombre d'éléments actuellement stockés

### Capacity

```cpp
[[nodiscard]] nk_size Capacity() const noexcept
```

Capacité totale de la table (puissance de 2)

### LoadFactor

```cpp
[[nodiscard]] float LoadFactor() const noexcept
```

Ratio d'occupation actuel : Size() / Capacity()
