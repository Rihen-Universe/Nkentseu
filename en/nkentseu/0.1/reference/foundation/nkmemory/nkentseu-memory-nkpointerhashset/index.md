# nkentseu::memory::NkPointerHashSet

HashSet optimized for pointer keys (const void*)

`#include "NKMemory/NkHash.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkPointerHashSet

```cpp
explicit NkPointerHashSet(NkAllocator *allocator = nullptr) noexcept
```

Constructor with an optional allocator

### ~NkPointerHashSet

```cpp
~NkPointerHashSet()
```

Destructor: calls Shutdown() to free the memory

### NkPointerHashSet

```cpp
NkPointerHashSet(const NkPointerHashSet &) = delete
```



### operator=

```cpp
NkPointerHashSet &operator=(const NkPointerHashSet &) = delete
```



### Initialize

```cpp
nk_bool Initialize(nk_size initialCapacity = 64u, NkAllocator *allocator = nullptr) noexcept
```

Allocates and initializes the hash table

### Shutdown

```cpp
void Shutdown() noexcept
```

Frees all the internal memory and resets the state

### Reserve

```cpp
nk_bool Reserve(nk_size requestedCapacity) noexcept
```

Reserves capacity for at least N elements without a rehash

### Clear

```cpp
void Clear() noexcept
```

Removes all the entries but keeps the allocated capacity

### Insert

```cpp
nk_bool Insert(const void *key) noexcept
```

Inserts a key in the set (duplicates are ignored)

### Contains

```cpp
[[nodiscard]] nk_bool Contains(const void *key) const noexcept
```

Tests whether a key is in the set

### Erase

```cpp
nk_bool Erase(const void *key) noexcept
```

Removes a key from the set (tombstone marking)

### IsInitialized

```cpp
[[nodiscard]] nk_bool IsInitialized() const noexcept
```

Tests whether the structure is initialized (buffer allocated)

### Size

```cpp
[[nodiscard]] nk_size Size() const noexcept
```

Number of elements currently stored

### Capacity

```cpp
[[nodiscard]] nk_size Capacity() const noexcept
```

Total capacity of the table (a power of 2)

### LoadFactor

```cpp
[[nodiscard]] float LoadFactor() const noexcept
```

Current occupation ratio: Size() / Capacity()
