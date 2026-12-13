# nkentseu::NkFileChangeEvent



`#include "NKFileSystem/NkFileWatcher.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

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
