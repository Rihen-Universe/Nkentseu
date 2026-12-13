# NkFile.h

`#include "NKFileSystem/NkFile.h"`

## Types

- [nkentseu::NkFileMode](../nkentseu-nkfilemode/index.md)
- [nkentseu::NkSeekOrigin](../nkentseu-nkseekorigin/index.md)
- [nkentseu::NkFile](../nkentseu-nkfile/index.md)

## Functions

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

Checks whether a flag is present in a mode value.

## Aliases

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



