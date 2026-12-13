# nkentseu::string::NkSeededStringHash

Foncteur de hachage paramétrable avec graine.

`#include "NKContainers/String/NkStringHash.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### seed

```cpp
SeedType seed
```



### NkSeededStringHash

```cpp
explicit NkSeededStringHash(SeedType seed_ = 0)
```

Constructeur avec initialisation de la graine.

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
