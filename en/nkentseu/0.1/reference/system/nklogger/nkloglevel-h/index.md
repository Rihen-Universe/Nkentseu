# NkLogLevel.h

`#include "NKLogger/NkLogLevel.h"`

## Types

- [nkentseu::NkLogLevel](../nkentseu-nkloglevel/index.md)

## Functions

### NkLogLevelToString

```cpp
const char *NkLogLevelToString(NkLogLevel level)
```

Turns a NkLogLevel into a readable string.

### NkLogLevelToShortString

```cpp
const char *NkLogLevelToShortString(NkLogLevel level)
```

Turns a NkLogLevel into a short string (3 capital letters).

### NkStringToLogLevel

```cpp
NkLogLevel NkStringToLogLevel(const char *str)
```

Turns a string into a NkLogLevel (not case sensitive).

### NkShortStringToLogLevel

```cpp
NkLogLevel NkShortStringToLogLevel(const char *str)
```

Turns a short string (3 letters) into a NkLogLevel.

### NkLogLevelToANSIColor

```cpp
const char *NkLogLevelToANSIColor(NkLogLevel level)
```

Returns the ANSI color code for a Unix or Linux console.

### NkLogLevelToWindowsColor

```cpp
uint16 NkLogLevelToWindowsColor(NkLogLevel level)
```

Returns the Windows console color code for native display.

### NkLogLevelIsEnabled

```cpp
bool NkLogLevelIsEnabled(NkLogLevel level, NkLogLevel threshold)
```

Tells whether a log level is enabled for a given threshold.

