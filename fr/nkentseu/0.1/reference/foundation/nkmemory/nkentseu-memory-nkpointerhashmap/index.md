# nkentseu::memory::NkPointerHashMap

HashMap optimisé pour clés/valeurs de type pointeur (void* → void*)

`#include "NKMemory/NkHash.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkEntry

```cpp
struct NkEntry
```

Paire clé/valeur stockée dans la hash table

### NkPointerHashMap

```cpp
explicit NkPointerHashMap(NkAllocator *allocator = nullptr) noexcept
```



### ~NkPointerHashMap

```cpp
~NkPointerHashMap()
```



### NkPointerHashMap

```cpp
NkPointerHashMap(const NkPointerHashMap &) = delete
```



### operator=

```cpp
NkPointerHashMap &operator=(const NkPointerHashMap &) = delete
```



### Initialize

```cpp
nk_bool Initialize(nk_size initialCapacity = 64u, NkAllocator *allocator = nullptr) noexcept
```



### Shutdown

```cpp
void Shutdown() noexcept
```



### Reserve

```cpp
nk_bool Reserve(nk_size requestedCapacity) noexcept
```



### Clear

```cpp
void Clear() noexcept
```



### Insert

```cpp
nk_bool Insert(const void *key, void *value) noexcept
```

Insère ou met à jour une paire clé/valeur

### Find

```cpp
[[nodiscard]] void *Find(const void *key) const noexcept
```

Recherche une valeur par clé

### TryGet

```cpp
[[nodiscard]] nk_bool TryGet(const void *key, void **outValue) const noexcept
```

Recherche une valeur avec distinction explicite du résultat

### Contains

```cpp
[[nodiscard]] nk_bool Contains(const void *key) const noexcept
```

Teste si une clé est présente (sans récupérer la valeur)

### Erase

```cpp
nk_bool Erase(const void *key, void **outValue = nullptr) noexcept
```

Supprime une entrée et optionnellement retourne sa valeur

### IsInitialized

```cpp
[[nodiscard]] nk_bool IsInitialized() const noexcept
```



### Size

```cpp
[[nodiscard]] nk_size Size() const noexcept
```



### Capacity

```cpp
[[nodiscard]] nk_size Capacity() const noexcept
```



### LoadFactor

```cpp
[[nodiscard]] float LoadFactor() const noexcept
```


