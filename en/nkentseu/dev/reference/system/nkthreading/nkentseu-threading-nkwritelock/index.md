# nkentseu::threading::NkWriteLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`


## Tutorials

- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkWriteLock

```cpp
explicit NkWriteLock(NkReaderWriterLock &lock) noexcept
```

Constructor: takes the write lock at once.

### ~NkWriteLock

```cpp
~NkWriteLock() noexcept
```

Destructor: releases the write lock by itself.

### NkWriteLock

```cpp
NkWriteLock(const NkWriteLock &) = delete
```

Deleted copy constructor: a lock cannot be copied.

### operator=

```cpp
NkWriteLock &operator=(const NkWriteLock &) = delete
```

Deleted assignment operator: a lock cannot be assigned.
