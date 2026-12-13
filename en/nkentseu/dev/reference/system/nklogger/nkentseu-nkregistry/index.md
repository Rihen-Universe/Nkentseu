# nkentseu::NkRegistry



`#include "NKLogger/NkRegistry.h"`


## Tutorials

- Your first program with NKLogger
- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### Instance

```cpp
static NkRegistry &Instance()
```

Returns the singleton instance of the registry.

### Initialize

```cpp
static void Initialize()
```

Sets up the registry with default settings.

### Shutdown

```cpp
static void Shutdown()
```

Cleans up the registry (destroys all the loggers).

### Register

```cpp
bool Register(memory::NkSharedPtr<NkLogger> logger)
```

Adds a logger to the registry.

### Unregister

```cpp
bool Unregister(const NkString &name)
```

Removes a logger from the registry.

### Get

```cpp
memory::NkSharedPtr<NkLogger> Get(const NkString &name)
```

Returns a logger by its name.

### GetOrCreate

```cpp
memory::NkSharedPtr<NkLogger> GetOrCreate(const NkString &name)
```

Returns a logger by its name (creates it if it does not exist).

### Exists

```cpp
bool Exists(const NkString &name) const
```

Tells whether a logger exists.

### Clear

```cpp
void Clear()
```

Removes all the loggers from the registry.

### GetLoggerNames

```cpp
NkVector<NkString> GetLoggerNames() const
```

Returns the list of the names of all the loggers.

### GetLoggerCount

```cpp
usize GetLoggerCount() const
```

Returns the number of registered loggers.

### SetGlobalLevel

```cpp
void SetGlobalLevel(NkLogLevel level)
```

Sets the global log level.

### GetGlobalLevel

```cpp
NkLogLevel GetGlobalLevel() const
```

Returns the global log level.

### SetGlobalPattern

```cpp
void SetGlobalPattern(const NkString &pattern)
```

Sets the global pattern.

### GetGlobalPattern

```cpp
NkString GetGlobalPattern() const
```

Returns the global pattern.

### FlushAll

```cpp
void FlushAll()
```

Forces all the loggers to flush.

### SetDefaultLogger

```cpp
void SetDefaultLogger(memory::NkSharedPtr<NkLogger> logger)
```

Sets the default logger.

### GetDefaultLogger

```cpp
memory::NkSharedPtr<NkLogger> GetDefaultLogger()
```

Returns the default logger.

### CreateDefaultLogger

```cpp
memory::NkSharedPtr<NkLogger> CreateDefaultLogger()
```

Creates a default logger with a console sink.
