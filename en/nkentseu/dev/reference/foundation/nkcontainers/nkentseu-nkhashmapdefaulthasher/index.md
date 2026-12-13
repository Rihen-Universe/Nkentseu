# nkentseu::NkHashMapDefaultHasher

Default hash functor for the keys of NkHashMap

`#include "NKContainers/Associative/NkHashMap.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### operator()

```cpp
usize operator()(const Key &key) const
```

Computes the hash of a key by delegating to `NkHash<Key>` (NKContainers/Functional/NkFunctional.h).
