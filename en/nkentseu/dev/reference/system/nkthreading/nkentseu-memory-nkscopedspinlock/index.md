# nkentseu::memory::NkScopedSpinLock



`#include "NKThreading/NkSpinLock.h"`


## Tutorials

- Your first program with NKThreading
- NKCore: the basic types and tools
- NKThreading: several threads, safely
- The NKCore examples
- The NKThreading examples

## Method descriptions

### NkScopedSpinLock

```cpp
explicit NkScopedSpinLock(NkSpinLock &lock) noexcept
```

Constructor: locks the given spin lock at once.

### ~NkScopedSpinLock

```cpp
~NkScopedSpinLock() noexcept
```

Destructor: unlocks the spin lock if it is still held.

### NkScopedSpinLock

```cpp
NkScopedSpinLock(NkScopedSpinLock &&other) noexcept
```

Move constructor: transfers the lock to the new guard.

### operator=

```cpp
NkScopedSpinLock &operator=(NkScopedSpinLock &&other) noexcept
```

Move assignment operator.

### NkScopedSpinLock

```cpp
NkScopedSpinLock(const NkScopedSpinLock &) = delete
```

Copy is not allowed: a lock cannot be duplicated.

### operator=

```cpp
NkScopedSpinLock &operator=(const NkScopedSpinLock &) = delete
```

Copy assignment is not allowed.

### Unlock

```cpp
void Unlock() noexcept
```

Unlocks the spin lock by hand before the guard is destroyed.

### GetLock

```cpp
[[nodiscard]] NkSpinLock *GetLock() noexcept
```

Gives access to the spin lock held by this guard.

### GetLock

```cpp
[[nodiscard]] const NkSpinLock *GetLock() const noexcept
```

Gives access to the spin lock held by this guard (const version).
