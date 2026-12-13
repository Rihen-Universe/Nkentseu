# nkentseu::memory::NkContainerAllocatorStats

Snapshot of the statistics of the container allocator

`#include "NKMemory/NkContainerAllocator.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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

Default constructor: zero initialization
