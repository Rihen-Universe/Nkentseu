# nkentseu::memory::NkMemoryTracker

Tracker de fuites mémoire O(1) via table de hachage

`#include "NKMemory/NkTracker.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkMemoryTracker

```cpp
NkMemoryTracker() noexcept
```

Constructeur par défaut : initialise la table de hachage

### ~NkMemoryTracker

```cpp
~NkMemoryTracker()
```

Destructeur : libère toutes les entrées restantes

### NkMemoryTracker

```cpp
NkMemoryTracker(const NkMemoryTracker &) = delete
```



### operator=

```cpp
NkMemoryTracker &operator=(const NkMemoryTracker &) = delete
```



### Register

```cpp
void Register(const NkAllocationInfo &info) noexcept
```

Enregistre une nouvelle allocation dans le tracker

### Unregister

```cpp
void Unregister(void *ptr) noexcept
```

Désenregistre une allocation précédemment trackée

### Find

```cpp
[[nodiscard]] const NkAllocationInfo *Find(void *ptr) const noexcept
```

Recherche les métadonnées d'une allocation par pointeur

### DumpLeaks

```cpp
void DumpLeaks() const noexcept
```

Dump formaté de toutes les allocations non-libérées (fuites)

### Stats

```cpp
struct Stats
```

Snapshot des statistiques du tracker

### GetStats

```cpp
[[nodiscard]] Stats GetStats() const noexcept
```

Obtient un snapshot thread-safe des statistiques

### Clear

```cpp
void Clear() noexcept
```

Réinitialise complètement le tracker (libère toutes les entrées)
