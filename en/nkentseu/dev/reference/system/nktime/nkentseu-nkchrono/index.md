# nkentseu::NkChrono



`#include "NKTime/NkChrono.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### NkChrono

```cpp
NkChrono() noexcept
```

Starts the stopwatch as soon as it is built.

### ~NkChrono

```cpp
~NkChrono() = default
```

Default destructor: nothing to release (simple RAII).

### NkChrono

```cpp
NkChrono(const NkChrono &) = default
```



### operator=

```cpp
NkChrono &operator=(const NkChrono &) = default
```



### Elapsed

```cpp
NKTIME_NODISCARD NkElapsedTime Elapsed() const noexcept
```

Time elapsed since the last construction or Reset().

### Reset

```cpp
NKTIME_NODISCARD NkElapsedTime Reset() noexcept
```

Reads the elapsed time, THEN sets the stopwatch back to zero.

### Now

```cpp
NKTIME_NODISCARD static NkElapsedTime Now() noexcept
```

Absolute monotonic time in nanoseconds.

### GetFrequency

```cpp
NKTIME_NODISCARD static int64 GetFrequency() noexcept
```

Frequency of the underlying clock in Hz.

### Sleep

```cpp
static void Sleep(const NkDuration &duration) noexcept
```

Puts the current thread to sleep for the given duration.

### Sleep

```cpp
static void Sleep(int64 milliseconds) noexcept
```

Puts the current thread to sleep for a number of milliseconds (integer).

### Sleep

```cpp
static void Sleep(float64 milliseconds) noexcept
```

Puts the current thread to sleep for a number of milliseconds (floating point).

### SleepMilliseconds

```cpp
static void SleepMilliseconds(int64 ms) noexcept
```

Puts the current thread to sleep for a number of milliseconds (explicit name).

### BeginPreciseTiming

```cpp
static void BeginPreciseTiming() noexcept
```



### EndPreciseTiming

```cpp
static void EndPreciseTiming() noexcept
```



### IsPreciseTimingActive

```cpp
static bool IsPreciseTimingActive() noexcept
```

Is the fine timer requested by THIS process?

### SleepMicroseconds

```cpp
static void SleepMicroseconds(int64 us) noexcept
```

Puts the current thread to sleep for a number of microseconds.

### SleepNanoseconds

```cpp
static void SleepNanoseconds(int64 ns) noexcept
```

Puts the current thread to sleep for a number of nanoseconds.

### YieldThread

```cpp
static void YieldThread() noexcept
```

Gives the rest of the thread's time slice back to the operating system scheduler.
