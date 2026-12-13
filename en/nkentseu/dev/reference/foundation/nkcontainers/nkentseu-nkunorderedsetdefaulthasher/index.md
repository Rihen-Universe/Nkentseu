# nkentseu::NkUnorderedSetDefaultHasher

Default hash functor for the elements of NkUnorderedSet

`#include "NKContainers/Associative/NkUnorderedSet.h"`


## Method descriptions

### operator()

```cpp
usize operator()(const T &value) const
```

Computes the hash of an element with the FNV-1a algorithm
