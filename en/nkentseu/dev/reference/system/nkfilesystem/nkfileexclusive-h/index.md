# NkFileExclusive.h

`#include "NKFileSystem/NkFileExclusive.h"`

## Types

- [nkentseu::NkCreateExclusiveResult](../nkentseu-nkcreateexclusiveresult/index.md)

## Functions

### NkFileCreateExclusive

```cpp
NkCreateExclusiveResult NkFileCreateExclusive(const char *path, const void *data, usize size)
```

Creates `path` ONLY if this name is free, then writes `size` bytes into it as they are (no line ending conversion). Atomic between processes on the same machine: if several calls happen at once on the same name, only one returns NK_CREATED.

### NkFileExclusiveMutation

```cpp
bool NkFileExclusiveMutation()
```

True if the test counter-proof is active (NK_FS_MUTATION=exclusif-non-atomique), read once.

