# nkentseu::memory::NkMemoryProfiler

Système de hooks pour profiling mémoire runtime thread-safe

`#include "NKMemory/NkProfiler.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### GlobalStats

```cpp
struct GlobalStats
```

Snapshot des statistiques globales de mémoire

### SetAllocCallback

```cpp
static void SetAllocCallback(AllocCallback cb) noexcept
```

Installe un callback pour les notifications d'allocation

### SetFreeCallback

```cpp
static void SetFreeCallback(FreeCallback cb) noexcept
```

Installe un callback pour les notifications de libération

### SetReallocCallback

```cpp
static void SetReallocCallback(ReallocCallback cb) noexcept
```

Installe un callback pour les notifications de réallocation

### NotifyAlloc

```cpp
static void NotifyAlloc(void *ptr, nk_size size, const nk_char *tag) noexcept
```

Notifie le profiler d'une allocation réussie

### NotifyFree

```cpp
static void NotifyFree(void *ptr, nk_size size) noexcept
```

Notifie le profiler d'une libération

### NotifyRealloc

```cpp
static void NotifyRealloc(void *oldPtr, void *newPtr, nk_size oldSize, nk_size newSize) noexcept
```

Notifie le profiler d'une réallocation réussie

### GetGlobalStats

```cpp
[[nodiscard]] static GlobalStats GetGlobalStats() noexcept
```

Obtient un snapshot thread-safe des statistiques globales

### DumpProfilerStats

```cpp
static void DumpProfilerStats() noexcept
```

Dump formaté des statistiques du profiler
