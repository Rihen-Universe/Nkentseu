# nkentseu::string::NkStringHashEqualIgnoreCase

Comparateur d'égalité insensible à la casse.

`#include "NKContainers/String/NkStringHash.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### operator()

```cpp
bool operator()(NkStringView lhs, NkStringView rhs) const NKENTSEU_NOEXCEPT
```

Compare deux NkStringView sans tenir compte de la casse.

### operator()

```cpp
bool operator()(const char *lhs, const char *rhs) const NKENTSEU_NOEXCEPT
```

Compare deux C-strings sans tenir compte de la casse.
