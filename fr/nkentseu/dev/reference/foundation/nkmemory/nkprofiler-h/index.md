# NkProfiler.h

`#include "NKMemory/NkProfiler.h"`

## Types

- [nkentseu::memory::NkMemoryProfiler](../nkentseu-memory-nkmemoryprofiler/index.md)

## Alias

### AllocCallback

```cpp
using AllocCallback = void (*)(void *ptr, nk_size size, const nk_char *tag) noexcept
```

Signature de callback pour notification d'allocation

### FreeCallback

```cpp
using FreeCallback = void (*)(void *ptr, nk_size size) noexcept
```

Signature de callback pour notification de libération

### ReallocCallback

```cpp
using ReallocCallback = void (*)(void *oldPtr, void *newPtr, nk_size oldSize, nk_size newSize) noexcept
```

Signature de callback pour notification de réallocation

