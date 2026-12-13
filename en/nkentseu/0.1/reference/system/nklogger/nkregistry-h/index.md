# NkRegistry.h

`#include "NKLogger/NkRegistry.h"`

## Types

- [nkentseu::NkRegistry](../nkentseu-nkregistry/index.md)

## Functions

### GetLogger

```cpp
memory::NkSharedPtr<NkLogger> GetLogger(const NkString &name)
```

Returns a logger by its name.

### GetDefaultLogger

```cpp
memory::NkSharedPtr<NkLogger> GetDefaultLogger()
```

Returns the default logger.

### CreateLogger

```cpp
memory::NkSharedPtr<NkLogger> CreateLogger(const NkString &name)
```

Creates a logger with a given name.

### DropAll

```cpp
void DropAll()
```

Removes all the loggers.

### Drop

```cpp
void Drop(const NkString &name)
```

Removes one given logger.

