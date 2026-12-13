# nkentseu::memory::NkSharedControlBlockBase

Polymorphic base of the reference control block

`#include "NKMemory/NkSharedPtr.h"`

## Hierarchy

- Base classes : none
- Derived classes : nkentseu::memory::NkSharedControlBlock

## Members

### NkSharedControlBlockBase

```cpp
NkSharedControlBlockBase() noexcept
```

Initializes the counters: strong=1 (new shared pointer), weak=1 (the block itself)

### ~NkSharedControlBlockBase

```cpp
virtual ~NkSharedControlBlockBase() = default
```

Virtual destructor for safe polymorphic destruction

### NkSharedControlBlockBase

```cpp
NkSharedControlBlockBase(const NkSharedControlBlockBase &) = delete
```



### operator=

```cpp
NkSharedControlBlockBase &operator=(const NkSharedControlBlockBase &) = delete
```



### AddStrongRef

```cpp
void AddStrongRef() noexcept
```

Increments the strong reference counter (thread-safe)

### ReleaseStrongRef

```cpp
void ReleaseStrongRef() noexcept
```

Decrements the strong counter and destroys the object if it was the last one

### AddWeakRef

```cpp
void AddWeakRef() noexcept
```

Increments the weak reference counter (thread-safe)

### ReleaseWeakRef

```cpp
void ReleaseWeakRef() noexcept
```

Decrements the weak counter and destroys the block if it was the last one

### StrongCount

```cpp
[[nodiscard]] nk_int32 StrongCount() const noexcept
```

Returns the current number of shared pointers that point to the object

### WeakCount

```cpp
[[nodiscard]] nk_int32 WeakCount() const noexcept
```

Returns the number of weak pointers (without the internal reference of the block)

### Expired

```cpp
[[nodiscard]] nk_bool Expired() const noexcept
```

Tests whether the managed object was destroyed (strong count is 0)

### TryAddStrongRef

```cpp
[[nodiscard]] nk_bool TryAddStrongRef() noexcept
```

Tries to increment the strong count atomically and conditionally
