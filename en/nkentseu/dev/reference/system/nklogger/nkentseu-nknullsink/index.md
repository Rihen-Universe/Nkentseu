# nkentseu::NkNullSink

Null sink that ignores all the log messages.

`#include "NKLogger/Sinks/NkNullSink.h"`

- Inherits : NkISink

## Tutorials

- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkNullSink

```cpp
NkNullSink()
```

Default constructor: nothing to set up.

### ~NkNullSink

```cpp
~NkNullSink() override
```

Default destructor: nothing to clean up.

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Ignores the log message without a word (does nothing).

### Flush

```cpp
void Flush() override
```

Does nothing: this sink has no buffer to flush.

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override
```

Ignores the given formatter (does nothing).

### SetPattern

```cpp
void SetPattern(const NkString &pattern) override
```

Ignores the given pattern (does nothing).

### GetFormatter

```cpp
NkLoggerFormatter *GetFormatter() const override
```

Returns nullptr: no formatter is tied to this sink.

### GetPattern

```cpp
NkString GetPattern() const override
```

Returns an empty string: no pattern is tied to this sink.
