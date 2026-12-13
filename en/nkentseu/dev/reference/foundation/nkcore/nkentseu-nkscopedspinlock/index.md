# nkentseu::NkScopedSpinLock

Scope guard that manages an NkSpinLock with RAII

`#include "NKCore/NkAtomic.h"`


## Tutorials

- Your first program with NKThreading
- NKCore: the basic types and tools
- NKThreading: several threads, safely
- The NKCore examples
- The NKThreading examples

## Method descriptions

### NkScopedSpinLock

```cpp
explicit NkScopedSpinLock(NkSpinLock &lock)
```

Constructor: takes the lock at once

### ~NkScopedSpinLock

```cpp
~NkScopedSpinLock()
```

Destructor: releases the lock automatically

### NkScopedSpinLock

```cpp
NkScopedSpinLock(const NkScopedSpinLock &) = delete
```



### operator=

```cpp
NkScopedSpinLock &operator=(const NkScopedSpinLock &) = delete
```


