# nkentseu::NkDirectory



`#include "NKFileSystem/NkDirectory.h"`


## Tutorials

- Your first program with NKFileSystem
- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Method descriptions

### Create

```cpp
static bool Create(const char *path)
```

Creates a directory at the given path.

### Create

```cpp
static bool Create(const NkPath &path)
```

Creates a directory at the given path (NkPath version).

### CreateRecursive

```cpp
static bool CreateRecursive(const char *path)
```

Creates a directory and all its missing parents (recursive).

### CreateRecursive

```cpp
static bool CreateRecursive(const NkPath &path)
```

Creates a directory and all its missing parents (NkPath version).

### Delete

```cpp
static bool Delete(const char *path, bool recursive = false)
```

Deletes a directory.

### Delete

```cpp
static bool Delete(const NkPath &path, bool recursive = false)
```

Deletes a directory (NkPath version).

### MoveToTrash

```cpp
static bool MoveToTrash(const char *path)
```

Moves a file OR a directory to the system trash (can be undone).

### MoveToTrash

```cpp
static bool MoveToTrash(const NkPath &path)
```



### Exists

```cpp
static bool Exists(const char *path)
```

Checks whether a directory exists on the system.

### Exists

```cpp
static bool Exists(const NkPath &path)
```

Checks whether a directory exists (NkPath version).

### Empty

```cpp
static bool Empty(const char *path)
```

Checks whether a directory is empty (no entry).

### Empty

```cpp
static bool Empty(const NkPath &path)
```

Checks whether a directory is empty (NkPath version).

### GetFiles

```cpp
static NkVector<NkString> GetFiles(const char *path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Lists the files that match a pattern in a directory.

### GetFiles

```cpp
static NkVector<NkString> GetFiles(const NkPath &path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Lists the files (NkPath version).

### GetDirectories

```cpp
static NkVector<NkString> GetDirectories(const char *path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Lists the subdirectories that match a pattern.

### GetDirectories

```cpp
static NkVector<NkString> GetDirectories(const NkPath &path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Lists the subdirectories (NkPath version).

### GetEntries

```cpp
static NkVector<NkDirectoryEntry> GetEntries(const char *path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Lists all the entries (files and directories) with their metadata.

### GetEntries

```cpp
static NkVector<NkDirectoryEntry> GetEntries(const NkPath &path, const char *pattern = "*", NkSearchOption option = NkSearchOption::NK_TOP_DIRECTORY_ONLY)
```

Lists all the entries (NkPath version).

### Copy

```cpp
static bool Copy(const char *source, const char *dest, bool recursive = true, bool overwrite = false)
```

Copies a directory to a destination.

### Copy

```cpp
static bool Copy(const NkPath &source, const NkPath &dest, bool recursive = true, bool overwrite = false)
```

Copies a directory (NkPath version).

### Move

```cpp
static bool Move(const char *source, const char *dest)
```

Moves or renames a directory.

### Move

```cpp
static bool Move(const NkPath &source, const NkPath &dest)
```

Moves or renames a directory (NkPath version).

### GetCurrentDirectory

```cpp
static NkPath GetCurrentDirectory()
```

Gets the current working directory of the process.

### SetCurrentDirectory

```cpp
static bool SetCurrentDirectory(const char *path)
```

Sets the current working directory of the process.

### SetCurrentDirectory

```cpp
static bool SetCurrentDirectory(const NkPath &path)
```

Sets the current working directory (NkPath version).

### GetTempDirectory

```cpp
static NkPath GetTempDirectory()
```

Gets the temporary directory of the system.

### GetHomeDirectory

```cpp
static NkPath GetHomeDirectory()
```

Gets the personal directory (home) of the user.

### GetAppDataDirectory

```cpp
static NkPath GetAppDataDirectory()
```

Gets the application configuration directory.

### GetUserFolder

```cpp
static NkPath GetUserFolder(NkUserFolder which)
```

The path of a usual folder of the user, RESOLVED BY THE SYSTEM. Returns an EMPTY path when the system does not know it (the folder does not exist, or the platform has no such idea): the caller must test it, and an empty path is better than an invented one.

### Probe

```cpp
static NkDirProbe Probe(const char *path, bool directoriesOnly, bool skipHidden = true)
```

Does the folder hold AT LEAST ONE element? Stops at the first one found.

## Enumeration descriptions

### NkUserFolder

```cpp
enum class NkUserFolder : nkentseu::uint8
```



### NkDirProbe

```cpp
enum class NkDirProbe : nkentseu::uint8
```


