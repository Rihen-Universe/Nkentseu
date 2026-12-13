# nkentseu::memory::NkContainerAllocatorStats

Snapshot des statistiques de l'allocateur conteneur

`#include "NKMemory/NkContainerAllocator.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### PageCount

```cpp
nk_size PageCount
```



### ReservedBytes

```cpp
nk_size ReservedBytes
```



### SmallUsedBlocks

```cpp
nk_size SmallUsedBlocks
```



### SmallFreeBlocks

```cpp
nk_size SmallFreeBlocks
```



### LargeAllocationCount

```cpp
nk_size LargeAllocationCount
```



### LargeAllocationBytes

```cpp
nk_size LargeAllocationBytes
```



### NkContainerAllocatorStats

```cpp
constexpr NkContainerAllocatorStats() noexcept
```

Constructeur par défaut : zero-initialisation
