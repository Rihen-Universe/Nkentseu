# nkentseu::NkDailyFileSink

Sink that writes to a file and starts a new file each day.

`#include "NKLogger/Sinks/NkDailyFileSink.h"`

- Inherits : NkFileSink

## Tutorials

- NKLogger: write the log of your program

## Method descriptions

### NkDailyFileSink

```cpp
NkDailyFileSink(const NkString &filename, int hour = 0, int minute = 0, usize maxDays = 0)
```

Constructor with the settings of the daily rotation.

### ~NkDailyFileSink

```cpp
~NkDailyFileSink() override
```

Destructor: cleans up through NkFileSink.

### Log

```cpp
void Log(const NkLogMessage &message) override
```

Writes a message and checks the daily rotation if needed.

### SetRotationTime

```cpp
void SetRotationTime(int hour, int minute)
```

Sets the hour and the minute at which the rotation starts.

### GetRotationHour

```cpp
int GetRotationHour() const
```

Returns the hour of rotation that was set.

### GetRotationMinute

```cpp
int GetRotationMinute() const
```

Returns the minute of rotation that was set.

### SetMaxDays

```cpp
void SetMaxDays(usize maxDays)
```

Sets the maximum number of days of backups to keep.

### GetMaxDays

```cpp
usize GetMaxDays() const
```

Returns the maximum number of days that was set.

### Rotate

```cpp
bool Rotate()
```

Forces the rotation of the file, whatever the date.
