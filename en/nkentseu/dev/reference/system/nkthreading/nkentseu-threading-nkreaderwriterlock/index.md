# nkentseu::threading::NkReaderWriterLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`


## Tutorials

- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkReaderWriterLock

```cpp
NkReaderWriterLock() noexcept
```

Default constructor: sets the counters to zero.

### NkReaderWriterLock

```cpp
NkReaderWriterLock(const NkReaderWriterLock &) = delete
```

Deleted copy constructor: a lock cannot be copied.

### operator=

```cpp
NkReaderWriterLock &operator=(const NkReaderWriterLock &) = delete
```

Deleted assignment operator: a lock cannot be assigned.

### LockRead

```cpp
void LockRead() noexcept
```

Takes the lock for reading (shared).

### TryLockRead

```cpp
[[nodiscard]] nk_bool TryLockRead() noexcept
```

Tries to take the lock for reading without waiting.

### UnlockRead

```cpp
void UnlockRead() noexcept
```

Releases the lock taken for reading.

### LockWrite

```cpp
void LockWrite() noexcept
```

Takes the lock for writing (exclusive).

### TryLockWrite

```cpp
[[nodiscard]] nk_bool TryLockWrite() noexcept
```

Tries to take the lock for writing without waiting.

### UnlockWrite

```cpp
void UnlockWrite() noexcept
```

Releases the lock taken for writing.
