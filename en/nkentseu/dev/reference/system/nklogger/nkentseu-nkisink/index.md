# nkentseu::NkISink

Base interface of all the logging sinks (destinations).

`#include "NKLogger/NkSink.h"`

## Hierarchy

- Base classes : none
- Derived classes : nkentseu::NkConsoleSink, nkentseu::NkDistributingSink, nkentseu::NkFileSink, nkentseu::NkNullSink

## Members

### ~NkISink

```cpp
virtual ~NkISink()
```

Default virtual destructor.

### Log

```cpp
virtual void Log(const NkLogMessage &message) = 0
```

Writes a log message to the destination of the sink.

### Flush

```cpp
virtual void Flush() = 0
```

Forces the immediate write of the buffered data.

### SetFormatter

```cpp
virtual void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) = 0
```

Sets the formatter used by this sink.

### SetPattern

```cpp
virtual void SetPattern(const NkString &pattern) = 0
```

Sets the formatting pattern by creating a formatter inside.

### GetFormatter

```cpp
virtual NkLoggerFormatter *GetFormatter() const = 0
```

Returns the formatter this sink uses now.

### GetPattern

```cpp
virtual NkString GetPattern() const = 0
```

Returns the current formatting pattern.

### SetLevel

```cpp
virtual void SetLevel(NkLogLevel level)
```

Sets the minimum log level for this sink.

### GetLevel

```cpp
virtual NkLogLevel GetLevel() const
```

Returns the minimum log level set for this sink.

### ShouldLog

```cpp
virtual bool ShouldLog(NkLogLevel level) const
```

Tells whether a given log level should be handled by this sink.

### SetEnabled

```cpp
virtual void SetEnabled(bool enabled)
```

Enables or disables this sink for a while, without removing it.

### IsEnabled

```cpp
virtual bool IsEnabled() const
```

Tells whether this sink is enabled now.

### GetName

```cpp
virtual NkString GetName() const
```

Returns the name that identifies this sink.

### SetName

```cpp
virtual void SetName(const NkString &name)
```

Sets the name that identifies this sink.
