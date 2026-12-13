# nkentseu::traits::NkRemoveCV

Removes the const and volatile qualifiers

`#include "NKCore/NkTraits.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### type

```cpp
using type = NkRemoveVolatile_t<NkRemoveConst_t<T>>
```


