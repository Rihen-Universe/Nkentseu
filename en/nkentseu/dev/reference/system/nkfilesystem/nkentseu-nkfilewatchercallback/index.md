# nkentseu::NkFileWatcherCallback



`#include "NKFileSystem/NkFileWatcher.h"`

- Inherited by : nkentseu::NkSimpleFileWatcher

## Tutorials

- Your first program with NKFileSystem
- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Method descriptions

### ~NkFileWatcherCallback

```cpp
virtual ~NkFileWatcherCallback()
```

Default virtual destructor, so that derived classes are destroyed correctly.

### OnFileChanged

```cpp
virtual void OnFileChanged(const NkFileChangeEvent &event) = 0
```

Callback called when a change is detected.
