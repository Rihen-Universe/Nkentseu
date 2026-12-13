# nkentseu::NkPath



`#include "NKFileSystem/NkPath.h"`


## Tutorials

- Your first program with NKFileSystem
- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Method descriptions

### NkPath

```cpp
NkPath()
```

Default constructor: empty path.

### NkPath

```cpp
NkPath(const char *path)
```

Constructor from a C string.

### NkPath

```cpp
NkPath(const NkString &path)
```

Constructor from an NkString.

### NkPath

```cpp
NkPath(const NkPath &other)
```

Copy constructor.

### operator=

```cpp
NkPath &operator=(const NkPath &other)
```

Assignment from another NkPath instance.

### operator=

```cpp
NkPath &operator=(const char *path)
```

Assignment from a C string.

### operator=

```cpp
NkPath &operator=(const NkString &path)
```

Assignment from an NkString.

### Append

```cpp
NkPath &Append(const char *component)
```

Adds a component to the current path.

### Append

```cpp
NkPath &Append(const NkPath &other)
```

Adds another path to the current path.

### Append

```cpp
NkPath &Append(const NkString &other)
```

Adds a string to the current path.

### operator/

```cpp
NkPath operator/(const NkString &component) const
```

Join operator: creates a new combined path.

### operator/

```cpp
NkPath operator/(const char *component) const
```

Join operator: creates a new combined path.

### operator/

```cpp
NkPath operator/(const NkPath &other) const
```

Join operator: creates a new combined path.

### GetDirectory

```cpp
NkString GetDirectory() const
```

Gets the parent directory of the path.

### GetFileName

```cpp
NkString GetFileName() const
```

Gets the file name with its extension.

### GetFileNameWithoutExtension

```cpp
NkString GetFileNameWithoutExtension() const
```

Gets the file name without its extension.

### GetExtension

```cpp
NkString GetExtension() const
```

Gets the extension of the file (with the dot).

### GetRoot

```cpp
NkString GetRoot() const
```

Gets the root of the path (for example "C:/" or "/").

### IsAbsolute

```cpp
bool IsAbsolute() const
```

Checks whether the path is absolute.

### IsRelative

```cpp
bool IsRelative() const
```

Checks whether the path is relative.

### HasExtension

```cpp
bool HasExtension() const
```

Checks whether the path has an extension.

### HasFileName

```cpp
bool HasFileName() const
```

Checks whether the path has a file name.

### ReplaceExtension

```cpp
NkPath &ReplaceExtension(const char *newExt)
```

Replaces the extension of the file.

### ReplaceFileName

```cpp
NkPath &ReplaceFileName(const char *newName)
```

Replaces the file name (keeps the directory and changes the extension if one is included).

### ReplaceExtension

```cpp
NkPath &ReplaceExtension(const NkString &newExt)
```

Replaces the extension of the file (NkString version).

### ReplaceFileName

```cpp
NkPath &ReplaceFileName(const NkString &newName)
```

Replaces the file name (NkString version).

### RemoveFileName

```cpp
NkPath &RemoveFileName()
```

Removes the file name and keeps only the directory.

### GetParent

```cpp
NkPath GetParent() const
```

Gets the parent path without changing the current instance.

### CStr

```cpp
const char *CStr() const
```

Gets the path as a C string.

### ToString

```cpp
NkString ToString() const
```

Converts the path to an NkString.

### ToNative

```cpp
NkString ToNative() const
```

Converts the path to the native format of the platform.

### operator==

```cpp
bool operator==(const NkPath &other) const
```

Equality: compares string by string.

### operator!=

```cpp
bool operator!=(const NkPath &other) const
```

Inequality: the opposite of operator==.

### GetCurrentDirectory

```cpp
static NkPath GetCurrentDirectory()
```

Gets the current working directory of the process.

### GetNkCurrentDirectory

```cpp
static NkPath GetNkCurrentDirectory()
```



### GetExecutableDirectory

```cpp
static NkPath GetExecutableDirectory()
```

Gets the directory that holds the current executable. More robust than GetCurrentDirectory() if the program is started from another folder (shortcut, IDE, CI).

### LocateResource

```cpp
static NkString LocateResource(const char *relative, bool warnIfMissing = true)
```

FINDS A SHIPPED RESOURCE (font, texture, icon, language, shader, interface document...) whatever the launch folder.

### LocateResource

```cpp
static NkString LocateResource(std::initializer_list<const char *> variants, bool warnIfMissing = true)
```

Same, with several VARIANTS of the same path, for example { "Applications/NKCode/data/fonts", "data/fonts" }: the first one is for the repository, the second one is for a package.

### GetTempDirectory

```cpp
static NkPath GetTempDirectory()
```

Gets the temporary directory of the system.

### Combine

```cpp
static NkPath Combine(const char *path1, const char *path2)
```

Combines two paths into one.

### IsValidPath

```cpp
static bool IsValidPath(const char *path)
```

Checks that a path has no forbidden characters.

### Combine

```cpp
static NkPath Combine(const NkString &path1, const NkString &path2)
```

Combines two paths into one (NkString version).

### IsValidPath

```cpp
static bool IsValidPath(const NkString &path)
```

Checks that a path has no forbidden characters (NkString version).
