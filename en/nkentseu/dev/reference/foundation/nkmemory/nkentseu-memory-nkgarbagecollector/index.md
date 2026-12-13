# nkentseu::memory::NkGarbageCollector

Thread-safe mark-and-sweep garbage collector with a hash table index

`#include "NKMemory/NkGc.h"`


## Tutorials

- NKMemory: memory, its owners and its allocators

## Method descriptions

### NkGarbageCollector

```cpp
explicit NkGarbageCollector(NkAllocator *allocator = nullptr) noexcept
```

Constructor with an optional allocator

### ~NkGarbageCollector

```cpp
~NkGarbageCollector()
```

Destructor: frees all the managed objects that remain

### NkGarbageCollector

```cpp
NkGarbageCollector(const NkGarbageCollector &) = delete
```



### operator=

```cpp
NkGarbageCollector &operator=(const NkGarbageCollector &) = delete
```



### NkGarbageCollector

```cpp
NkGarbageCollector(NkGarbageCollector &&) = delete
```



### operator=

```cpp
NkGarbageCollector &operator=(NkGarbageCollector &&) = delete
```



### SetAllocator

```cpp
void SetAllocator(NkAllocator *allocator) noexcept
```

Sets the allocator to use for the next allocations

### GetAllocator

```cpp
[[nodiscard]] NkAllocator *GetAllocator() const noexcept
```

Returns the allocator currently configured

### RegisterObject

```cpp
void RegisterObject(NkGcObject *object) noexcept
```

Registers a managed object in the GC

### UnregisterObject

```cpp
void UnregisterObject(NkGcObject *object) noexcept
```

Unregisters a managed object from the GC

### AddRoot

```cpp
void AddRoot(NkGcRoot *root) noexcept
```

Adds an external root to the GC

### RemoveRoot

```cpp
void RemoveRoot(NkGcRoot *root) noexcept
```

Removes an external root from the GC

### New

```cpp
template <typename T, typename... Args> T *New(Args &&...args)
```

Allocates and constructs a managed object of type T

### Delete

```cpp
template <typename T> void Delete(T *object) noexcept
```

Destroys and unregisters a managed object of type T

### NewArray

```cpp
template <typename T> T *NewArray(nk_size count)
```

Allocates an array of managed objects of type T

### DeleteArray

```cpp
template <typename T> void DeleteArray(T *objects, nk_size count) noexcept
```

Destroys an array of managed objects of type T

### Allocate

```cpp
void *Allocate(nk_size size, nk_size alignment = alignof(void *)) noexcept
```

Allocates raw memory through the configured allocator

### Free

```cpp
void Free(void *pointer) noexcept
```

Frees memory allocated through Allocate()

### ContainsObject

```cpp
[[nodiscard]] nk_bool ContainsObject(const NkGcObject *object) const noexcept
```

Tests whether an object is currently managed by this GC

### Collect

```cpp
void Collect() noexcept
```

Triggers a garbage collection (mark-and-sweep)

### ObjectCount

```cpp
[[nodiscard]] nk_size ObjectCount() const noexcept
```

Returns the number of objects currently managed
