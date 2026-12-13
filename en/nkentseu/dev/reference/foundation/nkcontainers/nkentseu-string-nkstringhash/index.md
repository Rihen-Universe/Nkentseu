# nkentseu::string::NkStringHash

Hash functor to use with NkUnorderedMap.

`#include "NKContainers/String/NkStringHash.h"`


## Method descriptions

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
