# NkFile.h

`#include "NKFileSystem/NkFile.h"`

## Types

- [nkentseu::NkFileMode](../nkentseu-nkfilemode/index.md)
- [nkentseu::NkSeekOrigin](../nkentseu-nkseekorigin/index.md)
- [nkentseu::NkFile](../nkentseu-nkfile/index.md)

## Fonctions

### operator|

```cpp
inline NkFileModeFlags operator|(NkFileModeFlags a, NkFileModeFlags b)
```



### operator&

```cpp
inline NkFileModeFlags operator&(NkFileModeFlags a, NkFileModeFlags b)
```



### NkHasFlag

```cpp
inline bool NkHasFlag(NkFileModeFlags value, NkFileModeFlags flag)
```

Vérifie si un flag est présent dans une valeur de mode.

## Alias

### NkFileModeFlags

```cpp
using NkFileModeFlags = NkFileMode
```



### NkFileMode

```cpp
using NkFileMode = ::nkentseu::NkFileMode
```



### NkSeekOrigin

```cpp
using NkSeekOrigin = ::nkentseu::NkSeekOrigin
```



### NkFile

```cpp
using NkFile = ::nkentseu::NkFile
```



