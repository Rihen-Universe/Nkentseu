# nkentseu::NkUnorderedSetDefaultHasher

Foncteur de hachage par défaut pour les éléments de NkUnorderedSet

`#include "NKContainers/Associative/NkUnorderedSet.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### operator()

```cpp
usize operator()(const T &value) const
```

Calcule le hash d'un élément selon l'algorithme FNV-1a
