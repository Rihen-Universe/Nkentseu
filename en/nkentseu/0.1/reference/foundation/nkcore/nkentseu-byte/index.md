# nkentseu::Byte

Type-safe wrapper for bitwise operations on bytes

`#include "NKCore/NkTypes.h"`


## Property descriptions

### value

```cpp
uint8 value
```

Raw stored value

## Method descriptions

### Byte

```cpp
constexpr explicit Byte(uint8 v) noexcept
```

Explicit constructor from uint8

### Byte

```cpp
constexpr Byte() noexcept
```

Default constructor (value 0)

### operator|

```cpp
constexpr Byte operator|(Byte b) const noexcept
```

Bitwise OR

### operator&

```cpp
constexpr Byte operator&(Byte b) const noexcept
```

Bitwise AND

### operator^

```cpp
constexpr Byte operator^(Byte b) const noexcept
```

Bitwise exclusive OR

### operator~

```cpp
constexpr Byte operator~() const noexcept
```

Bitwise NOT

### operator<<

```cpp
template <typename T> constexpr Byte operator<<(T shift) const noexcept
```

Shift left

### operator>>

```cpp
template <typename T> constexpr Byte operator>>(T shift) const noexcept
```

Shift right

### from

```cpp
template <typename T> static constexpr Byte from(T v) noexcept
```

Safe conversion from any integer type

### operator type-parameter-0-0

```cpp
template <typename T> constexpr explicit operator T() const noexcept
```

Explicit conversion operator to any type

## Enumeration descriptions

### Value

```cpp
enum Value : uint8
```

Predefined hexadecimal values for convenience
