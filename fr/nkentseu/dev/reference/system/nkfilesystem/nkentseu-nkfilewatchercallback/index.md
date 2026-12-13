# nkentseu::NkFileWatcherCallback



`#include "NKFileSystem/NkFileWatcher.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : nkentseu::NkSimpleFileWatcher

## Membres

### ~NkFileWatcherCallback

```cpp
virtual ~NkFileWatcherCallback()
```

Destructeur virtuel par défaut pour destruction correcte des dérivés.

### OnFileChanged

```cpp
virtual void OnFileChanged(const NkFileChangeEvent &event) = 0
```

Callback invoqué lors de la détection d'un changement.
