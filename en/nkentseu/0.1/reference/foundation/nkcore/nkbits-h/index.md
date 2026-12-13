# NkBits.h

`#include "NKCore/NkBits.h"`

## Types

- [nkentseu::NkBits](../nkentseu-nkbits/index.md)

## Functions

### NK_CTZ32

```cpp
static nkentseu::nk_uint32 NK_CTZ32(nkentseu::nk_uint32 x)
```

Counts the consecutive zeros from the lowest bit

### NK_CTZ64

```cpp
static nkentseu::nk_uint32 NK_CTZ64(nkentseu::nk_uint64 x)
```

Counts the consecutive zeros from the lowest bit (64-bit)

### NK_CLZ32

```cpp
static nkentseu::nk_uint32 NK_CLZ32(nkentseu::nk_uint32 x)
```

Counts the consecutive zeros from the highest bit

### NK_CLZ64

```cpp
static nkentseu::nk_uint32 NK_CLZ64(nkentseu::nk_uint64 x)
```

Counts the consecutive zeros from the highest bit (64-bit)

## Macros

### NK_POPCOUNT32

```cpp
#define NK_POPCOUNT32(x)
```

Counts the bits set to 1 in a 32-bit integer

### NK_POPCOUNT64

```cpp
#define NK_POPCOUNT64(x)
```



### NK_BYTESWAP16

```cpp
#define NK_BYTESWAP16(x)
```

Reverses the order of the two bytes of a 16-bit value

### NK_BYTESWAP32

```cpp
#define NK_BYTESWAP32(x)
```



### NK_BYTESWAP64

```cpp
#define NK_BYTESWAP64(x)
```



