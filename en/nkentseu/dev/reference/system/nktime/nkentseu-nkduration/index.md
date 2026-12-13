# nkentseu::NkDuration



`#include "NKTime/NkDuration.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### NkDuration

```cpp
constexpr NkDuration() noexcept
```

Default constructor: zero duration (0 nanoseconds).

### NkDuration

```cpp
constexpr explicit NkDuration(int64 nanoseconds) noexcept
```

Explicit constructor from a number of nanoseconds.

### NkDuration

```cpp
constexpr NkDuration(const NkDuration &) noexcept = default
```



### operator=

```cpp
constexpr NkDuration &operator=(const NkDuration &) noexcept = default
```



### FromNanoseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromNanoseconds(int64 ns) noexcept
```

Creates a duration from a number of nanoseconds.

### FromMicroseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMicroseconds(int64 us) noexcept
```

Creates a duration from a number of microseconds (integer version).

### FromMicroseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMicroseconds(float64 us) noexcept
```

Creates a duration from a number of microseconds (floating point version).

### FromMilliseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMilliseconds(int64 ms) noexcept
```

Creates a duration from a number of milliseconds (integer version).

### FromMilliseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMilliseconds(float64 ms) noexcept
```

Creates a duration from a number of milliseconds (floating point version).

### FromSeconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromSeconds(int64 s) noexcept
```

Creates a duration from a number of seconds (integer version).

### FromSeconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromSeconds(float64 s) noexcept
```

Creates a duration from a number of seconds (floating point version).

### FromMinutes

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMinutes(int64 m) noexcept
```

Creates a duration from a number of minutes (integer version).

### FromMinutes

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMinutes(float64 m) noexcept
```

Creates a duration from a number of minutes (floating point version).

### FromHours

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromHours(int64 h) noexcept
```

Creates a duration from a number of hours (integer version).

### FromHours

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromHours(float64 h) noexcept
```

Creates a duration from a number of hours (floating point version).

### FromDays

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromDays(int64 d) noexcept
```

Creates a duration from a number of days (integer version).

### FromDays

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromDays(float64 d) noexcept
```

Creates a duration from a number of days (floating point version).

### ToNanoseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToNanoseconds() const noexcept
```



### ToMicroseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToMicroseconds() const noexcept
```



### ToMicrosecondsF

```cpp
NKTIME_NODISCARD constexpr float64 ToMicrosecondsF() const noexcept
```



### ToMilliseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToMilliseconds() const noexcept
```



### ToMillisecondsF

```cpp
NKTIME_NODISCARD constexpr float64 ToMillisecondsF() const noexcept
```



### ToSeconds

```cpp
NKTIME_NODISCARD constexpr int64 ToSeconds() const noexcept
```



### ToSecondsF

```cpp
NKTIME_NODISCARD constexpr float64 ToSecondsF() const noexcept
```



### ToMinutes

```cpp
NKTIME_NODISCARD constexpr int64 ToMinutes() const noexcept
```



### ToMinutesF

```cpp
NKTIME_NODISCARD constexpr float64 ToMinutesF() const noexcept
```



### ToHours

```cpp
NKTIME_NODISCARD constexpr int64 ToHours() const noexcept
```



### ToHoursF

```cpp
NKTIME_NODISCARD constexpr float64 ToHoursF() const noexcept
```



### ToDays

```cpp
NKTIME_NODISCARD constexpr int64 ToDays() const noexcept
```



### ToDaysF

```cpp
NKTIME_NODISCARD constexpr float64 ToDaysF() const noexcept
```



### operator+

```cpp
NKTIME_NODISCARD constexpr NkDuration operator+(const NkDuration &o) const noexcept
```

Adds two durations.

### operator-

```cpp
NKTIME_NODISCARD constexpr NkDuration operator-(const NkDuration &o) const noexcept
```

Subtracts two durations.

### operator*

```cpp
NKTIME_NODISCARD constexpr NkDuration operator*(float64 s) const noexcept
```

Multiplication by a floating point number.

### operator/

```cpp
NKTIME_NODISCARD constexpr NkDuration operator/(float64 s) const noexcept
```

Division by a floating point number.

### operator/

```cpp
NKTIME_NODISCARD constexpr float64 operator/(const NkDuration &o) const noexcept
```

Division of two durations: returns the ratio (no unit).

### operator-

```cpp
NKTIME_NODISCARD constexpr NkDuration operator-() const noexcept
```

Unary negation: changes the sign of the duration.

### operator+=

```cpp
constexpr NkDuration &operator+=(const NkDuration &o) noexcept
```

Adds a duration to this one, in place.

### operator-=

```cpp
constexpr NkDuration &operator-=(const NkDuration &o) noexcept
```

Subtracts a duration from this one, in place.

### operator*=

```cpp
constexpr NkDuration &operator*=(float64 s) noexcept
```

Multiplies in place by a number.

### operator/=

```cpp
constexpr NkDuration &operator/=(float64 s) noexcept
```

Divides in place by a number.

### operator==

```cpp
NKTIME_NODISCARD constexpr bool operator==(const NkDuration &o) const noexcept
```

Equality: true if both durations have the same value in ns.

### operator!=

```cpp
NKTIME_NODISCARD constexpr bool operator!=(const NkDuration &o) const noexcept
```

Inequality: the opposite of operator==

### operator<

```cpp
NKTIME_NODISCARD constexpr bool operator<(const NkDuration &o) const noexcept
```

Strictly less: true if this duration is shorter.

### operator<=

```cpp
NKTIME_NODISCARD constexpr bool operator<=(const NkDuration &o) const noexcept
```

Less or equal

### operator>

```cpp
NKTIME_NODISCARD constexpr bool operator>(const NkDuration &o) const noexcept
```

Strictly greater: true if this duration is longer.

### operator>=

```cpp
NKTIME_NODISCARD constexpr bool operator>=(const NkDuration &o) const noexcept
```

Greater or equal

### Abs

```cpp
NKTIME_NODISCARD constexpr NkDuration Abs() const noexcept
```

Returns the absolute value of this duration (always positive).

### IsNegative

```cpp
NKTIME_NODISCARD constexpr bool IsNegative() const noexcept
```

Tests whether this duration is negative.

### IsZero

```cpp
NKTIME_NODISCARD constexpr bool IsZero() const noexcept
```

Tests whether this duration is zero.

### IsPositive

```cpp
NKTIME_NODISCARD constexpr bool IsPositive() const noexcept
```

Tests whether this duration is positive.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Automatic text with an adaptive unit. Picks the most readable unit (ns/us/ms/s/min/h/d).

### ToStringPrecise

```cpp
NKTIME_NODISCARD NkString ToStringPrecise() const
```

Precise text: always in nanoseconds. Useful for debug logs or exact comparisons.

### Zero

```cpp
NKTIME_NODISCARD static constexpr NkDuration Zero() noexcept
```

Zero duration (0 nanoseconds).

### Max

```cpp
NKTIME_NODISCARD static constexpr NkDuration Max() noexcept
```

Largest duration that can be stored (INT64_MAX nanoseconds).

### Min

```cpp
NKTIME_NODISCARD static constexpr NkDuration Min() noexcept
```

Smallest duration that can be stored (INT64_MIN nanoseconds).
