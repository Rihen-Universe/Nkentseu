# nkentseu::threading::NkScopedLockMutex



`#include "NKThreading/NkMutex.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkScopedLockMutex

```cpp
explicit NkScopedLockMutex(NkMutex &mutex) noexcept
```

Constructor: locks the given mutex at once.

### ~NkScopedLockMutex

```cpp
~NkScopedLockMutex() noexcept
```

Destructor: unlocks the mutex if it is still held.

### NkScopedLockMutex

```cpp
NkScopedLockMutex(NkScopedLockMutex &&other) noexcept
```

Move constructor: transfers the lock to the new guard.

### operator=

```cpp
NkScopedLockMutex &operator=(NkScopedLockMutex &&other) noexcept
```

Move assignment operator.

### NkScopedLockMutex

```cpp
NkScopedLockMutex(const NkScopedLockMutex &) = delete
```

Copy is not allowed: a lock cannot be duplicated.

### operator=

```cpp
NkScopedLockMutex &operator=(const NkScopedLockMutex &) = delete
```

Copy assignment is not allowed.

### Unlock

```cpp
void Unlock() noexcept
```

Unlocks the mutex by hand before the guard is destroyed.

### GetMutex

```cpp
[[nodiscard]] NkMutex *GetMutex() noexcept
```

Gives access to the mutex held by this guard.

### GetMutex

```cpp
[[nodiscard]] const NkMutex *GetMutex() const noexcept
```

Gives access to the mutex held by this guard (const version).
