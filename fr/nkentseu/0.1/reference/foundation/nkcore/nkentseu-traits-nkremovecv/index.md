# nkentseu::traits::NkRemoveCV

Suppression des qualifications const et volatile

`#include "NKCore/NkTraits.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### type

```cpp
using type = NkRemoveVolatile_t<NkRemoveConst_t<T>>
```


