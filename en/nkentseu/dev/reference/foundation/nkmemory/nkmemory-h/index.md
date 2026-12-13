# NKMemory.h

`#include "NKMemory/NKMemory.h"`

## Types

- [nkentseu::memory::NkMemoryStats](../nkentseu-memory-nkmemorystats/index.md)
- [nkentseu::memory::NkGcProfile](../nkentseu-memory-nkgcprofile/index.md)
- [nkentseu::memory::NkMemorySystem](../nkentseu-memory-nkmemorysystem/index.md)

## Functions

### NkGeneralGc

```cpp
inline NkGarbageCollector &NkGeneralGc() noexcept
```

Quick access to the default garbage collector

## Macros

### NK_MEMORY_SYSTEM

```cpp
#define NK_MEMORY_SYSTEM
```

Short access to the NkMemorySystem singleton

### NK_GC_GENERAL

```cpp
#define NK_GC_GENERAL
```

Short access to the default garbage collector

### NK_MEM_ALLOC

```cpp
#define NK_MEM_ALLOC(bytes)
```

Allocates raw memory with automatic tracking

### NK_MEM_FREE

```cpp
#define NK_MEM_FREE(ptr)
```

Frees memory allocated through NK_MEM_ALLOC

### NK_MEM_NEW

```cpp
#define NK_MEM_NEW(T, ...)
```

Allocates and constructs an object of type T with tracking

### NK_MEM_DELETE

```cpp
#define NK_MEM_DELETE(ptr)
```

Destroys and frees an object created through NK_MEM_NEW

### NK_MEM_NEW_ARRAY

```cpp
#define NK_MEM_NEW_ARRAY(T, count)
```

Allocates and constructs an array of objects of type T

### NK_MEM_DELETE_ARRAY

```cpp
#define NK_MEM_DELETE_ARRAY(ptr)
```

Destroys and frees an array created through NK_MEM_NEW_ARRAY

