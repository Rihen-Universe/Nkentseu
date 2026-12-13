# NkProfiler.h

`#include "NKMemory/NkProfiler.h"`

## Types

- [nkentseu::memory::NkMemoryProfiler](../nkentseu-memory-nkmemoryprofiler/index.md)

## Aliases

### AllocCallback

```cpp
using AllocCallback = void (*)(void *ptr, nk_size size, const nk_char *tag) noexcept
```

Signature of a callback for an allocation notification

### FreeCallback

```cpp
using FreeCallback = void (*)(void *ptr, nk_size size) noexcept
```

Signature of a callback for a deallocation notification

### ReallocCallback

```cpp
using ReallocCallback = void (*)(void *oldPtr, void *newPtr, nk_size oldSize, nk_size newSize) noexcept
```

Signature of a callback for a reallocation notification

