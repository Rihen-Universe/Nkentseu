# nkentseu::NkFileSink

Sink that writes the log messages in a file.

`#include "NKLogger/Sinks/NkFileSink.h"`

- Inherits : NkISink
- Inherited by : nkentseu::NkDailyFileSink, nkentseu::NkRotatingFileSink

## Tutorials

- Your first program with NKLogger
- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkFileSink

```cpp
explicit NkFileSink(const NkString &filename, bool truncate = false)
```

Constructor with a file path and an opening mode.

### ~NkFileSink

```cpp
~NkFileSink() override
```

Destructor: makes sure the file is closed.

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Writes a formatted message in the log file.

### Flush

```cpp
void Flush() override
```

Forces the immediate write of the buffers to the disk.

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

### Open

```cpp
bool Open()
```

Opens the target file (if it is not already open).

### Close

```cpp
void Close()
```

Closes the target file and frees the FILE*.

### IsOpen

```cpp
bool IsOpen() const
```

Tells whether the target file is open now.

### GetFilename

```cpp
NkString GetFilename() const
```

Returns the path of the target file.

### SetFilename

```cpp
void SetFilename(const NkString &filename)
```

Sets a new path for the target file.

### GetFileSize

```cpp
usize GetFileSize() const
```

Returns the current size of the file on the disk.

### SetTruncate

```cpp
void SetTruncate(bool truncate)
```

Sets the opening mode of the file (erase or append).

### GetTruncate

```cpp
bool GetTruncate() const
```

Returns the current opening mode.
