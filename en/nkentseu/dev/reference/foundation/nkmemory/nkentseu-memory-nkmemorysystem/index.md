# nkentseu::memory::NkMemorySystem

Central memory system: allocation, tracking, GC, profiling

`#include "NKMemory/NKMemory.h"`


## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Method descriptions

### Instance

```cpp
static NkMemorySystem &Instance() noexcept
```

Returns the unique instance of the memory system

### Initialize

```cpp
void Initialize(NkAllocator *allocator = nullptr) noexcept
```

Initializes the memory system with an optional allocator

### Shutdown

```cpp
void Shutdown(nk_bool reportLeaks = true) noexcept
```

Shuts the system down and reports memory leaks

### IsInitialized

```cpp
[[nodiscard]] nk_bool IsInitialized() const noexcept
```

Tests whether the system is initialized

### SetLogCallback

```cpp
void SetLogCallback(NkLogCallback callback) noexcept
```

Sets a custom callback for memory logs

### Allocate

```cpp
void *Allocate(nk_size size, nk_size alignment, const nk_char *file, nk_int32 line, const nk_char *function, const nk_char *tag = nullptr)
```

Allocates memory with full tracking

### Free

```cpp
void Free(void *pointer) noexcept
```

Frees memory previously allocated through Allocate()

### New

```cpp
template <typename T, typename... Args> T *New(const nk_char *file, nk_int32 line, const nk_char *function, const nk_char *tag, Args &&...args)
```

Allocates and constructs an object of type T with tracking

### Delete

```cpp
template <typename T> void Delete(T *pointer) noexcept
```

Destroys and frees an object created through New<T>()

### NewArray

```cpp
template <typename T> T *NewArray(nk_size count, const nk_char *file, nk_int32 line, const nk_char *function, const nk_char *tag)
```

Allocates and constructs an array of objects of type T

### DeleteArray

```cpp
template <typename T> void DeleteArray(T *pointer) noexcept
```

Destroys and frees an array created through NewArray<T>()

### GetStats

```cpp
[[nodiscard]] NkMemoryStats GetStats() const noexcept
```

Gets a thread-safe snapshot of the memory statistics

### DumpLeaks

```cpp
void DumpLeaks() noexcept
```

Formatted dump of all the allocations that were not freed (leaks)

### CreateGc

```cpp
NkGarbageCollector *CreateGc(NkAllocator *allocator = nullptr) noexcept
```

Creates a new garbage collector managed by the system

### DestroyGc

```cpp
nk_bool DestroyGc(NkGarbageCollector *collector) noexcept
```

Destroys a garbage collector previously created through CreateGc()

### SetGcName

```cpp
nk_bool SetGcName(NkGarbageCollector *collector, const nk_char *name) noexcept
```

Sets a readable name for a garbage collector

### GetGcProfile

```cpp
nk_bool GetGcProfile(const NkGarbageCollector *collector, NkGcProfile *outProfile) const noexcept
```

Gets the profile of a managed garbage collector

### GetGcCount

```cpp
[[nodiscard]] nk_size GetGcCount() const noexcept
```

Returns the number of garbage collectors currently managed

### Gc

```cpp
[[nodiscard]] NkGarbageCollector &Gc() noexcept
```

Returns a reference to the default garbage collector

## Member type descriptions

### NkLogCallback

```cpp
using NkLogCallback = void (*)(const nk_char *)
```

Signature of a callback for custom logging
