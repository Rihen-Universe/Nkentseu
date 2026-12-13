# NkTracker.h

`#include "NKMemory/NkTracker.h"`

## Types

- [nkentseu::memory::NkAllocationInfo](../nkentseu-memory-nkallocationinfo/index.md)
- [nkentseu::memory::NkMemoryTracker](../nkentseu-memory-nkmemorytracker/index.md)

## Fonctions

### GetGlobalMemoryTracker

```cpp
NkMemoryTracker &GetGlobalMemoryTracker() noexcept
```



## Macros

### NK_TRACK_ALLOC

```cpp
#define NK_TRACK_ALLOC(ptr, size, tag)
```



### NK_UNTRACK_ALLOC

```cpp
#define NK_UNTRACK_ALLOC(ptr)
```



