# nkentseu::string::NkSeededStringHash

Hash functor that can be set with a seed.

`#include "NKContainers/String/NkStringHash.h"`


## Property descriptions

### seed

```cpp
SeedType seed
```



## Method descriptions

### NkSeededStringHash

```cpp
explicit NkSeededStringHash(SeedType seed_ = 0)
```

Constructor that initializes the seed.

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
