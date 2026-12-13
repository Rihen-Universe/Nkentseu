# nkentseu::NkSimpleFileWatcher



`#include "NKFileSystem/NkFileWatcher.h"`

- Hérite de : NkFileWatcherCallback

## Tutoriels

- NKFileSystem : chemins, fichiers et dossiers

## Descriptions des propriétés

### OnChanged

```cpp
CallbackFunc OnChanged
```

Pointeur vers la fonction callback utilisateur.

## Descriptions des méthodes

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

## Descriptions des types membres

### CallbackFunc

```cpp
using CallbackFunc = void (*)(const NkFileChangeEvent &)
```

Type de fonction callback compatible C-style.
