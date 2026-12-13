# nkentseu::NkFileAttributes



`#include "NKFileSystem/NkFileSystem.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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



### NkFileAttributes

```cpp
NkFileAttributes()
```

Default constructor: sets every flag to false and the timestamps to 0.
