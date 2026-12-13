# nkentseu::NkUnorderedMapDefaultHasher

Default hash functor for the keys of NkUnorderedMap

`#include "NKContainers/Associative/NkUnorderedMap.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### operator()

```cpp
usize operator()(const Key &key) const
```

Computes the hash of a key with the FNV-1a algorithm
