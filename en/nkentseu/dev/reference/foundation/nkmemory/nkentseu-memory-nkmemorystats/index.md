# nkentseu::memory::NkMemoryStats

Snapshot of the global memory statistics

`#include "NKMemory/NKMemory.h"`


## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Property descriptions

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



## Method descriptions

### NkMemoryStats

```cpp
constexpr NkMemoryStats() noexcept
```

Default constructor: zero initialization
