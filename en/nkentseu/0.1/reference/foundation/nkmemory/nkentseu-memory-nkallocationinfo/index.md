# nkentseu::memory::NkAllocationInfo

Metadata of an allocation, for tracking

`#include "NKMemory/NkTracker.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### userPtr

```cpp
void *userPtr
```

Pointer returned to the user (can be aligned)

### basePtr

```cpp
void *basePtr
```

Raw pointer returned by the allocator (the real base)

### size

```cpp
nk_size size
```

Size of the allocation in bytes

### count

```cpp
nk_size count
```

Number of elements (for array allocations)

### alignment

```cpp
nk_size alignment
```

Alignment required for this allocation

### tag

```cpp
nk_uint8 tag
```

Memory tag for categorization (NkMemoryTag cast to uint8)

### file

```cpp
const nk_char *file
```

Source file of the allocation call (not owned)

### line

```cpp
nk_int32 line
```

Line number of the allocation call

### function

```cpp
const nk_char *function
```

Function that contains the allocation call (not owned)

### name

```cpp
const nk_char *name
```

Optional name for the allocation (for example "TextureCache", not owned)

### timestamp

```cpp
nk_uint64 timestamp
```

Timestamp of the allocation (system ticks or relative time)

### threadId

```cpp
nk_uint32 threadId
```

ID of the thread that made the allocation

### NkAllocationInfo

```cpp
constexpr NkAllocationInfo() noexcept
```

Default constructor: zero initialization

### Make

```cpp
static NkAllocationInfo Make(void *ptr, nk_size sz, NkMemoryTag memoryTag, const nk_char *srcFile, nk_int32 srcLine, const nk_char *srcFunc) noexcept
```

Quick construction helper for common use
