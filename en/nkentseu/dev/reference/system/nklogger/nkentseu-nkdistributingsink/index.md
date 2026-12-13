# nkentseu::NkDistributingSink

Composite sink that sends the messages to several sub-sinks.

`#include "NKLogger/Sinks/NkDistributingSink.h"`

- Inherits : NkISink

## Tutorials

- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkDistributingSink

```cpp
NkDistributingSink()
```

Default constructor: an empty list of sub-sinks.

### NkDistributingSink

```cpp
explicit NkDistributingSink(const NkVector<memory::NkSharedPtr<NkISink>> &sinks)
```

Constructor with a starting list of sub-sinks.

### ~NkDistributingSink

```cpp
~NkDistributingSink() override
```

Destructor: releases the shared references.

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Sends a log message to all the valid sub-sinks.

### Flush

```cpp
void Flush() override
```

Forces all the sub-sinks to flush, so the data is saved.

### SetFormatter

```cpp
void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override
```

Sets the formatter of all the sub-sinks, by copying it.

### SetPattern

```cpp
void SetPattern(const NkString &pattern) override
```

Sets the formatting pattern of all the sub-sinks.

### GetFormatter

```cpp
NkLoggerFormatter *GetFormatter() const override
```

Returns the formatter of the first sub-sink that is not null (if any).

### GetPattern

```cpp
NkString GetPattern() const override
```

Returns the pattern of the first sub-sink that is not null (if any).

### AddSink

```cpp
void AddSink(memory::NkSharedPtr<NkISink> sink)
```

Adds a sub-sink to the list.

### RemoveSink

```cpp
void RemoveSink(memory::NkSharedPtr<NkISink> sink)
```

Removes one given sub-sink from the list.

### ClearSinks

```cpp
void ClearSinks()
```

Removes all the sub-sinks from the list.

### GetSinks

```cpp
NkVector<memory::NkSharedPtr<NkISink>> GetSinks() const
```

Returns a copy of the current list of sub-sinks.

### GetSinkCount

```cpp
usize GetSinkCount() const
```

Returns the number of sub-sinks in the list now.

### ContainsSink

```cpp
bool ContainsSink(memory::NkSharedPtr<NkISink> sink) const
```

Tells whether a given sink is in the list.
