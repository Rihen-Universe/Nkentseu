# nkentseu::memory::NkSpinLock



`#include "NKThreading/NkSpinLock.h"`


## Tutorials

- Your first program with NKThreading
- NKCore: the basic types and tools
- NKThreading: several threads, safely
- The NKCore examples
- The NKThreading examples

## Method descriptions

### NkSpinLock

```cpp
NkSpinLock() noexcept
```

Default constructor: the lock starts unlocked.

### ~NkSpinLock

```cpp
~NkSpinLock() = default
```

Destructor: nothing to free for a spin lock.

### NkSpinLock

```cpp
NkSpinLock(const NkSpinLock &) = delete
```

Deleted copy constructor: a spin lock cannot be copied.

### operator=

```cpp
NkSpinLock &operator=(const NkSpinLock &) = delete
```

Deleted assignment operator: a spin lock cannot be assigned.

### NkSpinLock

```cpp
NkSpinLock(NkSpinLock &&) = delete
```

Deleted move constructor: it cannot be moved.

### operator=

```cpp
NkSpinLock &operator=(NkSpinLock &&) = delete
```

Deleted move assignment: it cannot be moved.

### Lock

```cpp
void Lock() noexcept
```

Locks the spin lock (spins while it waits).

### TryLock

```cpp
[[nodiscard]] nk_bool TryLock() noexcept
```

Tries to lock without spinning.

### Unlock

```cpp
void Unlock() noexcept
```

Unlocks the spin lock.

### IsLocked

```cpp
[[nodiscard]] nk_bool IsLocked() const noexcept
```

Tells whether the lock is taken now (does not wait).
