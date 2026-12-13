# nkentseu::NkLog

Default singleton logger with a fluent API for simple use.

`#include "NKLogger/NkLog.h"`

- Inherits : NkLogger

## Tutorials

- Your first program with NKLogger
- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### Instance

```cpp
static NkLog& Instance()
```

Returns the singleton instance of the default logger.

### Initialize

```cpp
static void Initialize( const NkString& name = "default", const NkString& pattern = NkLoggerFormatter::NK_DETAILED_PATTERN, NkLogLevel level = NkLogLevel::NK_INFO )
```

Sets up the default logger with your own settings.

### Shutdown

```cpp
static void Shutdown()
```

Cleans up and prepares the default logger for destruction.

### Named

```cpp
NkLog& Named(const NkString& name)
```

Sets the name of the logger and returns *this so calls can be chained.

### Level

```cpp
NkLog& Level(NkLogLevel level)
```

Sets the minimum log level and returns *this so calls can be chained.

### Pattern

```cpp
NkLog& Pattern(const NkString& pattern)
```

Sets the formatting pattern and returns *this so calls can be chained.

### Source

```cpp
NkLog& Source(const char* sourceFile = nullptr, uint32 sourceLine = 0, const char* functionName = nullptr) override
```

Sets the source information and returns *this so calls can be chained.
