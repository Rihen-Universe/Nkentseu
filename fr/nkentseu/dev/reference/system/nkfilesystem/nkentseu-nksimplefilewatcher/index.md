# nkentseu::NkSimpleFileWatcher



`#include "NKFileSystem/NkFileWatcher.h"`

## Hiérarchie

- Classes de base : NkFileWatcherCallback
- Classes dérivées : aucune

## Membres

### CallbackFunc

```cpp
using CallbackFunc = void (*)(const NkFileChangeEvent &)
```

Type de fonction callback compatible C-style.

### OnChanged

```cpp
CallbackFunc OnChanged
```

Pointeur vers la fonction callback utilisateur.

### NkSimpleFileWatcher

```cpp
NkSimpleFileWatcher(const char *path, bool recursive = false)
```

Constructeur avec chemin et option de récursivité.

### OnFileChanged

```cpp
void OnFileChanged(const NkFileChangeEvent &event) override
```

Implémentation du callback interne forwardant vers OnChanged.

### Start

```cpp
bool Start()
```

Démarre la surveillance (délègue à mWatcher.Start()).

### Stop

```cpp
void Stop()
```

Arrête la surveillance (délègue à mWatcher.Stop()).

### IsWatching

```cpp
bool IsWatching() const
```

Vérifie l'état de surveillance (délègue à mWatcher.IsWatching()).
