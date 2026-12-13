# nkentseu::NkFileWatcher



`#include "NKFileSystem/NkFileWatcher.h"`


## Tutorials

- Your first program with NKFileSystem
- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Method descriptions

### NkFileWatcher

```cpp
NkFileWatcher()
```

Default constructor: sets every member to a neutral value.

### NkFileWatcher

```cpp
NkFileWatcher(const char *path, NkFileWatcherCallback *callback, bool recursive = false)
```

Constructor with a C string path and a callback.

### NkFileWatcher

```cpp
NkFileWatcher(const NkPath &path, NkFileWatcherCallback *callback, bool recursive = false)
```

Constructor with an NkPath object and a callback.

### ~NkFileWatcher

```cpp
~NkFileWatcher()
```

Destructor: stops the watching automatically if it is active.

### NkFileWatcher

```cpp
NkFileWatcher(const NkFileWatcher &) = delete
```

Deleted copy constructor.

### operator=

```cpp
NkFileWatcher &operator=(const NkFileWatcher &) = delete
```

Deleted assignment operator.

### Start

```cpp
bool Start()
```

Starts the asynchronous watching in the background.

### Stop

```cpp
void Stop()
```

Stops the watching and frees the linked resources.

### IsWatching

```cpp
bool IsWatching() const
```

Checks whether the watching is currently active.

### SetPath

```cpp
void SetPath(const char *path)
```

Sets the path to watch (C string version).

### SetPath

```cpp
void SetPath(const NkPath &path)
```

Sets the path to watch (NkPath version).

### SetCallback

```cpp
void SetCallback(NkFileWatcherCallback *callback)
```

Sets the notification callback.

### SetRecursive

```cpp
void SetRecursive(bool recursive)
```

Turns the recursive watching on or off.

### GetPath

```cpp
const NkString &GetPath() const
```

Gives access to the path currently watched.

### IsRecursive

```cpp
bool IsRecursive() const
```

Checks whether the recursive mode is on.
