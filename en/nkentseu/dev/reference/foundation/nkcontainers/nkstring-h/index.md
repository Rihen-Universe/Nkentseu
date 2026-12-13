# NkString.h

`#include "NKContainers/String/NkString.h"`

## Types

- [nkentseu::NkString](../nkentseu-nkstring/index.md)

## Functions

### operator+

```cpp
NkString operator+(const NkString &lhs, const NkString &rhs)
```

Concatenates two NkString

### operator+

```cpp
NkString operator+(const NkString &lhs, const char *rhs)
```

Concatenates NkString + C string

### operator+

```cpp
NkString operator+(const char *lhs, const NkString &rhs)
```

Concatenates C string + NkString

### operator+

```cpp
NkString operator+(const NkString &lhs, char rhs)
```

Concatenates NkString + a single character

### operator+

```cpp
NkString operator+(char lhs, const NkString &rhs)
```

Concatenates a single character + NkString

### operator==

```cpp
bool operator==(const NkString &lhs, const NkString &rhs) noexcept
```

Tests the binary equality of two NkString

### operator==

```cpp
bool operator==(const NkString &lhs, const char *rhs) noexcept
```

Tests the equality of NkString vs a C string

### operator!=

```cpp
bool operator!=(const NkString &lhs, const NkString &rhs) noexcept
```

Tests the difference between two NkString

### operator!=

```cpp
bool operator!=(const NkString &lhs, const char *rhs) noexcept
```

Tests the difference of NkString vs a C string

### operator<

```cpp
bool operator<(const NkString &lhs, const NkString &rhs) noexcept
```

Lexicographic less-than comparison

### operator<=

```cpp
bool operator<=(const NkString &lhs, const NkString &rhs) noexcept
```

Lexicographic less-than-or-equal comparison

### operator>

```cpp
bool operator>(const NkString &lhs, const NkString &rhs) noexcept
```

Lexicographic greater-than comparison

### operator>=

```cpp
bool operator>=(const NkString &lhs, const NkString &rhs) noexcept
```

Lexicographic greater-than-or-equal comparison

