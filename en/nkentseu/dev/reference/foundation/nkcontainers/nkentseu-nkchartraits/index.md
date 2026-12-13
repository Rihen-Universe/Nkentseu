# nkentseu::NkCharTraits

Generic traits for character operations

`#include "NKContainers/String/NkBasicString.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### CharType

```cpp
using CharType = CharT
```

Alias of the managed character type

### Null

```cpp
static constexpr CharT Null()
```

Returns the terminating null character for this type

### Length

```cpp
static inline usize Length(const CharT *str)
```

Computes the length of a null-terminated C-string

### Compare

```cpp
static inline int32 Compare(const CharT *s1, const CharT *s2, usize count)
```

Compares two character sequences over count elements

### Copy

```cpp
static inline CharT *Copy(CharT *dest, const CharT *src, usize count)
```

Copies count characters from src to dest

### Move

```cpp
static inline CharT *Move(CharT *dest, const CharT *src, usize count)
```

Moves count characters from src to dest (handles overlaps)

### Fill

```cpp
static inline CharT *Fill(CharT *dest, CharT ch, usize count)
```

Fills count positions with the character ch

### Find

```cpp
static inline const CharT *Find(const CharT *str, usize count, CharT ch)
```

Looks for the first occurrence of ch in str
