# nkentseu::memory::NkMultiLevelAllocatorStats

Snapshot des statistiques globales de l'allocateur multi-niveaux

`#include "NKMemory/NkMultiLevelAllocator.h"`


## Descriptions des propriétés

### tiny

```cpp
NkMultiLevelAllocatorStatsPool tiny
```



### small

```cpp
NkMultiLevelAllocatorStatsPool small
```



### medium

```cpp
NkMultiLevelAllocatorStatsPool medium
```



### largeAllocations

```cpp
nk_size largeAllocations
```



### largeBytes

```cpp
nk_size largeBytes
```



## Descriptions des méthodes

### GetFragmentation

```cpp
[[nodiscard]] float32 GetFragmentation() const noexcept
```

Estime la fragmentation globale [0.0 - 1.0]
