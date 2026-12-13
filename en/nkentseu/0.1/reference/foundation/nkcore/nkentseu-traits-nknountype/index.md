# nkentseu::traits::NkNounType

Extracts the plain type (without const, volatile or reference)

`#include "NKCore/NkTraits.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### type

```cpp
using type = NkRemoveCV_t<NkRemoveReference_t<T>>
```


