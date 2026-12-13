# nkentseu::traits::NkNounType

Extraction du type nominal (sans CV ni référence)

`#include "NKCore/NkTraits.h"`


## Descriptions des types membres

### type

```cpp
using type = NkRemoveCV_t<NkRemoveReference_t<T>>
```


