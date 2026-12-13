# nkentseu::NkSimpleFileWatcher



`#include "NKFileSystem/NkFileWatcher.h"`

- Inherits : NkFileWatcherCallback

## Tutorials

- NKFileSystem: paths, files and directories

## Property descriptions

### OnChanged

```cpp
CallbackFunc OnChanged
```

Pointer to the user callback function.

## Method descriptions

### NkSimpleFileWatcher

```cpp
NkSimpleFileWatcher(const char *path, bool recursive = false)
```

Constructor with a path and the recursive option.

### OnFileChanged

```cpp
void OnFileChanged(const NkFileChangeEvent &event) override
```

Implementation of the internal callback that forwards to OnChanged.

### Start

```cpp
bool Start()
```

Starts the watching (delegates to mWatcher.Start()).

### Stop

```cpp
void Stop()
```

Stops the watching (delegates to mWatcher.Stop()).

### IsWatching

```cpp
bool IsWatching() const
```

Checks the watching state (delegates to mWatcher.IsWatching()).

## Member type descriptions

### CallbackFunc

```cpp
using CallbackFunc = void (*)(const NkFileChangeEvent &)
```

Type of a callback function compatible with C style.
