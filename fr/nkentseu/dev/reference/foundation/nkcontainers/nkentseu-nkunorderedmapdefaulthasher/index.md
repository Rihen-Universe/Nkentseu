# nkentseu::NkUnorderedMapDefaultHasher

Foncteur de hachage par défaut pour les clés de NkUnorderedMap

`#include "NKContainers/Associative/NkUnorderedMap.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### operator()

```cpp
usize operator()(const Key &key) const
```

Calcule le hash d'une clé selon l'algorithme FNV-1a
