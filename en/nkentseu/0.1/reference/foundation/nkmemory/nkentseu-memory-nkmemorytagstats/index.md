# nkentseu::memory::NkMemoryTagStats

Memory statistics for a given category

`#include "NKMemory/NkTag.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### totalAllocated

```cpp
nk_uint64 totalAllocated
```

Total bytes currently allocated for this tag

### peakAllocated

```cpp
nk_uint64 peakAllocated
```

Allocation peak recorded since the start

### allocationCount

```cpp
nk_uint64 allocationCount
```

Total number of allocations (deallocations are not counted)

### averageSize

```cpp
float32 averageSize
```

Average size of the allocations (in bytes, as a float for precision)

### fragmentation

```cpp
float32 fragmentation
```

Fragmentation ratio [0.0 - 1.0]: 0 = perfect, 1 = very fragmented

### NkMemoryTagStats

```cpp
constexpr NkMemoryTagStats() noexcept
```

Default constructor: all values are zero

### ComputeAverage

```cpp
NkMemoryTagStats &ComputeAverage() noexcept
```

Computes the average size from the total and the count

### EstimateFragmentation

```cpp
NkMemoryTagStats &EstimateFragmentation(nk_uint64 freeBytes) noexcept
```

Estimates the fragmentation (simplified: free/used ratio)
