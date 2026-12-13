# nkentseu::NkSystemClock



`#include "NKTime/NkSystemClock.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### UnixSeconds

```cpp
static int64 UnixSeconds() noexcept
```

Seconds since January 1st, 1970, UTC. To stamp, to compare, or to seed a generator.

### UnixMilliseconds

```cpp
static int64 UnixMilliseconds() noexcept
```

Milliseconds since the same origin, when the second is too coarse (image sequences, logs).

### LocalNow

```cpp
static NkSystemDateTime LocalNow() noexcept
```

LOCAL time, split into parts: the one a user expects when reading a file name.

### UtcNow

```cpp
static NkSystemDateTime UtcNow() noexcept
```

UTC time, split into parts: the one you need as soon as two machines compare their traces.

### StampCompact

```cpp
static bool StampCompact(char *out, usize outSize, bool utc = false) noexcept
```

Compact stamp `YYYYMMDD_HHMMSS`, written into `out`. Returns false if the buffer is too small or the time cannot be read. In that case `out` receives an empty string, not a partial content.
