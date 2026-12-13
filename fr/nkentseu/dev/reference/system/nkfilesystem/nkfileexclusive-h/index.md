# NkFileExclusive.h

`#include "NKFileSystem/NkFileExclusive.h"`

## Types

- [nkentseu::NkCreateExclusiveResult](../nkentseu-nkcreateexclusiveresult/index.md)

## Fonctions

### NkFileCreateExclusive

```cpp
NkCreateExclusiveResult NkFileCreateExclusive(const char *path, const void *data, usize size)
```

Crée `path` SEULEMENT si ce nom est libre, puis y écrit `size` octets tels quels (aucune conversion de fin de ligne). Atomique entre processus d'une même machine : de plusieurs appels simultanés sur le même nom, un seul rend NK_CREATED.

### NkFileExclusiveMutation

```cpp
bool NkFileExclusiveMutation()
```

Vrai si la contre-épreuve des bancs est active (NK_FS_MUTATION=exclusif-non-atomique), lue une fois.

