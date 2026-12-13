# nkentseu::NkFileAttributes



`#include "NKFileSystem/NkFileSystem.h"`


## Tutoriels

- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des propriétés

### IsReadOnly

```cpp
bool IsReadOnly
```



### IsHidden

```cpp
bool IsHidden
```



### IsSystem

```cpp
bool IsSystem
```



### IsArchive

```cpp
bool IsArchive
```



### IsCompressed

```cpp
bool IsCompressed
```



### IsEncrypted

```cpp
bool IsEncrypted
```



### CreationTime

```cpp
nk_int64 CreationTime
```



### LastAccessTime

```cpp
nk_int64 LastAccessTime
```



### LastWriteTime

```cpp
nk_int64 LastWriteTime
```



## Descriptions des méthodes

### NkFileAttributes

```cpp
NkFileAttributes()
```

Constructeur par défaut : initialise tous les indicateurs à false et timestamps à 0.
