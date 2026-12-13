# nkentseu::NkFileWatcherCallback



`#include "NKFileSystem/NkFileWatcher.h"`

## Hierarchy

- Base classes : none
- Derived classes : nkentseu::NkSimpleFileWatcher

## Members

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
