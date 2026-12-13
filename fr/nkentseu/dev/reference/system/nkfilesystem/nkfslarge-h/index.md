# NkFsLarge.h

`#include "NKFileSystem/NkFsLarge.h"`

## Types

- [nkentseu::NkFsLarge](../nkentseu-nkfslarge/index.md)

## Fonctions

### NkFsMutationAnsi

```cpp
inline bool NkFsMutationAnsi()
```

La contre-epreuve (NK_FS_MUTATION=ansi), lue une fois.

### NkFsVersUtf8

```cpp
inline bool NkFsVersUtf8(const wchar_t *w, char *out, int cap) noexcept
```

UTF-16 vers UTF-8 (un nom rendu par une API large). Faux si la place manque.

### NkFsPointOuPoints

```cpp
inline bool NkFsPointOuPoints(const wchar_t *n) noexcept
```

« . » ou « .. » (en UTF-16).

