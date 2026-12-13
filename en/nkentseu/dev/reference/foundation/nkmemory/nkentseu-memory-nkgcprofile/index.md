# nkentseu::memory::NkGcProfile

Profile of a garbage collector managed by the system

`#include "NKMemory/NKMemory.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### Id

```cpp
nk_uint64 Id
```



### Name

```cpp
nk_char Name[64]
```



### ObjectCount

```cpp
nk_size ObjectCount
```



### Allocator

```cpp
NkAllocator *Allocator
```



### IsDefault

```cpp
nk_bool IsDefault
```



### NkGcProfile

```cpp
constexpr NkGcProfile() noexcept
```

Default constructor: zero initialization
