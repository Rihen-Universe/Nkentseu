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
using NkLockGuard = threading::NkLockGuard
```

Alias for NkLockGuard (compatibility).

### NkScopedLock

```cpp
template <typename T> using NkScopedLock = threading::NkScopedLock<T>
```

Alias template for NkScopedLock (compatibility).

