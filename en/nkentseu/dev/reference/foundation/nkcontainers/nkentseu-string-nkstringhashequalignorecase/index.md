# nkentseu::string::NkStringHashEqualIgnoreCase

Case-insensitive equality comparator.

`#include "NKContainers/String/NkStringHash.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### operator()

```cpp
bool operator()(NkStringView lhs, NkStringView rhs) const NKENTSEU_NOEXCEPT
```

Compares two NkStringView ignoring the case.

### operator()

```cpp
bool operator()(const char *lhs, const char *rhs) const NKENTSEU_NOEXCEPT
```

Compares two C-strings ignoring the case.
