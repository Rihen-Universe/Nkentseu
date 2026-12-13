# NkStringBuilder.h

`#include "NKContainers/String/NkStringBuilder.h"`

## Types

- [nkentseu::NkStringBuilder](../nkentseu-nkstringbuilder/index.md)

## Functions

### operator==

```cpp
inline bool operator==(const NkStringBuilder &lhs, const NkStringBuilder &rhs) noexcept
```

Tests the binary equality of two NkStringBuilder

### operator!=

```cpp
inline bool operator!=(const NkStringBuilder &lhs, const NkStringBuilder &rhs) noexcept
```

Tests the difference between two NkStringBuilder

### operator==

```cpp
inline bool operator==(const NkStringBuilder &lhs, NkStringView rhs) noexcept
```

Tests the equality of NkStringBuilder vs NkStringView

### operator!=

```cpp
inline bool operator!=(const NkStringBuilder &lhs, NkStringView rhs) noexcept
```

Tests the difference of NkStringBuilder vs NkStringView

### operator==

```cpp
inline bool operator==(NkStringView lhs, const NkStringBuilder &rhs) noexcept
```

Tests the equality of NkStringView vs NkStringBuilder (symmetric)

### operator!=

```cpp
inline bool operator!=(NkStringView lhs, const NkStringBuilder &rhs) noexcept
```

Tests the difference of NkStringView vs NkStringBuilder (symmetric)

### operator+

```cpp
inline NkStringBuilder operator+(const NkStringBuilder &lhs, NkStringView rhs)
```

Concatenates a NkStringBuilder with a NkStringView

### operator+

```cpp
inline NkStringBuilder operator+(NkStringView lhs, const NkStringBuilder &rhs)
```

Concatenates a NkStringView with a NkStringBuilder

### operator+

```cpp
inline NkStringBuilder operator+(const NkStringBuilder &lhs, const NkStringBuilder &rhs)
```

Concatenates two NkStringBuilder

