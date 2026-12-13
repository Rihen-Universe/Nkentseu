# nkentseu::NkUnorderedSetDefaultHasher

Default hash functor for the elements of NkUnorderedSet

`#include "NKContainers/Associative/NkUnorderedSet.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### operator()

```cpp
usize operator()(const T &value) const
```

Computes the hash of an element with the FNV-1a algorithm
