# nkentseu::threading::NkRecursiveMutex



`#include "NKThreading/NkMutex.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkRecursiveMutex

```cpp
NkRecursiveMutex() noexcept
```

Constructor: sets up the native recursive mutex.

### ~NkRecursiveMutex

```cpp
~NkRecursiveMutex() noexcept
```

Destructor: frees the system resources.

### NkRecursiveMutex

```cpp
NkRecursiveMutex(const NkRecursiveMutex &) = delete
```

A recursive mutex cannot be copied.

### operator=

```cpp
NkRecursiveMutex &operator=(const NkRecursiveMutex &) = delete
```

A recursive mutex cannot be assigned.

### NkRecursiveMutex

```cpp
NkRecursiveMutex(NkRecursiveMutex &&) = delete
```

A recursive mutex cannot be moved.

### operator=

```cpp
NkRecursiveMutex &operator=(NkRecursiveMutex &&) = delete
```

A recursive mutex cannot be move-assigned.

### Lock

```cpp
void Lock() noexcept
```

Locks the recursive mutex and waits if needed.

### TryLock

```cpp
[[nodiscard]] nk_bool TryLock() noexcept
```

Tries to lock without waiting.

### Unlock

```cpp
void Unlock() noexcept
```

Unlocks the mutex (lowers the recursion counter).
