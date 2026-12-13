# nkentseu::NkSpinLock

Spin lock with exponential backoff to reduce contention

`#include "NKCore/NkAtomic.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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
