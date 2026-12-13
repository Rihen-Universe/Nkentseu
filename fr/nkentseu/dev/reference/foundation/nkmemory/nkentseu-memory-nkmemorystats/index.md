# nkentseu::memory::NkMemoryStats

Snapshot des statistiques mémoire globales

`#include "NKMemory/NKMemory.h"`


## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des propriétés

### liveBytes

```cpp
nk_size liveBytes
```



### peakBytes

```cpp
nk_size peakBytes
```



### liveAllocations

```cpp
nk_size liveAllocations
```



### totalAllocations

```cpp
nk_size totalAllocations
```



## Descriptions des méthodes

### NkMemoryStats

```cpp
constexpr NkMemoryStats() noexcept
```

Constructeur par défaut : zero-initialisation
