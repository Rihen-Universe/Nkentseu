# nkentseu::NkTimeSpan



`#include "NKTime/NkTimeSpan.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### NkTimeSpan

```cpp
NkTimeSpan() noexcept
```

Default constructor: zero duration (0 nanoseconds).

### NkTimeSpan

```cpp
NkTimeSpan(int64 days, int64 hours, int64 minutes, int64 seconds, int64 milliseconds = 0, int64 nanoseconds = 0) noexcept
```

Builds a duration from its separate parts.

### NkTimeSpan

```cpp
constexpr explicit NkTimeSpan(int64 totalNanoseconds) noexcept
```

Builds from a total number of nanoseconds.

### NkTimeSpan

```cpp
NkTimeSpan(const NkTimeSpan &) noexcept = default
```



### operator=

```cpp
NkTimeSpan &operator=(const NkTimeSpan &) noexcept = default
```



### FromDays

```cpp
NKTIME_NODISCARD static NkTimeSpan FromDays(int64 days) noexcept
```

Creates a duration from a number of days.

### FromHours

```cpp
NKTIME_NODISCARD static NkTimeSpan FromHours(int64 hours) noexcept
```

Creates a duration from a number of hours.

### FromMinutes

```cpp
NKTIME_NODISCARD static NkTimeSpan FromMinutes(int64 minutes) noexcept
```

Creates a duration from a number of minutes.

### FromSeconds

```cpp
NKTIME_NODISCARD static NkTimeSpan FromSeconds(int64 seconds) noexcept
```

Creates a duration from a number of seconds.

### FromMilliseconds

```cpp
NKTIME_NODISCARD static NkTimeSpan FromMilliseconds(int64 milliseconds) noexcept
```

Creates a duration from a number of milliseconds.

### FromNanoseconds

```cpp
NKTIME_NODISCARD static NkTimeSpan FromNanoseconds(int64 nanoseconds) noexcept
```

Creates a duration from a number of nanoseconds.

### GetDays

```cpp
NKTIME_NODISCARD int64 GetDays() const noexcept
```



### GetHours

```cpp
NKTIME_NODISCARD int64 GetHours() const noexcept
```



### GetMinutes

```cpp
NKTIME_NODISCARD int64 GetMinutes() const noexcept
```



### GetSeconds

```cpp
NKTIME_NODISCARD int64 GetSeconds() const noexcept
```



### GetMilliseconds

```cpp
NKTIME_NODISCARD int64 GetMilliseconds() const noexcept
```



### GetNanoseconds

```cpp
NKTIME_NODISCARD int64 GetNanoseconds() const noexcept
```



### ToNanoseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToNanoseconds() const noexcept
```



### ToSeconds

```cpp
NKTIME_NODISCARD double ToSeconds() const noexcept
```



### operator+

```cpp
NKTIME_NODISCARD NkTimeSpan operator+(const NkTimeSpan &o) const noexcept
```

Adds two durations.

### operator-

```cpp
NKTIME_NODISCARD NkTimeSpan operator-(const NkTimeSpan &o) const noexcept
```

Subtracts two durations.

### operator*

```cpp
NKTIME_NODISCARD NkTimeSpan operator*(double factor) const noexcept
```

Multiplication by a number.

### operator/

```cpp
NKTIME_NODISCARD NkTimeSpan operator/(double divisor) const noexcept
```

Division by a number.

### operator+=

```cpp
NkTimeSpan &operator+=(const NkTimeSpan &o) noexcept
```

Adds a duration to this one, in place.

### operator-=

```cpp
NkTimeSpan &operator-=(const NkTimeSpan &o) noexcept
```

Subtracts a duration from this one, in place.

### operator*=

```cpp
NkTimeSpan &operator*=(double factor) noexcept
```

Multiplies in place by a number.

### operator/=

```cpp
NkTimeSpan &operator/=(double divisor) noexcept
```

Divides in place by a number.

### Add

```cpp
NkTimeSpan &Add(const NkTimeSpan &o) noexcept
```

Adds a duration to this interval.

### Subtract

```cpp
NkTimeSpan &Subtract(const NkTimeSpan &o) noexcept
```

Subtracts a duration from this interval.

### Multiply

```cpp
NkTimeSpan &Multiply(double factor) noexcept
```

Multiplies this duration by a factor.

### Divide

```cpp
NkTimeSpan &Divide(double divisor) noexcept
```

Divides this duration by a divisor.

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkTimeSpan &o) const noexcept
```

Equality: true if the totals in ns are the same.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkTimeSpan &o) const noexcept
```

Inequality: the opposite of operator==

### operator<

```cpp
NKTIME_NODISCARD bool operator<(const NkTimeSpan &o) const noexcept
```

Strictly less: true if this duration is shorter.

### operator<=

```cpp
NKTIME_NODISCARD bool operator<=(const NkTimeSpan &o) const noexcept
```

Less or equal

### operator>

```cpp
NKTIME_NODISCARD bool operator>(const NkTimeSpan &o) const noexcept
```

Strictly greater: true if this duration is longer.

### operator>=

```cpp
NKTIME_NODISCARD bool operator>=(const NkTimeSpan &o) const noexcept
```

Greater or equal

### GetTime

```cpp
NKTIME_NODISCARD NkTime GetTime() const noexcept
```

Extracts the hour part of the duration (modulo 24h).

### GetDate

```cpp
NKTIME_NODISCARD NkDate GetDate() const noexcept
```

Extracts the calendar part since the Unix epoch.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Converts this duration to readable text. Format: "[±][Xd ][HH:]MM:SS[.mmm[.nnnnnn]]"
