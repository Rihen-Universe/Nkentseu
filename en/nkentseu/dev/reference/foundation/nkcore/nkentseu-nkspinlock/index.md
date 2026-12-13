# nkentseu::NkSpinLock

Spin lock with exponential backoff to reduce contention

`#include "NKCore/NkAtomic.h"`


## Tutorials

- Your first program with NKThreading
- NKCore: the basic types and tools
- NKThreading: several threads, safely
- The NKCore examples
- The NKThreading examples

## Method descriptions

### NkSpinLock

```cpp
NkSpinLock()
```

Constructor (flag set to false, which means unlocked)

### Lock

```cpp
void Lock()
```

Blocking acquire, with exponential backoff

### TryLock

```cpp
nk_bool TryLock()
```

Non-blocking attempt to acquire

### Unlock

```cpp
void Unlock()
```

Releases the lock
