# NkSharedMutex.h

`#include "NKThreading/NkSharedMutex.h"`

## Alias

### NkSharedMutex

```cpp
using NkSharedMutex = NkReaderWriterLock
```

Alias pour NkReaderWriterLock avec sémantique shared_mutex.

### NkSharedLock

```cpp
using NkSharedLock = NkReadLock
```

Alias pour NkReadLock avec sémantique shared_lock.

### NkUniqueLock

```cpp
using NkUniqueLock = NkWriteLock
```

Alias pour NkWriteLock avec sémantique unique_lock.

### NkSharedMutex

```cpp
using NkSharedMutex = ::nkentseu::threading::NkSharedMutex
```

Alias de compatibilité legacy pour NkSharedMutex.

### NkSharedLock

```cpp
using NkSharedLock = ::nkentseu::threading::NkSharedLock
```

Alias de compatibilité legacy pour NkSharedLock.

### NkUniqueLock

```cpp
using NkUniqueLock = ::nkentseu::threading::NkUniqueLock
```

Alias de compatibilité legacy pour NkUniqueLock.

