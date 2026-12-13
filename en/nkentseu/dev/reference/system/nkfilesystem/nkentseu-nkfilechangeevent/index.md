# nkentseu::NkFileChangeEvent



`#include "NKFileSystem/NkFileWatcher.h"`


## Tutorials

- Your first program with NKFileSystem
- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Property descriptions

### Type

```cpp
NkFileChangeType Type
```



### Path

```cpp
NkString Path
```



### OldPath

```cpp
NkString OldPath
```



### Timestamp

```cpp
nk_int64 Timestamp
```



## Method descriptions

### NkFileChangeEvent

```cpp
NkFileChangeEvent()
```

Default constructor: sets every member to a neutral value.

### NkFileChangeEvent

```cpp
NkFileChangeEvent(NkFileChangeType type, const char *path)
```

Constructor with a type and a path.
