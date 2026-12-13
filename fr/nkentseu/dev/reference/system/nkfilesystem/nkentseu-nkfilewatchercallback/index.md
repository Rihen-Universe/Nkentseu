# nkentseu::NkFileWatcherCallback



`#include "NKFileSystem/NkFileWatcher.h"`

- Hérité par : nkentseu::NkSimpleFileWatcher

## Tutoriels

- Ton premier programme avec NKFileSystem
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des méthodes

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
