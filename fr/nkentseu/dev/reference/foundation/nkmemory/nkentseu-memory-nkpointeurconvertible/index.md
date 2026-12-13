# nkentseu::memory::NkPointeurConvertible

Vrai si un U* se convertit IMPLICITEMENT en T* (Derivee -> Base, T -> const T)

`#include "NKMemory/NkSharedPtr.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### value

```cpp
static constexpr nk_bool value = sizeof(Essai(static_cast<U *>(nullptr))) == sizeof(char)
```


