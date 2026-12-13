# nkentseu::threading::NkReadLock



`#include "NKThreading/Synchronization/NkReaderWriterLock.h"`


## Tutorials

- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkReadLock

```cpp
explicit NkReadLock(NkReaderWriterLock &lock) noexcept
```

Constructor: takes the read lock at once.

### ~NkReadLock

```cpp
~NkReadLock() noexcept
```

Destructor: releases the read lock by itself.

### NkReadLock

```cpp
NkReadLock(const NkReadLock &) = delete
```

Deleted copy constructor: a lock cannot be copied.

### operator=

```cpp
NkReadLock &operator=(const NkReadLock &) = delete
```

Deleted assignment operator: a lock cannot be assigned.
