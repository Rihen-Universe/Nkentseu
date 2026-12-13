# nkentseu::NkClock



`#include "NKTime/NkClock.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### NkClock

```cpp
NkClock() noexcept
```

Default constructor: starts the stopwatches and the state.

### ~NkClock

```cpp
~NkClock() = default
```

Default destructor: nothing to release (simple RAII).

### NkClock

```cpp
NkClock(const NkClock &) = delete
```



### operator=

```cpp
NkClock &operator=(const NkClock &) = delete
```



### Reset

```cpp
void Reset() noexcept
```

Sets the stopwatches and the frame counter back to zero.

### Tick

```cpp
const NkTime &Tick() noexcept
```

Moves forward by one frame and returns the updated snapshot.

### GetTime

```cpp
NKTIME_NODISCARD const NkTime &GetTime() const noexcept
```

Gets the current time snapshot without moving to the next frame.

### SetTimeScale

```cpp
void SetTimeScale(float32 scale) noexcept
```

Sets the time scale factor (slow motion or fast motion).

### SetFixedDelta

```cpp
void SetFixedDelta(float32 seconds) noexcept
```

Sets the fixed delta for deterministic logic.

### Pause

```cpp
void Pause() noexcept
```

Pauses the clock: delta and fps become 0.

### Resume

```cpp
void Resume() noexcept
```

Resumes the clock after a pause.

### IsPaused

```cpp
NKTIME_NODISCARD bool IsPaused() const noexcept
```

Checks whether the clock is currently paused.

### Sleep

```cpp
static void Sleep(const NkDuration &d) noexcept
```

Puts the current thread to sleep for a given duration.

### Sleep

```cpp
static void Sleep(int64 ms) noexcept
```

Puts the current thread to sleep for a number of milliseconds.

### Sleep

```cpp
static void Sleep(float64 ms) noexcept
```

Puts the current thread to sleep for a number of milliseconds (floating point).

### SleepMilliseconds

```cpp
static void SleepMilliseconds(int64 ms) noexcept
```

Puts the current thread to sleep for a number of milliseconds (explicit name).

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

Gives CPU time back to the scheduler (yield).

## Member type descriptions

### NkTime

```cpp
struct NkTime
```


