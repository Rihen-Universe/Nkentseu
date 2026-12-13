# nkentseu::string::NkStringHashIgnoreCase

Foncteur de hachage insensible à la casse pour NkUnorderedMap.

`#include "NKContainers/String/NkStringHash.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### operator()

```cpp
usize operator()(NkStringView str) const NKENTSEU_NOEXCEPT
```

Opérateur de hachage insensible à la casse pour NkStringView.

### operator()

```cpp
usize operator()(const char *str) const NKENTSEU_NOEXCEPT
```

Opérateur de hachage insensible à la casse pour C-string.
