# nkentseu::memory::NkMemorySystem

Système mémoire centralisé : allocation, tracking, GC, profiling

`#include "NKMemory/NKMemory.h"`


## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### Instance

```cpp
static NkMemorySystem &Instance() noexcept
```

Retourne l'instance unique du système mémoire

### Initialize

```cpp
void Initialize(NkAllocator *allocator = nullptr) noexcept
```

Initialise le système mémoire avec un allocateur optionnel

### Shutdown

```cpp
void Shutdown(nk_bool reportLeaks = true) noexcept
```

Shut down le système et rapporte les fuites mémoire

### IsInitialized

```cpp
[[nodiscard]] nk_bool IsInitialized() const noexcept
```

Teste si le système est initialisé

### SetLogCallback

```cpp
void SetLogCallback(NkLogCallback callback) noexcept
```

Définit un callback personnalisé pour les logs mémoire

### Allocate

```cpp
void *Allocate(nk_size size, nk_size alignment, const nk_char *file, nk_int32 line, const nk_char *function, const nk_char *tag = nullptr)
```

Alloue de la mémoire avec tracking complet

### Free

```cpp
void Free(void *pointer) noexcept
```

Libère de la mémoire précédemment allouée via Allocate()

### New

```cpp
template <typename T, typename... Args> T *New(const nk_char *file, nk_int32 line, const nk_char *function, const nk_char *tag, Args &&...args)
```

Alloue et construit un objet de type T avec tracking

### Delete

```cpp
template <typename T> void Delete(T *pointer) noexcept
```

Détruit et libère un objet créé via New<T>()

### NewArray

```cpp
template <typename T> T *NewArray(nk_size count, const nk_char *file, nk_int32 line, const nk_char *function, const nk_char *tag)
```

Alloue et construit un tableau d'objets de type T

### DeleteArray

```cpp
template <typename T> void DeleteArray(T *pointer) noexcept
```

Détruit et libère un tableau créé via NewArray<T>()

### GetStats

```cpp
[[nodiscard]] NkMemoryStats GetStats() const noexcept
```

Obtient un snapshot thread-safe des statistiques mémoire

### DumpLeaks

```cpp
void DumpLeaks() noexcept
```

Dump formaté de toutes les allocations non-libérées (fuites)

### CreateGc

```cpp
NkGarbageCollector *CreateGc(NkAllocator *allocator = nullptr) noexcept
```

Crée un nouveau garbage collector managé par le système

### DestroyGc

```cpp
nk_bool DestroyGc(NkGarbageCollector *collector) noexcept
```

Détruit un garbage collector précédemment créé via CreateGc()

### SetGcName

```cpp
nk_bool SetGcName(NkGarbageCollector *collector, const nk_char *name) noexcept
```

Définit un nom lisible pour un garbage collector

### GetGcProfile

```cpp
nk_bool GetGcProfile(const NkGarbageCollector *collector, NkGcProfile *outProfile) const noexcept
```

Obtient le profil d'un garbage collector managé

### GetGcCount

```cpp
[[nodiscard]] nk_size GetGcCount() const noexcept
```

Retourne le nombre de garbage collectors actuellement managés

### Gc

```cpp
[[nodiscard]] NkGarbageCollector &Gc() noexcept
```

Retourne une référence vers le garbage collector par défaut

## Descriptions des types membres

### NkLogCallback

```cpp
using NkLogCallback = void (*)(const nk_char *)
```

Signature de callback pour logging personnalisé
