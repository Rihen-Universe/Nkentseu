# NkUtils.h

`#include "NKMemory/NkUtils.h"`

## Functions

### NkIsPowerOfTwo

```cpp
nk_bool NkIsPowerOfTwo(nk_size value) noexcept
```

Returns true if value is a power of 2.

### NkIsAlignedPtr

```cpp
nk_bool NkIsAlignedPtr(const void *ptr, nk_size alignment) noexcept
```

Returns true if ptr is aligned on alignment (a power of 2).

### NkMemSet

```cpp
void *NkMemSet(void *destination, nk_int32 value, nk_size size) noexcept
```



### NkMemCopy

```cpp
void *NkMemCopy(void *destination, const void *source, nk_size size) noexcept
```



### NkMemMove

```cpp
void *NkMemMove(void *destination, const void *source, nk_size size) noexcept
```



### NkMemCompare

```cpp
nk_int32 NkMemCompare(const void *a, const void *b, nk_size size) noexcept
```



### NkMemZero

```cpp
void *NkMemZero(void *destination, nk_size size) noexcept
```

Sets size bytes of destination to 0.

