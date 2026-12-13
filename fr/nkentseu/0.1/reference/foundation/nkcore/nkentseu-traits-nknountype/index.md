# nkentseu::traits::NkNounType

Extraction du type nominal (sans CV ni référence)

`#include "NKCore/NkTraits.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### type

```cpp
using type = NkRemoveCV_t<NkRemoveReference_t<T>>
```


