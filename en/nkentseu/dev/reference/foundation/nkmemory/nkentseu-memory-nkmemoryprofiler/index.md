# nkentseu::memory::NkMemoryProfiler

Thread-safe hook system for runtime memory profiling

`#include "NKMemory/NkProfiler.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### GlobalStats

```cpp
struct GlobalStats
```

Snapshot of the global memory statistics

### SetAllocCallback

```cpp
static void SetAllocCallback(AllocCallback cb) noexcept
```

Installs a callback for the allocation notifications

### SetFreeCallback

```cpp
static void SetFreeCallback(FreeCallback cb) noexcept
```

Installs a callback for the deallocation notifications

### SetReallocCallback

```cpp
static void SetReallocCallback(ReallocCallback cb) noexcept
```

Installs a callback for the reallocation notifications

### NotifyAlloc

```cpp
static void NotifyAlloc(void *ptr, nk_size size, const nk_char *tag) noexcept
```

Tells the profiler about a successful allocation

### NotifyFree

```cpp
static void NotifyFree(void *ptr, nk_size size) noexcept
```

Tells the profiler about a deallocation

### NotifyRealloc

```cpp
static void NotifyRealloc(void *oldPtr, void *newPtr, nk_size oldSize, nk_size newSize) noexcept
```

Tells the profiler about a successful reallocation

### GetGlobalStats

```cpp
[[nodiscard]] static GlobalStats GetGlobalStats() noexcept
```

Gets a thread-safe snapshot of the global statistics

### DumpProfilerStats

```cpp
static void DumpProfilerStats() noexcept
```

Formatted dump of the profiler statistics
