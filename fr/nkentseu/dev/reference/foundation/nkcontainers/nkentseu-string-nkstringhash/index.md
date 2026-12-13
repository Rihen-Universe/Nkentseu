# nkentseu::string::NkStringHash

Foncteur de hachage pour utilisation avec NkUnorderedMap.

`#include "NKContainers/String/NkStringHash.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### operator()

```cpp
usize operator()(NkStringView str) const NKENTSEU_NOEXCEPT
```

Opérateur de hachage pour NkStringView.

### operator()

```cpp
usize operator()(const char *str) const NKENTSEU_NOEXCEPT
```

Opérateur de hachage pour C-string.
