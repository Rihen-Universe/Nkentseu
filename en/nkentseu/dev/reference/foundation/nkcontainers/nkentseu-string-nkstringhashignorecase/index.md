# nkentseu::string::NkStringHashIgnoreCase

Case-insensitive hash functor for NkUnorderedMap.

`#include "NKContainers/String/NkStringHash.h"`


## Method descriptions

### operator()

```cpp
usize operator()(NkStringView str) const NKENTSEU_NOEXCEPT
```

Case-insensitive hash operator for NkStringView.

### operator()

```cpp
usize operator()(const char *str) const NKENTSEU_NOEXCEPT
```

Case-insensitive hash operator for a C-string.
