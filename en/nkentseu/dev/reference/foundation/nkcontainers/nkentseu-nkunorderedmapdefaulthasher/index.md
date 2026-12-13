# nkentseu::NkUnorderedMapDefaultHasher

Default hash functor for the keys of NkUnorderedMap

`#include "NKContainers/Associative/NkUnorderedMap.h"`


## Method descriptions

### operator()

```cpp
usize operator()(const Key &key) const
```

Computes the hash of a key with the FNV-1a algorithm
