# nkentseu::threading::NkScopedLock



`#include "NKThreading/NkScopedLock.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkScopedLock

```cpp
explicit NkScopedLock(TMutex &mutex) noexcept
```

Constructor: locks the given mutex at once.

### ~NkScopedLock

```cpp
~NkScopedLock() noexcept
```

Destructor: unlocks the mutex if it is still held.

### NkScopedLock

```cpp
NkScopedLock(const NkScopedLock &) = delete
```

Deleted copy constructor: a lock cannot be copied.

### operator=

```cpp
NkScopedLock &operator=(const NkScopedLock &) = delete
```

Deleted assignment operator: a lock cannot be assigned.
