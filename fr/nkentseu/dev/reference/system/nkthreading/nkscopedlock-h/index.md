# NkScopedLock.h

`#include "NKThreading/NkScopedLock.h"`

## Types

- [nkentseu::threading::NkScopedLock](../nkentseu-threading-nkscopedlock/index.md)

## Alias

### NkLockGuard

```cpp
using NkLockGuard = NkScopedLock<NkMutex>
```

Alias court pour NkScopedLock<NkMutex>.

### NkLockGuard

```cpp
using NkLockGuard = threading::NkLockGuard
```

Alias pour NkLockGuard (compatibilité legacy).

### NkScopedLock

```cpp
template <typename T> using NkScopedLock = threading::NkScopedLock<T>
```

Alias template pour NkScopedLock (compatibilité legacy).

