# nkentseu::NkHashMapDefaultHasher

Foncteur de hachage par défaut pour les clés de NkHashMap

`#include "NKContainers/Associative/NkHashMap.h"`


## Descriptions des méthodes

### operator()

```cpp
usize operator()(const Key &key) const
```

Calcule le hash d'une clé en deleguant a `NkHash<Key>` (NKContainers/Functional/NkFunctional.h).
