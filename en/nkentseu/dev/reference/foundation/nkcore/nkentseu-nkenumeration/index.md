# nkentseu::NkEnumeration

Type-safe wrapper for enumerations with optional operations

`#include "NKCore/NkEnumeration.h"`


## Tutorials

- NKCore: the basic types and tools

## Method descriptions

### NkEnumeration

```cpp
NkEnumeration() noexcept
```

Default constructor (value set to 0)

### NkEnumeration

```cpp
NkEnumeration(EnumType e) noexcept
```

Constructor from an enum value

### NkEnumeration

```cpp
NkEnumeration(BASE_TYPE v) noexcept
```

Constructor from a value of the base type

### operator type-parameter-0-1

```cpp
operator BASE_TYPE() const noexcept
```

Implicit conversion to the base type

### operator type-parameter-0-0

```cpp
operator EnumType() const noexcept
```

Implicit conversion to the enum type

### HasFlag

```cpp
bool HasFlag(EnumType e) const noexcept
```



### ToString

```cpp
virtual std::string ToString() const
```

Converts the value to a string for debugging

### operator==

```cpp
bool operator==(const NkEnumeration &other) const noexcept
```

Equality with another NkEnumeration

### operator!=

```cpp
bool operator!=(const NkEnumeration &other) const noexcept
```

Inequality with another NkEnumeration

### operator==

```cpp
bool operator==(const EnumType &other) const noexcept
```

Equality with an enum value

### operator!=

```cpp
bool operator!=(const EnumType &other) const noexcept
```

Inequality with an enum value

## Member type descriptions

### BASE_TYPE

```cpp
using BASE_TYPE = BaseType
```

Alias of the underlying integer type
