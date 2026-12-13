# nkentseu::string::NkStringHashEqual

Equality comparator to use with the hash functors.

`#include "NKContainers/String/NkStringHash.h"`


## Method descriptions

### operator()

```cpp
bool operator()(NkStringView lhs, NkStringView rhs) const NKENTSEU_NOEXCEPT
```

Compares two NkStringView for equality.

### operator()

```cpp
bool operator()(const char *lhs, const char *rhs) const NKENTSEU_NOEXCEPT
```

Compares two C-strings for equality.
