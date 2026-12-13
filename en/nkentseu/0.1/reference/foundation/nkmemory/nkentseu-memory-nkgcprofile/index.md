# nkentseu::memory::NkGcProfile

Profile of a garbage collector managed by the system

`#include "NKMemory/NKMemory.h"`


## Property descriptions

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



## Method descriptions

### NkGcProfile

```cpp
constexpr NkGcProfile() noexcept
```

Default constructor: zero initialization
