# nkentseu::NkFileWatcher



`#include "NKFileSystem/NkFileWatcher.h"`


## Tutoriels

- Ton premier programme avec NKFileSystem
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des méthodes

### NkFileWatcher

```cpp
NkFileWatcher()
```

Constructeur par défaut : initialise tous les membres à des valeurs neutres.

### NkFileWatcher

```cpp
NkFileWatcher(const char *path, NkFileWatcherCallback *callback, bool recursive = false)
```

Constructeur avec chemin C-string et callback.

### NkFileWatcher

```cpp
NkFileWatcher(const NkPath &path, NkFileWatcherCallback *callback, bool recursive = false)
```

Constructeur avec objet NkPath et callback.

### ~NkFileWatcher

```cpp
~NkFileWatcher()
```

Destructeur : arrête automatiquement la surveillance si active.

### NkFileWatcher

```cpp
NkFileWatcher(const NkFileWatcher &) = delete
```

Constructeur de copie supprimé.

### operator=

```cpp
NkFileWatcher &operator=(const NkFileWatcher &) = delete
```

Opérateur d'affectation supprimé.

### Start

```cpp
bool Start()
```

Démarre la surveillance asynchrone en arrière-plan.

### Stop

```cpp
void Stop()
```

Arrête la surveillance et libère les ressources associées.

### IsWatching

```cpp
bool IsWatching() const
```

Vérifie si la surveillance est actuellement active.

### SetPath

```cpp
void SetPath(const char *path)
```

Définit le chemin à surveiller (version C-string).

### SetPath

```cpp
void SetPath(const NkPath &path)
```

Définit le chemin à surveiller (version NkPath).

### SetCallback

```cpp
void SetCallback(NkFileWatcherCallback *callback)
```

Définit le callback de notification.

### SetRecursive

```cpp
void SetRecursive(bool recursive)
```

Active ou désactive la surveillance récursive.

### GetPath

```cpp
const NkString &GetPath() const
```

Accède au chemin actuellement surveillé.

### IsRecursive

```cpp
bool IsRecursive() const
```

Vérifie si le mode récursif est activé.
