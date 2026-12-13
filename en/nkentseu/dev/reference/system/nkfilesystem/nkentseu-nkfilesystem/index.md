# nkentseu::NkFileSystem



`#include "NKFileSystem/NkFileSystem.h"`


## Tutorials

- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Method descriptions

### GetDrives

```cpp
static NkVector<NkDriveInfo> GetDrives()
```

Lists all the drives and logical drives available on the system.

### GetDriveInfo

```cpp
static NkDriveInfo GetDriveInfo(const char *path)
```

Gets the detailed information of a drive from a path.

### GetDriveInfo

```cpp
static NkDriveInfo GetDriveInfo(const NkPath &path)
```

Gets the detailed information of a drive from an NkPath.

### GetTotalSpace

```cpp
static nk_int64 GetTotalSpace(const char *path)
```

Gets the total size of a volume in bytes.

### GetTotalSpace

```cpp
static nk_int64 GetTotalSpace(const NkPath &path)
```

Gets the total size of a volume in bytes (NkPath version).

### GetFreeSpace

```cpp
static nk_int64 GetFreeSpace(const char *path)
```

Gets the total free space of a volume in bytes.

### GetFreeSpace

```cpp
static nk_int64 GetFreeSpace(const NkPath &path)
```

Gets the total free space of a volume in bytes (NkPath version).

### GetAvailableSpace

```cpp
static nk_int64 GetAvailableSpace(const char *path)
```

Gets the space available to the user in bytes.

### GetAvailableSpace

```cpp
static nk_int64 GetAvailableSpace(const NkPath &path)
```

Gets the space available to the user in bytes (NkPath version).

### GetFileAttributes

```cpp
static NkFileAttributes GetFileAttributes(const char *path)
```

Gets all the attributes of a file or directory.

### GetFileAttributes

```cpp
static NkFileAttributes GetFileAttributes(const NkPath &path)
```

Gets all the attributes of a file or directory (NkPath version).

### SetFileAttributes

```cpp
static bool SetFileAttributes(const char *path, const NkFileAttributes &attrs)
```

Sets the attributes of a file or directory.

### SetFileAttributes

```cpp
static bool SetFileAttributes(const NkPath &path, const NkFileAttributes &attrs)
```

Sets the attributes of a file or directory (NkPath version).

### SetReadOnly

```cpp
static bool SetReadOnly(const char *path, bool readOnly)
```

Sets or removes the read-only attribute of a file.

### SetReadOnly

```cpp
static bool SetReadOnly(const NkPath &path, bool readOnly)
```

Sets or removes the read-only attribute of a file (NkPath version).

### SetHidden

```cpp
static bool SetHidden(const char *path, bool hidden)
```

Sets or removes the hidden attribute of a file (Windows only).

### SetHidden

```cpp
static bool SetHidden(const NkPath &path, bool hidden)
```

Sets or removes the hidden attribute of a file (NkPath version, Windows only).

### GetCreationTime

```cpp
static nk_int64 GetCreationTime(const char *path)
```

Gets the creation timestamp of a file.

### GetCreationTime

```cpp
static nk_int64 GetCreationTime(const NkPath &path)
```

Gets the creation timestamp of a file (NkPath version).

### GetLastAccessTime

```cpp
static nk_int64 GetLastAccessTime(const char *path)
```

Gets the last access timestamp of a file.

### GetLastAccessTime

```cpp
static nk_int64 GetLastAccessTime(const NkPath &path)
```

Gets the last access timestamp of a file (NkPath version).

### GetLastWriteTime

```cpp
static nk_int64 GetLastWriteTime(const char *path)
```

Gets the timestamp of the last modification of a file.

### GetLastWriteTime

```cpp
static nk_int64 GetLastWriteTime(const NkPath &path)
```

Gets the timestamp of the last modification of a file (NkPath version).

### SetCreationTime

```cpp
static bool SetCreationTime(const char *path, nk_int64 time)
```

Sets the creation timestamp of a file (Windows only).

### SetCreationTime

```cpp
static bool SetCreationTime(const NkPath &path, nk_int64 time)
```

Sets the creation timestamp of a file (NkPath version, Windows only).

### SetLastAccessTime

```cpp
static bool SetLastAccessTime(const char *path, nk_int64 time)
```

Sets the last access timestamp of a file.

### SetLastAccessTime

```cpp
static bool SetLastAccessTime(const NkPath &path, nk_int64 time)
```

Sets the last access timestamp of a file (NkPath version).

### SetLastWriteTime

```cpp
static bool SetLastWriteTime(const char *path, nk_int64 time)
```

Sets the timestamp of the last modification of a file.

### SetLastWriteTime

```cpp
static bool SetLastWriteTime(const NkPath &path, nk_int64 time)
```

Sets the timestamp of the last modification of a file (NkPath version).

### IsValidFileName

```cpp
static bool IsValidFileName(const char *name)
```

Checks whether a file name is valid (without a path).

### IsValidPath

```cpp
static bool IsValidPath(const char *path)
```

Checks whether a full path is valid in its syntax.

### GetAbsolutePath

```cpp
static NkString GetAbsolutePath(const char *path)
```

Gets the absolute path equivalent to a relative path.

### GetAbsolutePath

```cpp
static NkString GetAbsolutePath(const NkPath &path)
```

Gets the absolute path equivalent to a relative path (NkPath version).

### GetRelativePath

```cpp
static NkString GetRelativePath(const char *from, const char *to)
```

Computes the relative path of a target from an origin.

### GetRelativePath

```cpp
static NkString GetRelativePath(const NkPath &from, const NkPath &to)
```

Computes the relative path of a target from an origin (NkPath version).

### GetFileSystemType

```cpp
static NkFileSystemType GetFileSystemType(const char *path)
```

Gets the file system type of a volume.

### GetFileSystemType

```cpp
static NkFileSystemType GetFileSystemType(const NkPath &path)
```

Gets the file system type of a volume (NkPath version).

### IsCaseSensitive

```cpp
static bool IsCaseSensitive(const char *path)
```

Checks whether the file system is case sensitive.

### IsCaseSensitive

```cpp
static bool IsCaseSensitive(const NkPath &path)
```

Checks whether the file system is case sensitive (NkPath version).

### IsSymbolicLink

```cpp
static bool IsSymbolicLink(const char *path)
```

Checks whether a path points to a symbolic link.

### IsSymbolicLink

```cpp
static bool IsSymbolicLink(const NkPath &path)
```

Checks whether a path points to a symbolic link (NkPath version).

### GetSymbolicLinkTarget

```cpp
static NkString GetSymbolicLinkTarget(const char *path)
```

Gets the target of a symbolic link.

### GetSymbolicLinkTarget

```cpp
static NkString GetSymbolicLinkTarget(const NkPath &path)
```

Gets the target of a symbolic link (NkPath version).

### CreateSymbolicLink

```cpp
static bool CreateSymbolicLink(const char *link, const char *target)
```

Creates a new symbolic link that points to a target.

### CreateSymbolicLink

```cpp
static bool CreateSymbolicLink(const NkPath &link, const NkPath &target)
```

Creates a new symbolic link that points to a target (NkPath version).
