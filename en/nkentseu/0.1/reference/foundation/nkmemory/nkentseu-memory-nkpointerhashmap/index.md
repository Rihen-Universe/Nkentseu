# nkentseu::memory::NkPointerHashMap

HashMap optimized for pointer keys and values (void* to void*)

`#include "NKMemory/NkHash.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkEntry

```cpp
struct NkEntry
```

Key/value pair stored in the hash table

### NkPointerHashMap

```cpp
explicit NkPointerHashMap(NkAllocator *allocator = nullptr) noexcept
```



### ~NkPointerHashMap

```cpp
~NkPointerHashMap()
```



### NkPointerHashMap

```cpp
NkPointerHashMap(const NkPointerHashMap &) = delete
```



### operator=

```cpp
NkPointerHashMap &operator=(const NkPointerHashMap &) = delete
```



### Initialize

```cpp
nk_bool Initialize(nk_size initialCapacity = 64u, NkAllocator *allocator = nullptr) noexcept
```



### Shutdown

```cpp
void Shutdown() noexcept
```



### Reserve

```cpp
nk_bool Reserve(nk_size requestedCapacity) noexcept
```



### Clear

```cpp
void Clear() noexcept
```



### Insert

```cpp
nk_bool Insert(const void *key, void *value) noexcept
```

Inserts or updates a key/value pair

### Find

```cpp
[[nodiscard]] void *Find(const void *key) const noexcept
```

Looks up a value by key

### TryGet

```cpp
[[nodiscard]] nk_bool TryGet(const void *key, void **outValue) const noexcept
```

Looks up a value and says explicitly whether it was found

### Contains

```cpp
[[nodiscard]] nk_bool Contains(const void *key) const noexcept
```

Tests whether a key is present (without getting the value)

### Erase

```cpp
nk_bool Erase(const void *key, void **outValue = nullptr) noexcept
```

Removes an entry and optionally returns its value

### IsInitialized

```cpp
[[nodiscard]] nk_bool IsInitialized() const noexcept
```



### Size

```cpp
[[nodiscard]] nk_size Size() const noexcept
```



### Capacity

```cpp
[[nodiscard]] nk_size Capacity() const noexcept
```



### LoadFactor

```cpp
[[nodiscard]] float LoadFactor() const noexcept
```


