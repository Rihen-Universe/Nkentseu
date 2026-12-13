# nkentseu::NkFileChangeEvent



`#include "NKFileSystem/NkFileWatcher.h"`


## Tutoriels

- Ton premier programme avec NKFileSystem
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des propriétés

### Type

```cpp
NkFileChangeType Type
```



### Path

```cpp
NkString Path
```



### OldPath

```cpp
NkString OldPath
```



### Timestamp

```cpp
nk_int64 Timestamp
```



## Descriptions des méthodes

### NkFileChangeEvent

```cpp
NkFileChangeEvent()
```

Constructeur par défaut : initialise tous les membres à des valeurs neutres.

### NkFileChangeEvent

```cpp
NkFileChangeEvent(NkFileChangeType type, const char *path)
```

Constructeur paramétré avec type et chemin.
