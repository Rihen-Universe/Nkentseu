# NkUTF32.h

`#include "NKContainers/String/Encoding/NkUTF32.h"`

## Fonctions

### NkIsValidCodepoint

```cpp
bool NkIsValidCodepoint(uint32 codepoint)
```

Vérifie si un codepoint est valide dans l'espace Unicode

### NkCharLength

```cpp
usize NkCharLength(uint32)
```

Retourne la longueur fixe d'un caractère UTF-32

### NkCountChars

```cpp
usize NkCountChars(const uint32 *, usize length)
```

Compte les caractères dans une séquence UTF-32

### NkNextChar

```cpp
const uint32 *NkNextChar(const uint32 *str)
```

Avance au prochain caractère UTF-32

### NkPrevChar

```cpp
const uint32 *NkPrevChar(const uint32 *str, const uint32 *)
```

Recule au caractère UTF-32 précédent

### NkIsValid

```cpp
bool NkIsValid(const uint32 *str, usize length)
```

Valide qu'une séquence UTF-32 ne contient que des codepoints valides

### NkToUTF8

```cpp
NkConversionResult NkToUTF8(const uint32 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Convertit une séquence UTF-32 vers UTF-8

### NkToUTF16

```cpp
NkConversionResult NkToUTF16(const uint32 *src, usize srcLen, uint16 *dst, usize dstLen, usize &charsRead, usize &unitsWritten)
```

Convertit une séquence UTF-32 vers UTF-16

## Variables

### NK_MAX_UNICODE

```cpp
constexpr uint32 NK_MAX_UNICODE = 0x10FFFF
```

Valeur maximale valide pour un codepoint Unicode (U+10FFFF)

