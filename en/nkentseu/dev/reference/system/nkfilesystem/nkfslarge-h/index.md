# NkFsLarge.h

`#include "NKFileSystem/NkFsLarge.h"`

## Types

- [nkentseu::NkFsLarge](../nkentseu-nkfslarge/index.md)

## Functions

### NkFsMutationAnsi

```cpp
inline bool NkFsMutationAnsi()
```

The counter-proof (NK_FS_MUTATION=ansi), read once.

### NkFsVersUtf8

```cpp
inline bool NkFsVersUtf8(const wchar_t *w, char *out, int cap) noexcept
```

UTF-16 to UTF-8 (a name returned by a wide API). False if there is not enough room.

### NkFsPointOuPoints

```cpp
inline bool NkFsPointOuPoints(const wchar_t *n) noexcept
```

"." or ".." (in UTF-16).

