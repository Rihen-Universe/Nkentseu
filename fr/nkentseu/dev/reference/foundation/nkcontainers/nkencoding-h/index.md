# NkEncoding.h

`#include "NKContainers/String/Encoding/NkEncoding.h"`

## Types

- [nkentseu::encoding::NkEncodingType](../nkentseu-encoding-nkencodingtype/index.md)
- [nkentseu::encoding::NkConversionResult](../nkentseu-encoding-nkconversionresult/index.md)

## Fonctions

### NkDetectBOM

```cpp
NkEncodingType NkDetectBOM(const void *data, usize size)
```

Détecte le type d'encodage en analysant le BOM (Byte Order Mark)

### NkIsValidASCII

```cpp
bool NkIsValidASCII(const char *str, usize length)
```

Vérifie si une chaîne contient uniquement des caractères ASCII valides

### NkIsValidUTF8

```cpp
bool NkIsValidUTF8(const char *str, usize length)
```

Valide la conformité d'une séquence de bytes en UTF-8

### NkIsValidUTF16

```cpp
bool NkIsValidUTF16(const uint16 *str, usize length)
```

Valide la conformité d'une séquence UTF-16

### NkIsValidUTF32

```cpp
bool NkIsValidUTF32(const uint32 *str, usize length)
```

Valide la conformité d'une séquence UTF-32

