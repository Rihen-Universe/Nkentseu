# NkUTF8.h

`#include "NKContainers/String/Encoding/NkUTF8.h"`

## Fonctions

### NkDecodeChar

```cpp
usize NkDecodeChar(const char *str, uint32 &outCodepoint)
```

Décode un codepoint Unicode à partir d'une séquence UTF-8

### NkEncodeChar

```cpp
usize NkEncodeChar(uint32 codepoint, char *outBuffer)
```

Encode un codepoint Unicode en séquence UTF-8

### NkCharLength

```cpp
usize NkCharLength(char firstByte)
```

Détermine la longueur attendue d'une séquence UTF-8 depuis son premier byte

### NkCodepointLength

```cpp
usize NkCodepointLength(uint32 codepoint)
```

Calcule le nombre de bytes nécessaires pour encoder un codepoint en UTF-8

### NkCountChars

```cpp
usize NkCountChars(const char *str, usize byteLength)
```

Compte le nombre de caractères (codepoints) dans une séquence UTF-8

### NkNextChar

```cpp
const char *NkNextChar(const char *str)
```

Avance le pointeur au début du prochain caractère UTF-8

### NkPrevChar

```cpp
const char *NkPrevChar(const char *str, const char *start)
```

Recule le pointeur au début du caractère UTF-8 précédent

### NkIsContinuationByte

```cpp
bool NkIsContinuationByte(char byte)
```

Vérifie si un byte est un byte de continuation UTF-8 (10xxxxxx)

### NkIsValid

```cpp
bool NkIsValid(const char *str, usize length)
```

Valide l'intégrité d'une séquence de bytes en UTF-8

### NkIsValidCodepoint

```cpp
bool NkIsValidCodepoint(uint32 codepoint)
```

Vérifie si un codepoint est valide dans l'espace Unicode

### NkToUTF16

```cpp
NkConversionResult NkToUTF16(const char *src, usize srcLen, uint16 *dst, usize dstLen, usize &bytesRead, usize &charsWritten)
```

Convertit une séquence UTF-8 vers UTF-16

### NkToUTF32

```cpp
NkConversionResult NkToUTF32(const char *src, usize srcLen, uint32 *dst, usize dstLen, usize &bytesRead, usize &charsWritten)
```

Convertit une séquence UTF-8 vers UTF-32

### NkFromUTF16

```cpp
NkConversionResult NkFromUTF16(const uint16 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Convertit une séquence UTF-16 vers UTF-8

### NkFromUTF32

```cpp
NkConversionResult NkFromUTF32(const uint32 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Convertit une séquence UTF-32 vers UTF-8

