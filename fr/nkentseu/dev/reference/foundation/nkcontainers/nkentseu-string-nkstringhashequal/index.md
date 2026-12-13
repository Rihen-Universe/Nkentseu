# nkentseu::string::NkStringHashEqual

Comparateur d'égalité pour utilisation avec les foncteurs de hachage.

`#include "NKContainers/String/NkStringHash.h"`


## Descriptions des méthodes

### operator()

```cpp
bool operator()(NkStringView lhs, NkStringView rhs) const NKENTSEU_NOEXCEPT
```

Compare deux NkStringView pour l'égalité.

### operator()

```cpp
bool operator()(const char *lhs, const char *rhs) const NKENTSEU_NOEXCEPT
```

Compare deux C-strings pour l'égalité.
