# nkentseu::NkLogger

Main class of the logging system, with support for several sinks.

`#include "NKLogger/NkLogger.h"`

- Inherited by : nkentseu::NkLog, nkentseu::NkAsyncLogger

## Tutorials

- Your first program with NKLogger
- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkLogger

```cpp
explicit NkLogger(const NkString& name)
```

Constructor with the name that identifies the logger.

### ~NkLogger

```cpp
~NkLogger()
```

Destructor: flushes and cleans up the resources.

### AddSink

```cpp
void AddSink(memory::NkSharedPtr<NkISink> sink)
```

Adds a sink to the list of destinations of this logger.

### ClearSinks

```cpp
void ClearSinks()
```

Removes all the sinks attached to this logger.

### GetSinkCount

```cpp
usize GetSinkCount() const
```

Returns the number of sinks currently attached.

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter)
```

Sets the formatter used by all the sinks of this logger.

### SetPattern

```cpp
void SetPattern(const NkString& pattern)
```

Sets the formatting pattern by creating a formatter inside.

### SetLevel

```cpp
void SetLevel(NkLogLevel level)
```

Sets the minimum log level for this logger.

### GetLevel

```cpp
NkLogLevel GetLevel() const
```

Returns the minimum log level that was set.

### ShouldLog

```cpp
bool ShouldLog(NkLogLevel level) const
```

Tells whether a given log level should be handled.

### Log

```cpp
template<typename... Args> void Log(NkLogLevel level, NkStringView format, Args&&... args)
```

Typed log with positional formatting and a variable number of arguments.

### Trace

```cpp
template<typename... Args> void Trace(NkStringView format, Args&&... args)
```

Trace log with positional formatting.

### Debug

```cpp
template<typename... Args> void Debug(NkStringView format, Args&&... args)
```

Debug log with positional formatting.

### Info

```cpp
template<typename... Args> void Info(NkStringView format, Args&&... args)
```

Info log with positional formatting.

### Warn

```cpp
template<typename... Args> void Warn(NkStringView format, Args&&... args)
```

Warning log with positional formatting.

### Error

```cpp
template<typename... Args> void Error(NkStringView format, Args&&... args)
```

Error log with positional formatting.

### Critical

```cpp
template<typename... Args> void Critical(NkStringView format, Args&&... args)
```

Critical log with positional formatting.

### Fatal

```cpp
template<typename... Args> void Fatal(NkStringView format, Args&&... args)
```

Fatal log with positional formatting.

### Logf

```cpp
template<typename... Args> void Logf(NkLogLevel level, const char* format, Args&&... args)
```

Log with a printf style format string and a variable number of arguments.

### Logf

```cpp
template<typename... Args> void Logf(NkLogLevel level, const char* file, int line, const char* func, const char* format, Args&&... args)
```

Printf style log with explicit source information.

### Tracef

```cpp
template<typename... Args> void Tracef(const char* format, Args&&... args)
```



### Debugf

```cpp
template<typename... Args> void Debugf(const char* format, Args&&... args)
```



### Infof

```cpp
template<typename... Args> void Infof(const char* format, Args&&... args)
```



### Warnf

```cpp
template<typename... Args> void Warnf(const char* format, Args&&... args)
```



### Errorf

```cpp
template<typename... Args> void Errorf(const char* format, Args&&... args)
```



### Criticalf

```cpp
template<typename... Args> void Criticalf(const char* format, Args&&... args)
```



### Fatalf

```cpp
template<typename... Args> void Fatalf(const char* format, Args&&... args)
```



### Log

```cpp
void Log(NkLogLevel level)
```

Log with a literal message and an explicit level.

### Trace

```cpp
void Trace()
```

Trace log with a literal message.

### Debug

```cpp
void Debug()
```

Debug log with a literal message.

### Info

```cpp
void Info()
```

Info log with a literal message.

### Warn

```cpp
void Warn()
```

Warning log with a literal message.

### Error

```cpp
void Error()
```

Error log with a literal message.

### Critical

```cpp
void Critical()
```

Critical log with a literal message.

### Fatal

```cpp
void Fatal()
```

Fatal log with a literal message.

### Logf

```cpp
void Logf(NkLogLevel level)
```

Log with a literal message and an explicit level.

### Tracef

```cpp
void Tracef()
```

Trace log with a literal message.

### Debugf

```cpp
void Debugf()
```

Debug log with a literal message.

### Infof

```cpp
void Infof()
```

Info log with a literal message.

### Warnf

```cpp
void Warnf()
```

Warning log with a literal message.

### Errorf

```cpp
void Errorf()
```

Error log with a literal message.

### Criticalf

```cpp
void Criticalf()
```

Critical log with a literal message.

### Fatalf

```cpp
void Fatalf()
```

Fatal log with a literal message.

### Source

```cpp
virtual NkLogger& Source(const char* sourceFile = nullptr, uint32 sourceLine = 0, const char* functionName = nullptr)
```

Sets the source information for the next log.

### Flush

```cpp
virtual void Flush()
```

Forces the immediate write of the buffers of all the sinks.

### GetName

```cpp
const NkString& GetName() const
```

Returns the name that identifies this logger.

### IsEnabled

```cpp
bool IsEnabled() const
```

Tells whether this logger is enabled now.

### SetEnabled

```cpp
void SetEnabled(bool enabled)
```

Enables or disables this logger for a while.
