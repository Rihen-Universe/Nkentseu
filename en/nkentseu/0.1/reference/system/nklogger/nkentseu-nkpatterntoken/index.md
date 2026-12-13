# nkentseu::NkPatternToken

One token produced by the parsing of a formatting pattern.

`#include "NKLogger/NkLoggerFormatter.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### Type

```cpp
enum class Type : uint8
```

Categories of tokens supported in patterns.

### type

```cpp
Type type
```

Type of the token: decides how it is formatted.

### value

```cpp
NkString value
```

Value tied to the token: used only for NK_LITERAL.
