# nkentseu::NkDate



`#include "NKTime/NkDate.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### NkDate

```cpp
NkDate() noexcept
```

Starts with the current local system date.

### NkDate

```cpp
NkDate(int32 year, int32 month, int32 day)
```

Builds a specific date, with automatic checking.

### NkDate

```cpp
NkDate(const NkDate &) noexcept = default
```



### operator=

```cpp
NkDate &operator=(const NkDate &) noexcept = default
```



### GetYear

```cpp
NKTIME_NODISCARD int32 GetYear() const noexcept
```



### GetMonth

```cpp
NKTIME_NODISCARD int32 GetMonth() const noexcept
```



### GetDay

```cpp
NKTIME_NODISCARD int32 GetDay() const noexcept
```



### SetYear

```cpp
void SetYear(int32 year)
```

Sets the year. Must be in [1601, 30827].

### SetMonth

```cpp
void SetMonth(int32 month)
```

Sets the month. Must be in [1, 12].

### SetDay

```cpp
void SetDay(int32 day)
```

Sets the day. Must be valid for the current month and year.

### GetCurrent

```cpp
NKTIME_NODISCARD static NkDate GetCurrent()
```

Gets the current local system date.

### DaysInMonth

```cpp
NKTIME_NODISCARD static int32 DaysInMonth(int32 year, int32 month)
```

Computes the number of days in a given month.

### IsLeapYear

```cpp
NKTIME_NODISCARD static bool IsLeapYear(int32 year) noexcept
```

Tells whether a year is a leap year in the Gregorian calendar.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Converts this date to an ISO 8601 text. Format: "YYYY-MM-DD" with zero padding.

### GetMonthName

```cpp
NKTIME_NODISCARD NkString GetMonthName() const
```

Gets the name of the month, in French.

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkDate &o) const noexcept
```

Equality: true if year, month and day are the same.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkDate &o) const noexcept
```

Inequality: the opposite of operator==

### operator<

```cpp
NKTIME_NODISCARD bool operator<(const NkDate &o) const noexcept
```

Strictly earlier: true if this date comes before.

### operator<=

```cpp
NKTIME_NODISCARD bool operator<=(const NkDate &o) const noexcept
```

Earlier or equal

### operator>

```cpp
NKTIME_NODISCARD bool operator>(const NkDate &o) const noexcept
```

Strictly later: true if this date comes after.

### operator>=

```cpp
NKTIME_NODISCARD bool operator>=(const NkDate &o) const noexcept
```

Later or equal
