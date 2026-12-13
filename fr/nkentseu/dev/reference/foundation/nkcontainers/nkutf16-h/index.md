# NkUTF16.h

`#include "NKContainers/String/Encoding/NkUTF16.h"`

## Fonctions

### NkIsHighSurrogate

```cpp
bool NkIsHighSurrogate(uint16 ch)
```

Vérifie si une unité UTF-16 est un high surrogate

### NkIsLowSurrogate

```cpp
bool NkIsLowSurrogate(uint16 ch)
```

Vérifie si une unité UTF-16 est un low surrogate

### NkIsSurrogate

```cpp
bool NkIsSurrogate(uint16 ch)
```

Vérifie si une unité UTF-16 est un surrogate (high ou low)

### NkDecodeChar

```cpp
usize NkDecodeChar(const uint16 *str, uint32 &outCodepoint)
```

Décode un codepoint Unicode depuis une ou deux unités UTF-16

### NkEncodeChar

```cpp
usize NkEncodeChar(uint32 codepoint, uint16 *outBuffer)
```

Encode un codepoint Unicode en une ou deux unités UTF-16

### NkCharLength

```cpp
usize NkCharLength(uint16 firstUnit)
```

Détermine la longueur d'un caractère UTF-16 depuis sa première unité

### NkCodepointLength

```cpp
usize NkCodepointLength(uint32 codepoint)
```

Calcule le nombre d'unités UTF-16 nécessaires pour un codepoint

### NkCountChars

```cpp
usize NkCountChars(const uint16 *str, usize unitLength)
```

Compte le nombre de caractères (codepoints) dans une séquence UTF-16

### NkNextChar

```cpp
const uint16 *NkNextChar(const uint16 *str)
```

Avance au début du prochain caractère UTF-16

### NkPrevChar

```cpp
const uint16 *NkPrevChar(const uint16 *str, const uint16 *start)
```

Recule au début du caractère UTF-16 précédent

### NkIsValid

```cpp
bool NkIsValid(const uint16 *str, usize length)
```

Valide l'intégrité d'une séquence d'unités UTF-16

### NkToUTF8

```cpp
NkConversionResult NkToUTF8(const uint16 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Convertit une séquence UTF-16 vers UTF-8

### NkToUTF32

```cpp
NkConversionResult NkToUTF32(const uint16 *src, usize srcLen, uint32 *dst, usize dstLen, usize &charsRead, usize &unitsWritten)
```

Convertit une séquence UTF-16 vers UTF-32

## Variables

### NK_HIGH_SURROGATE_START

```cpp
constexpr uint16 NK_HIGH_SURROGATE_START = 0xD800
```

Début de la plage des high surrogates (U+D800)

### NK_HIGH_SURROGATE_END

```cpp
constexpr uint16 NK_HIGH_SURROGATE_END = 0xDBFF
```

Fin de la plage des high surrogates (U+DBFF)

### NK_LOW_SURROGATE_START

```cpp
constexpr uint16 NK_LOW_SURROGATE_START = 0xDC00
```

Début de la plage des low surrogates (U+DC00)

### NK_LOW_SURROGATE_END

```cpp
constexpr uint16 NK_LOW_SURROGATE_END = 0xDFFF
```

Fin de la plage des low surrogates (U+DFFF)

