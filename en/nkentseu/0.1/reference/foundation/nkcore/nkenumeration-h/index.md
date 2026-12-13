# NkEnumeration.h

`#include "NKCore/NkEnumeration.h"`

## Types

- [nkentseu::NkEnumeration](../nkentseu-nkenumeration/index.md)

## Macros

### NK_ENUM_TO_STRING_BEGIN

```cpp
#define NK_ENUM_TO_STRING_BEGIN
```

Start of the block that generates ToString()

### NK_ENUM_TO_STRING_ADD_CONTENT

```cpp
#define NK_ENUM_TO_STRING_ADD_CONTENT(value_e)
```

Adds the name of a value if the matching flag is set

### NK_ENUM_TO_STRING_SET_CONTENT

```cpp
#define NK_ENUM_TO_STRING_SET_CONTENT(value_e)
```

Replaces the content if the value matches exactly

### NK_ENUM_TO_STRING_ADD_CONTENT2

```cpp
#define NK_ENUM_TO_STRING_ADD_CONTENT2(value_e)
```

Variant with the Enum:: prefix, for scoped enum class types

### NK_ENUM_TO_STRING_SET_CONTENT2

```cpp
#define NK_ENUM_TO_STRING_SET_CONTENT2(value_e)
```

SET variant with the Enum:: prefix, for scoped enum class types

### NK_ENUM_TO_STRING_END

```cpp
#define NK_ENUM_TO_STRING_END(not_value)
```

Ends the ToString() block, with a fallback for an unknown value

### NK_STRING_TO_ENUM_BEGIN

```cpp
#define NK_STRING_TO_ENUM_BEGIN(enum_name)
```

Start of the block that generates FromString()

### NK_STRING_TO_ENUM_ADD_CONTENT

```cpp
#define NK_STRING_TO_ENUM_ADD_CONTENT(value_e)
```

Adds a flag if the substring is found in the input

### NK_STRING_TO_ENUM_SET_CONTENT

```cpp
#define NK_STRING_TO_ENUM_SET_CONTENT(value_e)
```

Assigns the value if the string matches exactly

### NK_STRING_TO_ENUM_END

```cpp
#define NK_STRING_TO_ENUM_END(fallback_value)
```

Ends the FromString() block, with a fallback

