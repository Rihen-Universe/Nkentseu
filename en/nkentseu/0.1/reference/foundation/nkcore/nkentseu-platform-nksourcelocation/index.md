# nkentseu::platform::NkSourceLocation

Location information in the source code

`#include "NKCore/NkPlatform.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkSourceLocation

```cpp
constexpr NkSourceLocation() noexcept = default
```

Default constructor (values are "unknown")

### FileName

```cpp
constexpr const nk_char *FileName() const noexcept
```

Gets the name of the source file

### FunctionName

```cpp
constexpr const nk_char *FunctionName() const noexcept
```

Gets the name of the current function

### Line

```cpp
constexpr nk_uint32 Line() const noexcept
```

Gets the source line number

### Column

```cpp
constexpr nk_uint32 Column() const noexcept
```

Gets the source column number

### Current

```cpp
static constexpr NkSourceLocation Current(const nk_char *file = NKENTSEU_BUILTIN_FILE, const nk_char *function = NKENTSEU_BUILTIN_FUNCTION, nk_uint32 line = NKENTSEU_BUILTIN_LINE, nk_uint32 column = NKENTSEU_BUILTIN_COLUMN) noexcept
```

Creates an instance with the current location
