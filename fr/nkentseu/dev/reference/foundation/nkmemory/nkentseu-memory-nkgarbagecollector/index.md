# nkentseu::memory::NkGarbageCollector

Garbage collector mark-and-sweep thread-safe avec index hash table

`#include "NKMemory/NkGc.h"`


## Tutoriels

- NKMemory : la mémoire, ses propriétaires et ses allocateurs

## Descriptions des méthodes

### NkGarbageCollector

```cpp
explicit NkGarbageCollector(NkAllocator *allocator = nullptr) noexcept
```

Constructeur avec allocateur optionnel

### ~NkGarbageCollector

```cpp
~NkGarbageCollector()
```

Destructeur : libère tous les objets managés restants

### NkGarbageCollector

```cpp
NkGarbageCollector(const NkGarbageCollector &) = delete
```



### operator=

```cpp
NkGarbageCollector &operator=(const NkGarbageCollector &) = delete
```



### NkGarbageCollector

```cpp
NkGarbageCollector(NkGarbageCollector &&) = delete
```



### operator=

```cpp
NkGarbageCollector &operator=(NkGarbageCollector &&) = delete
```



### SetAllocator

```cpp
void SetAllocator(NkAllocator *allocator) noexcept
```

Définit l'allocateur à utiliser pour les futures allocations

### GetAllocator

```cpp
[[nodiscard]] NkAllocator *GetAllocator() const noexcept
```

Retourne l'allocateur actuellement configuré

### RegisterObject

```cpp
void RegisterObject(NkGcObject *object) noexcept
```

Enregistre un objet managé dans le GC

### UnregisterObject

```cpp
void UnregisterObject(NkGcObject *object) noexcept
```

Désenregistre un objet managé du GC

### AddRoot

```cpp
void AddRoot(NkGcRoot *root) noexcept
```

Ajoute une racine externe au GC

### RemoveRoot

```cpp
void RemoveRoot(NkGcRoot *root) noexcept
```

Retire une racine externe du GC

### New

```cpp
template <typename T, typename... Args> T *New(Args &&...args)
```

Alloue et construit un objet managé de type T

### Delete

```cpp
template <typename T> void Delete(T *object) noexcept
```

Détruit et désenregistre un objet managé de type T

### NewArray

```cpp
template <typename T> T *NewArray(nk_size count)
```

Alloue un tableau d'objets managés de type T

### DeleteArray

```cpp
template <typename T> void DeleteArray(T *objects, nk_size count) noexcept
```

Détruit un tableau d'objets managés de type T

### Allocate

```cpp
void *Allocate(nk_size size, nk_size alignment = alignof(void *)) noexcept
```

Alloue de la mémoire brute via l'allocateur configuré

### Free

```cpp
void Free(void *pointer) noexcept
```

Libère de la mémoire allouée via Allocate()

### ContainsObject

```cpp
[[nodiscard]] nk_bool ContainsObject(const NkGcObject *object) const noexcept
```

Teste si un objet est actuellement managé par ce GC

### Collect

```cpp
void Collect() noexcept
```

Déclenche une collecte garbage (mark-and-sweep)

### ObjectCount

```cpp
[[nodiscard]] nk_size ObjectCount() const noexcept
```

Retourne le nombre d'objets actuellement managés
