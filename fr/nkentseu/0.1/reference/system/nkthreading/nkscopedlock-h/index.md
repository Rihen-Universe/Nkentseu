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
using NkLockGuard = nkentseu::threading::NkLockGuard
```

Alias global pour NkLockGuard (compatibilité legacy).

### NkScopedLock

```cpp
template <typename T> using NkScopedLock = nkentseu::threading::NkScopedLock<T>
```

Alias global template pour NkScopedLock (compatibilité legacy).

