# nkentseu::threading::NkMutex



`#include "NKThreading/NkMutex.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkMutex

```cpp
NkMutex() noexcept
```

Default constructor: sets up the native mutex.

### ~NkMutex

```cpp
~NkMutex() noexcept
```

Destructor: frees the system resources.

### NkMutex

```cpp
NkMutex(const NkMutex &) = delete
```

Deleted copy constructor: a mutex cannot be copied.

### operator=

```cpp
NkMutex &operator=(const NkMutex &) = delete
```

Deleted assignment operator: a mutex cannot be assigned.

### NkMutex

```cpp
NkMutex(NkMutex &&) = delete
```

Deleted move constructor: a mutex cannot be moved.

### operator=

```cpp
NkMutex &operator=(NkMutex &&) = delete
```

Deleted move assignment: a mutex cannot be moved.

### Lock

```cpp
void Lock() noexcept
```

Locks the mutex and waits if needed.

### TryLock

```cpp
[[nodiscard]] nk_bool TryLock() noexcept
```

Tries to lock the mutex without waiting.

### Unlock

```cpp
void Unlock() noexcept
```

Unlocks a mutex that was locked before.

### TryLockFor

```cpp
[[nodiscard]] nk_bool TryLockFor(nk_uint32 milliseconds) noexcept
```

Tries to lock the mutex, waiting at most a given time.

### GetNativeHandle

```cpp
SRWLOCK &GetNativeHandle() noexcept
```

Gives access to the native Windows SRWLOCK handle.

### Get

```cpp
SRWLOCK &Get()
```


