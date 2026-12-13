# NkSnprintf.h

`#include "NKCore/Text/NkSnprintf.h"`

## Fonctions

### NkVsnprintf

```cpp
int NkVsnprintf(char *buf, usize cap, const char *fmt, va_list ap) NK_PRINTF_FORMAT(3, 0)
```

Equivalent de vsnprintf(buf, cap, fmt, ap), sans libc.

### NkSnprintf

```cpp
int NkSnprintf(char *buf, usize cap, const char *fmt, ...) NK_PRINTF_FORMAT(3, 4)
```

Equivalent de snprintf(buf, cap, fmt, ...), sans libc.

## Macros

### NK_PRINTF_FORMAT

```cpp
#define NK_PRINTF_FORMAT(fmtIndex, firstArg)
```



