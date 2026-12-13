# NkEncoding.h

`#include "NKContainers/String/Encoding/NkEncoding.h"`

## Types

- [nkentseu::encoding::NkEncodingType](../nkentseu-encoding-nkencodingtype/index.md)
- [nkentseu::encoding::NkConversionResult](../nkentseu-encoding-nkconversionresult/index.md)

## Functions

### NkDetectBOM

```cpp
NkEncodingType NkDetectBOM(const void *data, usize size)
```

Detects the encoding type by analyzing the BOM (Byte Order Mark)

### NkIsValidASCII

```cpp
bool NkIsValidASCII(const char *str, usize length)
```

Checks whether a string contains only valid ASCII characters

### NkIsValidUTF8

```cpp
bool NkIsValidUTF8(const char *str, usize length)
```

Validates that a byte sequence is valid UTF-8

### NkIsValidUTF16

```cpp
bool NkIsValidUTF16(const uint16 *str, usize length)
```

Validates that a sequence is valid UTF-16

### NkIsValidUTF32

```cpp
bool NkIsValidUTF32(const uint32 *str, usize length)
```

Validates that a sequence is valid UTF-32

