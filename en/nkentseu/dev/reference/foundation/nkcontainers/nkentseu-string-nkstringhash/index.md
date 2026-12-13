# nkentseu::string::NkStringHash

Hash functor to use with NkUnorderedMap.

`#include "NKContainers/String/NkStringHash.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### operator()

```cpp
usize operator()(NkStringView str) const NKENTSEU_NOEXCEPT
```

Hash operator for NkStringView.

### operator()

```cpp
usize operator()(const char *str) const NKENTSEU_NOEXCEPT
```

Hash operator for a C-string.
