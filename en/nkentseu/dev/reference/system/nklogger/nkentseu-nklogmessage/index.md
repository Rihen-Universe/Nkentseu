# nkentseu::NkLogMessage

Full description of a log message with its information.

`#include "NKLogger/NkLogMessage.h"`


## Tutorials

- NKLogger: write the log of your program
- The NKLogger examples

## Property descriptions

### timestamp

```cpp
uint64 timestamp
```

Time stamp in nanoseconds since the Unix epoch (UTC).

### threadId

```cpp
uint32 threadId
```

Unique number of the thread that sent the message.

### threadName

```cpp
NkString threadName
```

Readable name of the thread (optional, can be empty).

### level

```cpp
NkLogLevel level
```

Severity level of the message.

### message

```cpp
NkString message
```

Text content of the log message.

### loggerName

```cpp
NkString loggerName
```

Name of the logger that sent the message (optional dotted hierarchy).

### sourceFile

```cpp
NkString sourceFile
```

Path of the source file that sent the log.

### sourceLine

```cpp
uint32 sourceLine
```

Line number in the source file.

### functionName

```cpp
NkString functionName
```

Name of the function or method that sent the log.

## Method descriptions

### NkLogMessage

```cpp
NkLogMessage()
```

Default constructor: sets neutral values.

### NkLogMessage

```cpp
NkLogMessage(NkLogLevel lvl, const NkString &msg, const NkString &logger = "")
```

Constructor with only a level and a message.

### NkLogMessage

```cpp
NkLogMessage(NkLogLevel lvl, const NkString &msg, const NkString &file, uint32 line, const NkString &func, const NkString &logger = "")
```

Full constructor with the source information.

### ~NkLogMessage

```cpp
~NkLogMessage() = default
```

Default destructor: the strings free themselves.

### Reset

```cpp
void Reset()
```

Puts all the fields back to their default values.

### IsValid

```cpp
bool IsValid() const
```

Checks that the message is valid enough to be handled.

### GetLocalTime

```cpp
tm GetLocalTime() const
```

Converts the time stamp into a local tm structure (thread safe).

### GetUTCTime

```cpp
tm GetUTCTime() const
```

Converts the time stamp into a UTC tm structure (thread safe).

### GetMillis

```cpp
uint64 GetMillis() const
```

Returns the time stamp in milliseconds since the epoch.

### GetMicros

```cpp
uint64 GetMicros() const
```

Returns the time stamp in microseconds since the epoch.

### GetSeconds

```cpp
double GetSeconds() const
```

Returns the time stamp in seconds since the epoch (with a fraction).
