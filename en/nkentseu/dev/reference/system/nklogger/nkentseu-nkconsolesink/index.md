# nkentseu::NkConsoleSink

Sink that writes the log messages to the console, with colors.

`#include "NKLogger/Sinks/NkConsoleSink.h"`

- Inherits : NkISink

## Tutorials

- Your first program with NKLogger
- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkConsoleSink

```cpp
NkConsoleSink()
```

Default constructor: standard output with colors on.

### NkConsoleSink

```cpp
explicit NkConsoleSink(NkConsoleStream stream, bool useColors = true)
```

Constructor with your own stream and color option.

### ~NkConsoleSink

```cpp
~NkConsoleSink() override
```

Destructor: makes sure everything is flushed before destruction.

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Writes a formatted message to the right console stream.

### Flush

```cpp
void Flush() override
```

Forces the immediate write of the console buffers.

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override
```

Sets the formatter used by this sink.

### SetPattern

```cpp
void SetPattern(const NkString &pattern) override
```

Sets the formatting pattern by creating a formatter inside.

### GetFormatter

```cpp
NkLoggerFormatter *GetFormatter() const override
```

Returns the formatter this sink uses now.

### GetPattern

```cpp
NkString GetPattern() const override
```

Returns the current formatting pattern.

### SetColorEnabled

```cpp
void SetColorEnabled(bool enable)
```

Turns the colors in the console output on or off.

### IsColorEnabled

```cpp
bool IsColorEnabled() const
```

Tells whether the colors are on for this sink.

### SetStream

```cpp
void SetStream(NkConsoleStream stream)
```

Sets the main console stream of this sink.

### GetStream

```cpp
NkConsoleStream GetStream() const
```

Returns the console stream set for this sink.

### SetUseStderrForErrors

```cpp
void SetUseStderrForErrors(bool enable)
```

Chooses whether the error levels go to the error stream.

### IsUsingStderrForErrors

```cpp
bool IsUsingStderrForErrors() const
```

Tells whether the sink sends the errors to the error stream.
