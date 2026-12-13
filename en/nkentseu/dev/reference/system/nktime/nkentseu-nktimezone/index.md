# nkentseu::NkTimeZone



`#include "NKTime/NkTimeZone.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Method descriptions

### GetLocal

```cpp
NKTIME_NODISCARD static NkTimeZone GetLocal() noexcept
```

Gets the local system time zone.

### GetUtc

```cpp
NKTIME_NODISCARD static NkTimeZone GetUtc() noexcept
```

Gets the fixed UTC time zone.

### FromName

```cpp
NKTIME_NODISCARD static NkTimeZone FromName(const NkString &ianaName) noexcept
```

Creates a time zone from an IANA name or a fixed offset.

### ToLocal

```cpp
NKTIME_NODISCARD NkTime ToLocal(const NkTime &utcTime, const NkDate &refDate) const noexcept
```

Converts a UTC time to local time.

### ToUtc

```cpp
NKTIME_NODISCARD NkTime ToUtc(const NkTime &localTime, const NkDate &refDate) const noexcept
```

Converts a local time to UTC.

### ToLocal

```cpp
NKTIME_NODISCARD NkDate ToLocal(const NkDate &utcDate) const noexcept
```

Converts a UTC date to a local date.

### ToUtc

```cpp
NKTIME_NODISCARD NkDate ToUtc(const NkDate &localDate) const noexcept
```

Converts a local date to UTC.

### GetName

```cpp
NKTIME_NODISCARD const NkString &GetName() const noexcept
```

Gets the descriptive name of the time zone.

### GetKind

```cpp
NKTIME_NODISCARD NkKind GetKind() const noexcept
```

Gets the kind of time zone.

### GetFixedOffsetSeconds

```cpp
NKTIME_NODISCARD int32 GetFixedOffsetSeconds() const noexcept
```

Gets the fixed offset in seconds (for the NK_FIXED_OFFSET mode).

### GetUtcOffset

```cpp
NKTIME_NODISCARD NkTimeSpan GetUtcOffset(const NkDate &date) const noexcept
```

Gets the UTC offset for a given date.

### IsDaylightSavingTime

```cpp
NKTIME_NODISCARD bool IsDaylightSavingTime(const NkDate &date) const noexcept
```

Checks whether the date falls in daylight saving time (DST).

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkTimeZone &o) const noexcept
```

Equality: true if all the members are the same.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkTimeZone &o) const noexcept
```

Inequality: the opposite of operator==

## Enumeration descriptions

### NkKind

```cpp
enum class NkKind : uint8
```


