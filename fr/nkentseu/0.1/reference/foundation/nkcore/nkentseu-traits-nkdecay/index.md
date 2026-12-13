# nkentseu::traits::NkDecay

Dégénérescence de type (decay)

`#include "NKCore/NkTraits.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### type

```cpp
using type = NkConditional_t<NkIsArray_v<U>, NkAddPointer_t<NkRemoveExtent_t<U>>, NkConditional_t<NkIsFunction_v<U>, NkAddPointer_t<U>, NkRemoveCV_t<U>>>
```


