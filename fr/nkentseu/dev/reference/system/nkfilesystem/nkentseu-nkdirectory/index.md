# nkentseu::NkDirectory



`#include "NKFileSystem/NkDirectory.h"`


## Tutoriels

- Ton premier programme avec NKFileSystem
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des méthodes

### Create

```cpp
static bool Create(const char *path)
```

Crée un répertoire au chemin spécifié.

### Create

```cpp
static bool Create(const NkPath &path)
```

Crée un répertoire au chemin spécifié (version NkPath).

### CreateRecursive

```cpp
static bool CreateRecursive(const char *path)
```

Crée un répertoire et tous ses parents manquants (récursif).

### CreateRecursive

```cpp
static bool CreateRecursive(const NkPath &path)
```

Crée un répertoire et tous ses parents manquants (version NkPath).

### Delete

```cpp
static bool Delete(const char *path, bool recursive = false)
```

Supprime un répertoire.

### Delete

```cpp
static bool Delete(const NkPath &path, bool recursive = false)
```

Supprime un répertoire (version NkPath).

### MoveToTrash

```cpp
static bool MoveToTrash(const char *path)
```

Déplace un fichier OU un répertoire vers la corbeille du système (annulable).

### MoveToTrash

```cpp
static bool MoveToTrash(const NkPath &path)
```



### Exists

```cpp
static bool Exists(const char *path)
```

Vérifie si un répertoire existe sur le système.

### Exists

```cpp
static bool Exists(const NkPath &path)
```

Vérifie si un répertoire existe (version NkPath).

### Empty

```cpp
static bool Empty(const char *path)
```

Vérifie si un répertoire est vide (aucune entrée).

### Empty

```cpp
static bool Empty(const NkPath &path)
```

Vérifie si un répertoire est vide (version NkPath).

### GetFiles

```cpp
static NkVector<NkString> GetFiles(const char *path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Liste les fichiers correspondant à un pattern dans un répertoire.

### GetFiles

```cpp
static NkVector<NkString> GetFiles(const NkPath &path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Liste les fichiers (version NkPath).

### GetDirectories

```cpp
static NkVector<NkString> GetDirectories(const char *path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Liste les sous-répertoires correspondant à un pattern.

### GetDirectories

```cpp
static NkVector<NkString> GetDirectories(const NkPath &path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Liste les sous-répertoires (version NkPath).

### GetEntries

```cpp
static NkVector<NkDirectoryEntry> GetEntries(const char *path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Liste toutes les entrées (fichiers + répertoires) avec métadonnées.

### GetEntries

```cpp
static NkVector<NkDirectoryEntry> GetEntries(const NkPath &path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Liste toutes les entrées (version NkPath).

### Copy

```cpp
static bool Copy(const char *source, const char *dest, bool recursive = true, bool overwrite = false)
```

Copie un répertoire vers une destination.

### Copy

```cpp
static bool Copy(const NkPath &source, const NkPath &dest, bool recursive = true, bool overwrite = false)
```

Copie un répertoire (version NkPath).

### Move

```cpp
static bool Move(const char *source, const char *dest)
```

Déplace/renomme un répertoire.

### Move

```cpp
static bool Move(const NkPath &source, const NkPath &dest)
```

Déplace/renomme un répertoire (version NkPath).

### GetCurrentDirectory

```cpp
static NkPath GetCurrentDirectory()
```

Obtient le répertoire de travail courant du processus.

### SetCurrentDirectory

```cpp
static bool SetCurrentDirectory(const char *path)
```

Définit le répertoire de travail courant du processus.

### SetCurrentDirectory

```cpp
static bool SetCurrentDirectory(const NkPath &path)
```

Définit le répertoire de travail courant (version NkPath).

### GetTempDirectory

```cpp
static NkPath GetTempDirectory()
```

Obtient le répertoire temporaire du système.

### GetHomeDirectory

```cpp
static NkPath GetHomeDirectory()
```

Obtient le répertoire personnel de l'utilisateur (home).

### GetAppDataDirectory

```cpp
static NkPath GetAppDataDirectory()
```

Obtient le répertoire de configuration applicative.

### GetUserFolder

```cpp
static NkPath GetUserFolder(NkUserFolder which)
```

Le chemin d'un dossier usuel de l'utilisateur, RESOLU PAR LE SYSTEME. Rend un chemin VIDE quand le systeme ne le connait pas (le dossier n'existe pas, la plateforme n'a pas la notion) : l'appelant doit le tester, et un chemin vide vaut mieux qu'un chemin invente.

### Probe

```cpp
static NkDirProbe Probe(const char *path, bool directoriesOnly, bool skipHidden = true)
```

Le dossier contient-il AU MOINS UN element ? Arret au premier trouve.

## Descriptions des énumérations

### NkUserFolder

```cpp
enum class NkUserFolder : nkentseu::uint8
```



### NkDirProbe

```cpp
enum class NkDirProbe : nkentseu::uint8
```


