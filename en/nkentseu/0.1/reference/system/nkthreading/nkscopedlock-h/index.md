# NkScopedLock.h

`#include "NKThreading/NkScopedLock.h"`

## Types

- [nkentseu::threading::NkScopedLock](../nkentseu-threading-nkscopedlock/index.md)

## Aliases

### NkLockGuard

```cpp
using NkLockGuard = NkScopedLock<NkMutex>
```

Short alias for NkScopedLock<NkMutex>.

### NkLockGuard

```cpp
using NkLockGuard = nkentseu::threading::NkLockGuard
```

Global alias for NkLockGuard (compatibility).

### NkScopedLock

```cpp
template <typename T> using NkScopedLock = nkentseu::threading::NkScopedLock<T>
```

Global alias template for NkScopedLock (compatibility).

