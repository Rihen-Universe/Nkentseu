# NKThreading.h

`#include "NKThreading/NKThreading.h"`

## Fonctions

### GetVersionString

```cpp
inline const nk_char *GetVersionString() noexcept
```

Chaîne de version lisible pour logging/debugging.

### Yield

```cpp
inline void Yield() noexcept
```

Cède volontairement le temps CPU au scheduler.

### GetHardwareConcurrency

```cpp
inline nk_uint32 GetHardwareConcurrency() noexcept
```

Récupère le nombre de cores logiques disponibles.

### Pause

```cpp
inline void Pause() noexcept
```

Pause instruction hint pour optimiser les boucles de spin.

### Yield

```cpp
inline void Yield() noexcept
```

Alias global pour Yield() (compatibilité legacy).

### Pause

```cpp
inline void Pause() noexcept
```

Alias global pour Pause() (compatibilité legacy).

### GetHardwareConcurrency

```cpp
inline nk_uint32 GetHardwareConcurrency() noexcept
```

Alias global pour GetHardwareConcurrency() (compatibilité legacy).

## Alias

### NkMutex

```cpp
using NkMutex = threading::NkMutex
```

Alias global pour NkMutex (compatibilité legacy).

### NkRecursiveMutex

```cpp
using NkRecursiveMutex = threading::NkRecursiveMutex
```

Alias global pour NkRecursiveMutex (compatibilité legacy).

### NkConditionVariable

```cpp
using NkConditionVariable = threading::NkConditionVariable
```

Alias global pour NkConditionVariable (compatibilité legacy).

### NkSemaphore

```cpp
using NkSemaphore = threading::NkSemaphore
```

Alias global pour NkSemaphore (compatibilité legacy).

### NkSharedMutex

```cpp
using NkSharedMutex = threading::NkSharedMutex
```

Alias global pour NkSharedMutex (compatibilité legacy).

### NkBarrier

```cpp
using NkBarrier = threading::NkBarrier
```

Alias global pour NkBarrier (compatibilité legacy).

### NkLatch

```cpp
using NkLatch = threading::NkLatch
```

Alias global pour NkLatch (compatibilité legacy).

### NkEvent

```cpp
using NkEvent = threading::NkEvent
```

Alias global pour NkEvent (compatibilité legacy).

### NkReaderWriterLock

```cpp
using NkReaderWriterLock = threading::NkReaderWriterLock
```

Alias global pour NkReaderWriterLock (compatibilité legacy).

### NkReadLock

```cpp
using NkReadLock = threading::NkReadLock
```

Alias global pour NkReadLock (compatibilité legacy).

### NkWriteLock

```cpp
using NkWriteLock = threading::NkWriteLock
```

Alias global pour NkWriteLock (compatibilité legacy).

### NkThread

```cpp
using NkThread = threading::NkThread
```

Alias global pour NkThread (compatibilité legacy).

### NkThreadLocal

```cpp
template <typename T> using NkThreadLocal = threading::NkThreadLocal<T>
```

Alias global template pour NkThreadLocal (compatibilité legacy).

### NkThreadPool

```cpp
using NkThreadPool = threading::NkThreadPool
```

Alias global pour NkThreadPool (compatibilité legacy).

### Task

```cpp
using Task = threading::Task
```

Alias global pour Task (compatibilité legacy).

### NkFuture

```cpp
template <typename T> using NkFuture = threading::NkFuture<T>
```

Alias global template pour NkFuture (compatibilité legacy).

### NkPromise

```cpp
template <typename T> using NkPromise = threading::NkPromise<T>
```

Alias global template pour NkPromise (compatibilité legacy).

## Variables

### kVersionMajor

```cpp
constexpr nk_uint32 kVersionMajor = 2
```

Version majeure du module NKThreading.

### kVersionMinor

```cpp
constexpr nk_uint32 kVersionMinor = 0
```

Version mineure du module NKThreading.

### kVersionPatch

```cpp
constexpr nk_uint32 kVersionPatch = 0
```

Version de patch du module NKThreading.

### kVersionEncoded

```cpp
constexpr nk_uint32 kVersionEncoded = (kVersionMajor << 16) | (kVersionMinor << 8) | kVersionPatch
```

Version complète encodée en hexadécimal (0xMMmmpp).

