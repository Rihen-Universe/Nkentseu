# nkentseu::traits::NkDecay

Type decay

`#include "NKCore/NkTraits.h"`


## Member type descriptions

### type

```cpp
using type = NkConditional_t<NkIsArray_v<U>, NkAddPointer_t<NkRemoveExtent_t<U>>, NkConditional_t<NkIsFunction_v<U>, NkAddPointer_t<U>, NkRemoveCV_t<U>>>
```


