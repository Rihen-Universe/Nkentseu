# nkentseu::NkTime



`#include "NKTime/NkTimes.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### NkTime

```cpp
NkTime() noexcept
```

Sets every part to zero (this is midnight).

### NkTime

```cpp
NkTime(int32 hour, int32 minute, int32 second, int32 millisecond = 0, int32 nanosecond = 0)
```

Constructor with an explicit value for each part.

### NkTime

```cpp
explicit NkTime(int64 totalNanoseconds) noexcept
```

Builds from a total number of nanoseconds since midnight.

### NkTime

```cpp
NkTime(const NkTime &) noexcept = default
```



### operator=

```cpp
NkTime &operator=(const NkTime &) noexcept = default
```



### GetHour

```cpp
NKTIME_NODISCARD int32 GetHour() const noexcept
```



### GetMinute

```cpp
NKTIME_NODISCARD int32 GetMinute() const noexcept
```



### GetSecond

```cpp
NKTIME_NODISCARD int32 GetSecond() const noexcept
```



### GetMillisecond

```cpp
NKTIME_NODISCARD int32 GetMillisecond() const noexcept
```



### GetNanosecond

```cpp
NKTIME_NODISCARD int32 GetNanosecond() const noexcept
```



### SetHour

```cpp
void SetHour(int32 hour)
```

Sets the hour. Must be in [0, 23].

### SetMinute

```cpp
void SetMinute(int32 minute)
```

Sets the minute. Must be in [0, 59].

### SetSecond

```cpp
void SetSecond(int32 second)
```

Sets the second. Must be in [0, 59].

### SetMillisecond

```cpp
void SetMillisecond(int32 millis)
```

Sets the millisecond. Must be in [0, 999].

### SetNanosecond

```cpp
void SetNanosecond(int32 nano)
```

Sets the nanosecond. Must be in [0, 999999].

### operator+=

```cpp
NkTime &operator+=(const NkTime &o) noexcept
```

Adds a duration to this instant. Handles day overflow.

### operator-=

```cpp
NkTime &operator-=(const NkTime &o) noexcept
```

Subtracts a duration from this instant. Handles negative values.

### operator+

```cpp
NKTIME_NODISCARD NkTime operator+(const NkTime &o) const noexcept
```

Returns a new instant, the result of the addition.

### operator-

```cpp
NKTIME_NODISCARD NkTime operator-(const NkTime &o) const noexcept
```

Returns a new instant, the result of the subtraction.

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkTime &o) const noexcept
```

Equality: true if all the parts are the same.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkTime &o) const noexcept
```

Inequality: the opposite of operator==

### operator<

```cpp
NKTIME_NODISCARD bool operator<(const NkTime &o) const noexcept
```

Strictly earlier: true if this instant is before the other.

### operator<=

```cpp
NKTIME_NODISCARD bool operator<=(const NkTime &o) const noexcept
```

Earlier or equal

### operator>

```cpp
NKTIME_NODISCARD bool operator>(const NkTime &o) const noexcept
```

Strictly later: true if this instant is after the other.

### operator>=

```cpp
NKTIME_NODISCARD bool operator>=(const NkTime &o) const noexcept
```

Later or equal

### operator float

```cpp
explicit operator float() const noexcept
```

Conversion to float: seconds with millisecond precision.

### operator double

```cpp
explicit operator double() const noexcept
```

Conversion to double: seconds with nanosecond precision.

### operator long long

```cpp
explicit operator int64() const noexcept
```

Conversion to int64: total nanoseconds since midnight.

### GetCurrent

```cpp
NKTIME_NODISCARD static NkTime GetCurrent()
```

Gets the current local system time with nanosecond precision.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Converts this instant to extended ISO 8601 text. Format: "HH:MM:SS.mmm.nnnnnn"
