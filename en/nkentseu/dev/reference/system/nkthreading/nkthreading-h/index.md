# NKThreading.h

`#include "NKThreading/NKThreading.h"`

## Functions

### GetVersionString

```cpp
inline const nk_char *GetVersionString() noexcept
```

Readable version string for logs and debugging.

### Yield

```cpp
inline void Yield() noexcept
```

Gives up the CPU time to the scheduler on purpose.

### GetHardwareConcurrency

```cpp
inline nk_uint32 GetHardwareConcurrency() noexcept
```

Returns the number of logical cores available.

### Pause

```cpp
inline void Pause() noexcept
```

Pause instruction hint to improve spin loops.

### Yield

```cpp
inline void Yield() noexcept
```

Global alias for Yield() (compatibility).

### Pause

```cpp
inline void Pause() noexcept
```

Global alias for Pause() (compatibility).

### GetHardwareConcurrency

```cpp
inline nk_uint32 GetHardwareConcurrency() noexcept
```

Global alias for GetHardwareConcurrency() (compatibility).

## Aliases

### NkMutex

```cpp
using NkMutex = threading::NkMutex
```

Global alias for NkMutex (compatibility).

### NkRecursiveMutex

```cpp
using NkRecursiveMutex = threading::NkRecursiveMutex
```

Global alias for NkRecursiveMutex (compatibility).

### NkConditionVariable

```cpp
using NkConditionVariable = threading::NkConditionVariable
```

Global alias for NkConditionVariable (compatibility).

### NkSemaphore

```cpp
using NkSemaphore = threading::NkSemaphore
```

Global alias for NkSemaphore (compatibility).

### NkSharedMutex

```cpp
using NkSharedMutex = threading::NkSharedMutex
```

Global alias for NkSharedMutex (compatibility).

### NkBarrier

```cpp
using NkBarrier = threading::NkBarrier
```

Global alias for NkBarrier (compatibility).

### NkLatch

```cpp
using NkLatch = threading::NkLatch
```

Global alias for NkLatch (compatibility).

### NkEvent

```cpp
using NkEvent = threading::NkEvent
```

Global alias for NkEvent (compatibility).

### NkReaderWriterLock

```cpp
using NkReaderWriterLock = threading::NkReaderWriterLock
```

Global alias for NkReaderWriterLock (compatibility).

### NkReadLock

```cpp
using NkReadLock = threading::NkReadLock
```

Global alias for NkReadLock (compatibility).

### NkWriteLock

```cpp
using NkWriteLock = threading::NkWriteLock
```

Global alias for NkWriteLock (compatibility).

### NkThread

```cpp
using NkThread = threading::NkThread
```

Global alias for NkThread (compatibility).

### NkThreadLocal

```cpp
template <typename T> using NkThreadLocal = threading::NkThreadLocal<T>
```

Global alias template for NkThreadLocal (compatibility).

### NkThreadPool

```cpp
using NkThreadPool = threading::NkThreadPool
```

Global alias for NkThreadPool (compatibility).

### Task

```cpp
using Task = threading::Task
```

Global alias for Task (compatibility).

### NkFuture

```cpp
template <typename T> using NkFuture = threading::NkFuture<T>
```

Global alias template for NkFuture (compatibility).

### NkPromise

```cpp
template <typename T> using NkPromise = threading::NkPromise<T>
```

Global alias template for NkPromise (compatibility).

## Variables

### kVersionMajor

```cpp
constexpr nk_uint32 kVersionMajor = 2
```

Major version of the NKThreading module.

### kVersionMinor

```cpp
constexpr nk_uint32 kVersionMinor = 0
```

Minor version of the NKThreading module.

### kVersionPatch

```cpp
constexpr nk_uint32 kVersionPatch = 0
```

Patch version of the NKThreading module.

### kVersionEncoded

```cpp
constexpr nk_uint32 kVersionEncoded = (kVersionMajor << 16) | (kVersionMinor << 8) | kVersionPatch
```

Full version encoded in hexadecimal (0xMMmmpp).

