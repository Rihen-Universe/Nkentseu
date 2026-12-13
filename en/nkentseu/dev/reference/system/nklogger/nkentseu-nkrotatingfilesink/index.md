# nkentseu::NkRotatingFileSink

Sink that writes to a file and starts a new file when it gets too big.

`#include "NKLogger/Sinks/NkRotatingFileSink.h"`

- Inherits : NkFileSink

## Tutorials

- Your first program with NKLogger
- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkRotatingFileSink

```cpp
NkRotatingFileSink(const NkString &filename, usize maxSize, usize maxFiles)
```

Constructor with the settings of the rotation.

### ~NkRotatingFileSink

```cpp
~NkRotatingFileSink() override
```

Destructor: cleans up through NkFileSink.

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Writes a message and checks the rotation if needed.

### SetMaxSize

```cpp
void SetMaxSize(usize maxSize)
```

Sets the maximum size that starts a rotation.

### GetMaxSize

```cpp
usize GetMaxSize() const
```

Returns the maximum size that was set for the rotation.

### SetMaxFiles

```cpp
void SetMaxFiles(usize maxFiles)
```

Sets the maximum number of old files to keep.

### GetMaxFiles

```cpp
usize GetMaxFiles() const
```

Returns the maximum number of old files that was set.

### Rotate

```cpp
bool Rotate()
```

Forces the rotation of the file, whatever the current size.
