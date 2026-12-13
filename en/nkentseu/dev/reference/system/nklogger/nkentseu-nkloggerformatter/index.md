# nkentseu::NkLoggerFormatter

Formats the log messages with a pattern you can configure.

`#include "NKLogger/NkLoggerFormatter.h"`


## Tutorials

- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkLoggerFormatter

```cpp
NkLoggerFormatter()
```

Default constructor: uses NK_DEFAULT_PATTERN.

### NkLoggerFormatter

```cpp
explicit NkLoggerFormatter(const NkString &pattern)
```

Constructor with your own pattern.

### ~NkLoggerFormatter

```cpp
~NkLoggerFormatter() = default
```

Default destructor.

### SetPattern

```cpp
void SetPattern(const NkString &pattern)
```

Sets a new formatting pattern.

### GetPattern

```cpp
const NkString &GetPattern() const
```

Returns the current formatting pattern.

### Format

```cpp
NkString Format(const NkLogMessage &message)
```

Formats a log message without colors.

### Format

```cpp
NkString Format(const NkLogMessage &message, bool useColors)
```

Formats a log message, with colors if you ask for them.

## Constant descriptions

### NK_DEFAULT_PATTERN

```cpp
static const char *NK_DEFAULT_PATTERN
```

Default pattern: a balance between readability and information.

### NK_SIMPLE_PATTERN

```cpp
static const char *NK_SIMPLE_PATTERN
```

Minimal pattern: only the message.

### NK_DETAILED_PATTERN

```cpp
static const char *NK_DETAILED_PATTERN
```

Detailed pattern: all the debug information.

### NK_NKENTSEU_PATTERN

```cpp
static const char *NK_NKENTSEU_PATTERN
```

NKENTSEU pattern: with colors through %^%L%$.

### NK_COLOR_PATTERN

```cpp
static const char *NK_COLOR_PATTERN
```

Console pattern: colors around the log level only.

### NK_JSON_PATTERN

```cpp
static const char *NK_JSON_PATTERN
```

JSON pattern: to feed metric systems.

### NK_SHORT_PATTERN

```cpp
static const char *NK_SHORT_PATTERN
```

Short pattern for production: "12:34:56 INF Message".

### NK_ISO8601_PATTERN

```cpp
static const char *NK_ISO8601_PATTERN
```

ISO 8601 pattern: "2026-01-01T12:34:56.789Z [INF] Message".

### NK_SYSLOG_PATTERN

```cpp
static const char *NK_SYSLOG_PATTERN
```

Syslog pattern: "Jan 01 12:34:56 hostname logger[12345]: Message".
