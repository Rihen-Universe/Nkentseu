# nkentseu::NkHashMapDefaultHasher

Foncteur de hachage par défaut pour les clés de NkHashMap

`#include "NKContainers/Associative/NkHashMap.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### operator()

```cpp
usize operator()(const Key &key) const
```

Calcule le hash d'une clé en deleguant a `NkHash<Key>` (NKContainers/Functional/NkFunctional.h).
