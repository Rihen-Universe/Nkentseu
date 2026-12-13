# nkentseu::traits::NkNounType

Extracts the plain type (without const, volatile or reference)

`#include "NKCore/NkTraits.h"`


## Member type descriptions

### type

```cpp
using type = NkRemoveCV_t<NkRemoveReference_t<T>>
```


