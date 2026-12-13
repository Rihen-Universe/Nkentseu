# nkentseu::NkPath



`#include "NKFileSystem/NkPath.h"`


## Tutoriels

- Ton premier programme avec NKFileSystem
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des méthodes

### NkPath

```cpp
NkPath()
```

Constructeur par défaut : chemin vide.

### NkPath

```cpp
NkPath(const char *path)
```

Constructeur depuis une C-string.

### NkPath

```cpp
NkPath(const NkString &path)
```

Constructeur depuis NkString.

### NkPath

```cpp
NkPath(const NkPath &other)
```

Constructeur de copie.

### operator=

```cpp
NkPath &operator=(const NkPath &other)
```

Affectation depuis une autre instance NkPath.

### operator=

```cpp
NkPath &operator=(const char *path)
```

Affectation depuis une C-string.

### operator=

```cpp
NkPath &operator=(const NkString &path)
```

Affectation depuis NkString.

### Append

```cpp
NkPath &Append(const char *component)
```

Ajoute un composant au chemin courant.

### Append

```cpp
NkPath &Append(const NkPath &other)
```

Ajoute un autre chemin au chemin courant.

### Append

```cpp
NkPath &Append(const NkString &other)
```

Ajoute une chaîne au chemin courant.

### operator/

```cpp
NkPath operator/(const NkString &component) const
```

Opérateur de jointure : crée un nouveau chemin combiné.

### operator/

```cpp
NkPath operator/(const char *component) const
```

Opérateur de jointure : crée un nouveau chemin combiné.

### operator/

```cpp
NkPath operator/(const NkPath &other) const
```

Opérateur de jointure : crée un nouveau chemin combiné.

### GetDirectory

```cpp
NkString GetDirectory() const
```

Obtient le répertoire parent du chemin.

### GetFileName

```cpp
NkString GetFileName() const
```

Obtient le nom du fichier avec extension.

### GetFileNameWithoutExtension

```cpp
NkString GetFileNameWithoutExtension() const
```

Obtient le nom du fichier sans son extension.

### GetExtension

```cpp
NkString GetExtension() const
```

Obtient l'extension du fichier (incluant le point).

### GetRoot

```cpp
NkString GetRoot() const
```

Obtient la racine du chemin (ex: "C:/" ou "/").

### IsAbsolute

```cpp
bool IsAbsolute() const
```

Vérifie si le chemin est absolu.

### IsRelative

```cpp
bool IsRelative() const
```

Vérifie si le chemin est relatif.

### HasExtension

```cpp
bool HasExtension() const
```

Vérifie si le chemin a une extension.

### HasFileName

```cpp
bool HasFileName() const
```

Vérifie si le chemin a un nom de fichier.

### ReplaceExtension

```cpp
NkPath &ReplaceExtension(const char *newExt)
```

Remplace l'extension du fichier.

### ReplaceFileName

```cpp
NkPath &ReplaceFileName(const char *newName)
```

Remplace le nom du fichier (garde le répertoire et change l'extension si incluse).

### ReplaceExtension

```cpp
NkPath &ReplaceExtension(const NkString &newExt)
```

Remplace l'extension du fichier (version NkString).

### ReplaceFileName

```cpp
NkPath &ReplaceFileName(const NkString &newName)
```

Remplace le nom du fichier (version NkString).

### RemoveFileName

```cpp
NkPath &RemoveFileName()
```

Supprime le nom du fichier, ne garde que le répertoire.

### GetParent

```cpp
NkPath GetParent() const
```

Obtient le chemin parent sans modifier l'instance courante.

### CStr

```cpp
const char *CStr() const
```

Obtient le chemin en tant que C-string.

### ToString

```cpp
NkString ToString() const
```

Convertit le chemin en NkString.

### ToNative

```cpp
NkString ToNative() const
```

Convertit le chemin vers le format natif de la plateforme.

### operator==

```cpp
bool operator==(const NkPath &other) const
```

Égalité : comparaison chaîne par chaîne.

### operator!=

```cpp
bool operator!=(const NkPath &other) const
```

Inégalité : inverse de operator==.

### GetCurrentDirectory

```cpp
static NkPath GetCurrentDirectory()
```

Obtient le répertoire de travail courant du processus.

### GetNkCurrentDirectory

```cpp
static NkPath GetNkCurrentDirectory()
```



### GetExecutableDirectory

```cpp
static NkPath GetExecutableDirectory()
```

Obtient le répertoire contenant l'exécutable courant. Plus robuste que GetCurrentDirectory() si le binaire est lancé depuis un dossier différent (ex: raccourci, IDE, CI).

### LocateResource

```cpp
static NkString LocateResource(const char *relative, bool warnIfMissing = true)
```

TROUVE UNE RESSOURCE LIVREE (police, texture, icone, langue, shader, document d'interface...) quel que soit le dossier de lancement.

### LocateResource

```cpp
static NkString LocateResource(std::initializer_list<const char *> variants, bool warnIfMissing = true)
```

Idem avec plusieurs VARIANTES d'un meme chemin, par exemple { "Applications/NKCode/data/fonts", "data/fonts" } : la premiere vaut pour le depot, la seconde pour un paquet.

### GetTempDirectory

```cpp
static NkPath GetTempDirectory()
```

Obtient le répertoire temporaire du système.

### Combine

```cpp
static NkPath Combine(const char *path1, const char *path2)
```

Combine deux chemins en un seul.

### IsValidPath

```cpp
static bool IsValidPath(const char *path)
```

Valide qu'un chemin ne contient pas de caractères interdits.

### Combine

```cpp
static NkPath Combine(const NkString &path1, const NkString &path2)
```

Combine deux chemins en un seul (version NkString).

### IsValidPath

```cpp
static bool IsValidPath(const NkString &path)
```

Valide qu'un chemin ne contient pas de caractères interdits (version NkString).
