# NkVectorError.h

`#include "NKContainers/Sequential/NkVectorError.h"`

## Types

- [nkentseu::errors::NkVectorError](../nkentseu-errors-nkvectorerror/index.md)

## Functions

### NkVectorErrorToString

```cpp
const nk_char *NkVectorErrorToString(NkVectorError error) NKENTSEU_NOEXCEPT
```

Converts a NkVectorError code into a readable string.

## Macros

### NKENTSEU_CONTAINERS_THROW_OUT_OF_RANGE

```cpp
#define NKENTSEU_CONTAINERS_THROW_OUT_OF_RANGE(index, size)
```

Macro to report an out-of-range index error.

### NKENTSEU_CONTAINERS_THROW_BAD_ALLOC

```cpp
#define NKENTSEU_CONTAINERS_THROW_BAD_ALLOC(size)
```

Macro to report a memory allocation failure.

### NKENTSEU_CONTAINERS_THROW_LENGTH_ERROR

```cpp
#define NKENTSEU_CONTAINERS_THROW_LENGTH_ERROR(msg)
```

Macro to report a container length error.

