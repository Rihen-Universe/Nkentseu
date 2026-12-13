# nkentseu::memory::NkMemoryTagStats

Statistiques mémoire pour une catégorie donnée

`#include "NKMemory/NkTag.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### totalAllocated

```cpp
nk_uint64 totalAllocated
```

Total d'octets actuellement alloués pour ce tag

### peakAllocated

```cpp
nk_uint64 peakAllocated
```

Pic d'allocation enregistré depuis le début

### allocationCount

```cpp
nk_uint64 allocationCount
```

Nombre total d'allocations (pas de deallocations)

### averageSize

```cpp
float32 averageSize
```

Taille moyenne des allocations (en bytes, float pour précision)

### fragmentation

```cpp
float32 fragmentation
```

Ratio de fragmentation [0.0 - 1.0] : 0 = parfait, 1 = très fragmenté

### NkMemoryTagStats

```cpp
constexpr NkMemoryTagStats() noexcept
```

Constructeur par défaut : toutes valeurs à zéro

### ComputeAverage

```cpp
NkMemoryTagStats &ComputeAverage() noexcept
```

Calcule la taille moyenne à partir du total et du count

### EstimateFragmentation

```cpp
NkMemoryTagStats &EstimateFragmentation(nk_uint64 freeBytes) noexcept
```

Estime la fragmentation (simplifié : ratio free/used)
