# nkentseu::NkFileSystem



`#include "NKFileSystem/NkFileSystem.h"`


## Tutoriels

- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des méthodes

### GetDrives

```cpp
static NkVector<NkDriveInfo> GetDrives()
```

Énumère tous les lecteurs/logical drives disponibles sur le système.

### GetDriveInfo

```cpp
static NkDriveInfo GetDriveInfo(const char *path)
```

Obtient les informations détaillées d'un lecteur à partir d'un chemin.

### GetDriveInfo

```cpp
static NkDriveInfo GetDriveInfo(const NkPath &path)
```

Obtient les informations détaillées d'un lecteur à partir d'un NkPath.

### GetTotalSpace

```cpp
static nk_int64 GetTotalSpace(const char *path)
```

Obtient la taille totale d'un volume en octets.

### GetTotalSpace

```cpp
static nk_int64 GetTotalSpace(const NkPath &path)
```

Obtient la taille totale d'un volume en octets (version NkPath).

### GetFreeSpace

```cpp
static nk_int64 GetFreeSpace(const char *path)
```

Obtient l'espace libre total d'un volume en octets.

### GetFreeSpace

```cpp
static nk_int64 GetFreeSpace(const NkPath &path)
```

Obtient l'espace libre total d'un volume en octets (version NkPath).

### GetAvailableSpace

```cpp
static nk_int64 GetAvailableSpace(const char *path)
```

Obtient l'espace disponible pour l'utilisateur en octets.

### GetAvailableSpace

```cpp
static nk_int64 GetAvailableSpace(const NkPath &path)
```

Obtient l'espace disponible pour l'utilisateur en octets (version NkPath).

### GetFileAttributes

```cpp
static NkFileAttributes GetFileAttributes(const char *path)
```

Obtient tous les attributs d'un fichier ou répertoire.

### GetFileAttributes

```cpp
static NkFileAttributes GetFileAttributes(const NkPath &path)
```

Obtient tous les attributs d'un fichier ou répertoire (version NkPath).

### SetFileAttributes

```cpp
static bool SetFileAttributes(const char *path, const NkFileAttributes &attrs)
```

Définit les attributs d'un fichier ou répertoire.

### SetFileAttributes

```cpp
static bool SetFileAttributes(const NkPath &path, const NkFileAttributes &attrs)
```

Définit les attributs d'un fichier ou répertoire (version NkPath).

### SetReadOnly

```cpp
static bool SetReadOnly(const char *path, bool readOnly)
```

Définit ou supprime l'attribut lecture seule d'un fichier.

### SetReadOnly

```cpp
static bool SetReadOnly(const NkPath &path, bool readOnly)
```

Définit ou supprime l'attribut lecture seule d'un fichier (version NkPath).

### SetHidden

```cpp
static bool SetHidden(const char *path, bool hidden)
```

Définit ou supprime l'attribut caché d'un fichier (Windows uniquement).

### SetHidden

```cpp
static bool SetHidden(const NkPath &path, bool hidden)
```

Définit ou supprime l'attribut caché d'un fichier (version NkPath, Windows uniquement).

### GetCreationTime

```cpp
static nk_int64 GetCreationTime(const char *path)
```

Obtient l'horodatage de création d'un fichier.

### GetCreationTime

```cpp
static nk_int64 GetCreationTime(const NkPath &path)
```

Obtient l'horodatage de création d'un fichier (version NkPath).

### GetLastAccessTime

```cpp
static nk_int64 GetLastAccessTime(const char *path)
```

Obtient l'horodatage du dernier accès d'un fichier.

### GetLastAccessTime

```cpp
static nk_int64 GetLastAccessTime(const NkPath &path)
```

Obtient l'horodatage du dernier accès d'un fichier (version NkPath).

### GetLastWriteTime

```cpp
static nk_int64 GetLastWriteTime(const char *path)
```

Obtient l'horodatage de la dernière modification d'un fichier.

### GetLastWriteTime

```cpp
static nk_int64 GetLastWriteTime(const NkPath &path)
```

Obtient l'horodatage de la dernière modification d'un fichier (version NkPath).

### SetCreationTime

```cpp
static bool SetCreationTime(const char *path, nk_int64 time)
```

Définit l'horodatage de création d'un fichier (Windows uniquement).

### SetCreationTime

```cpp
static bool SetCreationTime(const NkPath &path, nk_int64 time)
```

Définit l'horodatage de création d'un fichier (version NkPath, Windows uniquement).

### SetLastAccessTime

```cpp
static bool SetLastAccessTime(const char *path, nk_int64 time)
```

Définit l'horodatage du dernier accès d'un fichier.

### SetLastAccessTime

```cpp
static bool SetLastAccessTime(const NkPath &path, nk_int64 time)
```

Définit l'horodatage du dernier accès d'un fichier (version NkPath).

### SetLastWriteTime

```cpp
static bool SetLastWriteTime(const char *path, nk_int64 time)
```

Définit l'horodatage de la dernière modification d'un fichier.

### SetLastWriteTime

```cpp
static bool SetLastWriteTime(const NkPath &path, nk_int64 time)
```

Définit l'horodatage de la dernière modification d'un fichier (version NkPath).

### IsValidFileName

```cpp
static bool IsValidFileName(const char *name)
```

Vérifie si un nom de fichier est valide (sans chemin).

### IsValidPath

```cpp
static bool IsValidPath(const char *path)
```

Vérifie si un chemin complet est syntaxiquement valide.

### GetAbsolutePath

```cpp
static NkString GetAbsolutePath(const char *path)
```

Obtient le chemin absolu équivalent d'un chemin relatif.

### GetAbsolutePath

```cpp
static NkString GetAbsolutePath(const NkPath &path)
```

Obtient le chemin absolu équivalent d'un chemin relatif (version NkPath).

### GetRelativePath

```cpp
static NkString GetRelativePath(const char *from, const char *to)
```

Calcule le chemin relatif d'une cible par rapport à une origine.

### GetRelativePath

```cpp
static NkString GetRelativePath(const NkPath &from, const NkPath &to)
```

Calcule le chemin relatif d'une cible par rapport à une origine (version NkPath).

### GetFileSystemType

```cpp
static NkFileSystemType GetFileSystemType(const char *path)
```

Obtient le type de système de fichiers d'un volume.

### GetFileSystemType

```cpp
static NkFileSystemType GetFileSystemType(const NkPath &path)
```

Obtient le type de système de fichiers d'un volume (version NkPath).

### IsCaseSensitive

```cpp
static bool IsCaseSensitive(const char *path)
```

Vérifie si le système de fichiers est sensible à la casse.

### IsCaseSensitive

```cpp
static bool IsCaseSensitive(const NkPath &path)
```

Vérifie si le système de fichiers est sensible à la casse (version NkPath).

### IsSymbolicLink

```cpp
static bool IsSymbolicLink(const char *path)
```

Vérifie si un chemin pointe vers un lien symbolique.

### IsSymbolicLink

```cpp
static bool IsSymbolicLink(const NkPath &path)
```

Vérifie si un chemin pointe vers un lien symbolique (version NkPath).

### GetSymbolicLinkTarget

```cpp
static NkString GetSymbolicLinkTarget(const char *path)
```

Obtient la cible d'un lien symbolique.

### GetSymbolicLinkTarget

```cpp
static NkString GetSymbolicLinkTarget(const NkPath &path)
```

Obtient la cible d'un lien symbolique (version NkPath).

### CreateSymbolicLink

```cpp
static bool CreateSymbolicLink(const char *link, const char *target)
```

Crée un nouveau lien symbolique pointant vers une cible.

### CreateSymbolicLink

```cpp
static bool CreateSymbolicLink(const NkPath &link, const NkPath &target)
```

Crée un nouveau lien symbolique pointant vers une cible (version NkPath).
