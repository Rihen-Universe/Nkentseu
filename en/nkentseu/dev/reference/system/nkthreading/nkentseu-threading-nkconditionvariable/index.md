# nkentseu::threading::NkConditionVariable



`#include "NKThreading/NkConditionVariable.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkConditionVariable

```cpp
NkConditionVariable() noexcept
```

Default constructor: sets up the condition variable.

### ~NkConditionVariable

```cpp
~NkConditionVariable() noexcept
```

Destructor: frees the system resources.

### NkConditionVariable

```cpp
NkConditionVariable(const NkConditionVariable &) = delete
```

Deleted copy constructor: the resource cannot be copied.

### operator=

```cpp
NkConditionVariable &operator=(const NkConditionVariable &) = delete
```

Deleted assignment operator: the resource cannot be assigned.

### Wait

```cpp
void Wait(NkScopedLockMutex &lock) noexcept
```

Waits for a notification (blocking, no time limit).

### WaitFor

```cpp
[[nodiscard]] nk_bool WaitFor(NkScopedLockMutex &lock, nk_uint32 milliseconds) noexcept
```

Waits for a notification with a time limit in milliseconds.

### WaitUntil

```cpp
template <typename Predicate> void WaitUntil(NkScopedLockMutex &lock, Predicate &&predicate) noexcept
```

Waits until the predicate returns true.

### WaitUntil

```cpp
[[nodiscard]] nk_bool WaitUntil(NkScopedLockMutex &lock, nk_uint64 deadlineMs) noexcept
```

Waits until an absolute monotonic deadline in milliseconds.

### WaitUntil

```cpp
template <typename Predicate> [[nodiscard]] nk_bool WaitUntil(NkScopedLockMutex &lock, nk_uint64 deadlineMs, Predicate &&predicate) noexcept
```

Waits until the deadline passes or the predicate is true.

### NotifyOne

```cpp
void NotifyOne() noexcept
```

Wakes one waiting thread, if there is one.

### NotifyAll

```cpp
void NotifyAll() noexcept
```

Wakes all waiting threads.

### GetMonotonicTimeMs

```cpp
static nk_uint64 GetMonotonicTimeMs() noexcept
```

Returns the current monotonic time in milliseconds.
