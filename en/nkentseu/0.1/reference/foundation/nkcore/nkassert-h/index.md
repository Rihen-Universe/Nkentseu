# NkAssert.h

`#include "NKCore/Assert/NkAssert.h"`

## Macros

### NKENTSEU_ASSERT_IMPL

```cpp
#define NKENTSEU_ASSERT_IMPL(condition, message, file, line, func)
```

Internal implementation of the assertion macros

### NKENTSEU_ASSERT_MSG

```cpp
#define NKENTSEU_ASSERT_MSG(condition, message)
```

Assertion with a custom message

### NKENTSEU_ASSERT

```cpp
#define NKENTSEU_ASSERT(condition)
```

Basic assertion without a custom message

### NKENTSEU_VERIFY

```cpp
#define NKENTSEU_VERIFY(expression)
```

Check that always runs, even in release mode

### NKENTSEU_VERIFY_MSG

```cpp
#define NKENTSEU_VERIFY_MSG(expression, message)
```

Check that always runs, with a custom message

### NKENTSEU_STATIC_ASSERT

```cpp
#define NKENTSEU_STATIC_ASSERT(name, condition, message)
```

Portable macro for a compile-time assertion

### NKENTSEU_STATIC_ASSERT_JOIN

```cpp
#define NKENTSEU_STATIC_ASSERT_JOIN(a, b)
```



### NKENTSEU_STATIC_ASSERT_JOIN_IMPL

```cpp
#define NKENTSEU_STATIC_ASSERT_JOIN_IMPL(a, b)
```



