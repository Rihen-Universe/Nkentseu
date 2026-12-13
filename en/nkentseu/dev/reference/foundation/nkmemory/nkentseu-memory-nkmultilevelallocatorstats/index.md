# nkentseu::memory::NkMultiLevelAllocatorStats

Snapshot of the global statistics of the multi-level allocator

`#include "NKMemory/NkMultiLevelAllocator.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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



### GetFragmentation

```cpp
[[nodiscard]] float32 GetFragmentation() const noexcept
```

Estimates the global fragmentation [0.0 - 1.0]
