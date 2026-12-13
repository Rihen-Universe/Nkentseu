# NkSnprintf.h

`#include "NKCore/Text/NkSnprintf.h"`

## Functions

### NkVsnprintf

```cpp
int NkVsnprintf(char *buf, usize cap, const char *fmt, va_list ap) NK_PRINTF_FORMAT(3, 0)
```

Equivalent of vsnprintf(buf, cap, fmt, ap), without the C library.

### NkSnprintf

```cpp
int NkSnprintf(char *buf, usize cap, const char *fmt, ...) NK_PRINTF_FORMAT(3, 4)
```

Equivalent of snprintf(buf, cap, fmt, ...), without the C library.

## Macros

### NK_PRINTF_FORMAT

```cpp
#define NK_PRINTF_FORMAT(fmtIndex, firstArg)
```



