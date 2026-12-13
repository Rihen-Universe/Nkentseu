# nkentseu::threading::NkSemaphore



`#include "NKThreading/NkSemaphore.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkSemaphore

```cpp
explicit NkSemaphore(nk_uint32 initialCount = 0u, nk_uint32 maxCount = 0xFFFFFFFFu) noexcept
```

Constructor: sets up the semaphore with a starting count.

### ~NkSemaphore

```cpp
~NkSemaphore() = default
```

Destructor: frees the internal resources.

### NkSemaphore

```cpp
NkSemaphore(const NkSemaphore &) = delete
```

Deleted copy constructor: a semaphore cannot be copied.

### operator=

```cpp
NkSemaphore &operator=(const NkSemaphore &) = delete
```

Deleted assignment operator: a semaphore cannot be assigned.

### Acquire

```cpp
void Acquire() noexcept
```

Takes one unit of the semaphore (waits if none is free).

### TryAcquire

```cpp
[[nodiscard]] nk_bool TryAcquire() noexcept
```

Tries to take one unit without waiting.

### TryAcquireFor

```cpp
[[nodiscard]] nk_bool TryAcquireFor(nk_uint32 milliseconds) noexcept
```

Tries to take one unit, waiting at most a given time.

### Release

```cpp
[[nodiscard]] nk_bool Release(nk_uint32 count = 1u) noexcept
```

Gives back one or more units of the semaphore.

### GetCount

```cpp
[[nodiscard]] nk_uint32 GetCount() const noexcept
```

Returns the current value of the counter.

### GetMaxCount

```cpp
[[nodiscard]] nk_uint32 GetMaxCount() const noexcept
```

Returns the maximum capacity of the semaphore.
