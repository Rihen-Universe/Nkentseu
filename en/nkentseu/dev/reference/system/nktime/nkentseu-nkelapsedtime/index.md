# nkentseu::NkElapsedTime



`#include "NKTime/NkElapsedTime.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Property descriptions

### nanoseconds

```cpp
float64 nanoseconds
```



### microseconds

```cpp
float64 microseconds
```



### milliseconds

```cpp
float64 milliseconds
```



### seconds

```cpp
float64 seconds
```



## Method descriptions

### NkElapsedTime

```cpp
constexpr NkElapsedTime() noexcept
```

Default constructor: zero duration in every unit.

### FromNanoseconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromNanoseconds(float64 ns) noexcept
```

Creates a duration from a number of nanoseconds.

### FromMicroseconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromMicroseconds(float64 us) noexcept
```

Creates a duration from a number of microseconds.

### FromMilliseconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromMilliseconds(float64 ms) noexcept
```

Creates a duration from a number of milliseconds.

### FromSeconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromSeconds(float64 s) noexcept
```

Creates a duration from a number of seconds.

### ToNanoseconds

```cpp
NKTIME_NODISCARD constexpr float64 ToNanoseconds() const noexcept
```



### ToMicroseconds

```cpp
NKTIME_NODISCARD constexpr float64 ToMicroseconds() const noexcept
```



### ToMilliseconds

```cpp
NKTIME_NODISCARD constexpr float64 ToMilliseconds() const noexcept
```



### ToSeconds

```cpp
NKTIME_NODISCARD constexpr float64 ToSeconds() const noexcept
```



### operator+

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator+(const NkElapsedTime &rhs) const noexcept
```

Adds two measured durations.

### operator-

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator-(const NkElapsedTime &rhs) const noexcept
```

Subtracts two measured durations.

### operator+=

```cpp
constexpr NkElapsedTime &operator+=(const NkElapsedTime &rhs) noexcept
```

Addition in place: changes this object.

### operator-=

```cpp
constexpr NkElapsedTime &operator-=(const NkElapsedTime &rhs) noexcept
```

Subtraction in place: changes this object.

### operator*

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator*(float64 factor) const noexcept
```

Multiplication by a number.

### operator/

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator/(float64 divisor) const noexcept
```

Division by a number.

### operator==

```cpp
NKTIME_NODISCARD constexpr bool operator==(const NkElapsedTime &rhs) const noexcept
```

Equality: true if the nanoseconds are the same.

### operator!=

```cpp
NKTIME_NODISCARD constexpr bool operator!=(const NkElapsedTime &rhs) const noexcept
```

Inequality: the opposite of operator==

### operator<

```cpp
NKTIME_NODISCARD constexpr bool operator<(const NkElapsedTime &rhs) const noexcept
```

Strictly less: true if this duration is shorter.

### operator<=

```cpp
NKTIME_NODISCARD constexpr bool operator<=(const NkElapsedTime &rhs) const noexcept
```

Less or equal

### operator>

```cpp
NKTIME_NODISCARD constexpr bool operator>(const NkElapsedTime &rhs) const noexcept
```

Strictly greater: true if this duration is longer.

### operator>=

```cpp
NKTIME_NODISCARD constexpr bool operator>=(const NkElapsedTime &rhs) const noexcept
```

Greater or equal

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Automatic text with an adaptive unit. Picks the most readable unit (ns/us/ms/s).
