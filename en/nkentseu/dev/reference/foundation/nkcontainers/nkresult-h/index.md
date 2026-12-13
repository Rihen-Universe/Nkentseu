# NkResult.h

`#include "NKContainers/Utilities/NkResult.h"`

## Types

- [nkentseu::NkSuccess](../nkentseu-nksuccess/index.md)
- [nkentseu::NkError](../nkentseu-nkerror/index.md)
- [nkentseu::NkResult](../nkentseu-nkresult/index.md)
- [nkentseu::NkSimpleError](../nkentseu-nksimpleerror/index.md)

## Functions

### NkOk

```cpp
template <typename T> NkSuccess<typename traits::NkDecayT<T>> NkOk(T &&value)
```

Helper to create a NkSuccess with type deduction

### NkErr

```cpp
template <typename E> NkError<typename traits::NkDecayT<E>> NkErr(E &&error)
```

Helper to create a NkError with type deduction

## Aliases

### NkSimpleResult

```cpp
template <typename T> using NkSimpleResult = NkResult<T, NkSimpleError>
```

Handy alias for Result with NkSimpleError

## Macros

### NKENTSEU_CONTAINERS_USE_CORE_RESULT

```cpp
#define NKENTSEU_CONTAINERS_USE_CORE_RESULT
```



### NKENTSEU_CONSTRUCT_VALUE

```cpp
#define NKENTSEU_CONSTRUCT_VALUE(ptr, ...)
```



### NKENTSEU_CONSTRUCT_ERROR

```cpp
#define NKENTSEU_CONSTRUCT_ERROR(ptr, ...)
```



### NKENTSEU_DESTROY_VALUE

```cpp
#define NKENTSEU_DESTROY_VALUE(ptr)
```



### NKENTSEU_DESTROY_ERROR

```cpp
#define NKENTSEU_DESTROY_ERROR(ptr)
```



### NKENTSEU_CONTAINERS_TRY

```cpp
#define NKENTSEU_CONTAINERS_TRY(expr)
```

Macro for a quick return on error (like the Rust ? operator)

### NKENTSEU_CONTAINERS_TRY_RET

```cpp
#define NKENTSEU_CONTAINERS_TRY_RET(expr)
```

Simplified version of TRY for direct returns

