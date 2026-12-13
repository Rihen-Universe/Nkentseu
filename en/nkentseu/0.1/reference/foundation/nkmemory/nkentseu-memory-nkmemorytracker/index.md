# nkentseu::memory::NkMemoryTracker

O(1) memory leak tracker based on a hash table

`#include "NKMemory/NkTracker.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkMemoryTracker

```cpp
NkMemoryTracker() noexcept
```

Default constructor: initializes the hash table

### ~NkMemoryTracker

```cpp
~NkMemoryTracker()
```

Destructor: frees all the remaining entries

### NkMemoryTracker

```cpp
NkMemoryTracker(const NkMemoryTracker &) = delete
```



### operator=

```cpp
NkMemoryTracker &operator=(const NkMemoryTracker &) = delete
```



### Register

```cpp
void Register(const NkAllocationInfo &info) noexcept
```

Registers a new allocation in the tracker

### Unregister

```cpp
void Unregister(void *ptr) noexcept
```

Unregisters an allocation that was tracked before

### Find

```cpp
[[nodiscard]] const NkAllocationInfo *Find(void *ptr) const noexcept
```

Looks up the metadata of an allocation by pointer

### DumpLeaks

```cpp
void DumpLeaks() const noexcept
```

Formatted dump of all the allocations that were not freed (leaks)

### Stats

```cpp
struct Stats
```

Snapshot of the tracker statistics

### GetStats

```cpp
[[nodiscard]] Stats GetStats() const noexcept
```

Gets a thread-safe snapshot of the statistics

### Clear

```cpp
void Clear() noexcept
```

Fully resets the tracker (frees all the entries)
