# nkentseu::NkUnorderedMapDefaultHasher

Foncteur de hachage par défaut pour les clés de NkUnorderedMap

`#include "NKContainers/Associative/NkUnorderedMap.h"`


## Descriptions des méthodes

### operator()

```cpp
usize operator()(const Key &key) const
```

Calcule le hash d'une clé selon l'algorithme FNV-1a
