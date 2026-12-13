# nkentseu::NkCharTraits

Traits génériques pour opérations sur caractères

`#include "NKContainers/String/NkBasicString.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### CharType

```cpp
using CharType = CharT
```

Alias du type de caractère géré

### Null

```cpp
static constexpr CharT Null()
```

Retourne le caractère nul terminal pour ce type

### Length

```cpp
static inline usize Length(const CharT *str)
```

Calcule la longueur d'une C-string terminée par nul

### Compare

```cpp
static inline int32 Compare(const CharT *s1, const CharT *s2, usize count)
```

Compare deux séquences de caractères sur count éléments

### Copy

```cpp
static inline CharT *Copy(CharT *dest, const CharT *src, usize count)
```

Copie count caractères de src vers dest

### Move

```cpp
static inline CharT *Move(CharT *dest, const CharT *src, usize count)
```

Déplace count caractères de src vers dest (gère chevauchements)

### Fill

```cpp
static inline CharT *Fill(CharT *dest, CharT ch, usize count)
```

Remplit count positions avec le caractère ch

### Find

```cpp
static inline const CharT *Find(const CharT *str, usize count, CharT ch)
```

Recherche la première occurrence de ch dans str
