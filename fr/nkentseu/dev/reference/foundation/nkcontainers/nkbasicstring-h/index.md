# NkBasicString.h

`#include "NKContainers/String/NkBasicString.h"`

## Types

- [nkentseu::NkCharTraits](../nkentseu-nkchartraits/index.md)
- [nkentseu::NkBasicString](../nkentseu-nkbasicstring/index.md)

## Fonctions

### NkToUTF16

```cpp
NkString16 NkToUTF16(const NkString8 &utf8Str)
```

Convertit une chaîne UTF-8 vers UTF-16

### NkToUTF32

```cpp
NkString32 NkToUTF32(const NkString8 &utf8Str)
```

Convertit une chaîne UTF-8 vers UTF-32

### NkToUTF8

```cpp
NkString8 NkToUTF8(const NkString16 &utf16Str)
```

Convertit une chaîne UTF-16 vers UTF-8

### NkToUTF8

```cpp
NkString8 NkToUTF8(const NkString32 &utf32Str)
```

Convertit une chaîne UTF-32 vers UTF-8

### NkToWide

```cpp
NkWString NkToWide(const NkString8 &str)
```

Convertit une chaîne UTF-8 vers wide string natif

### NkFromWide

```cpp
NkString8 NkFromWide(const NkWString &wstr)
```

Convertit une wide string natif vers UTF-8

## Alias

### NkString8

```cpp
using NkString8 = NkBasicString<Char>
```

Alias pour NkBasicString<char> : encodage UTF-8 recommandé

### NkString16

```cpp
using NkString16 = NkBasicString<char16>
```

Alias pour NkBasicString<char16_t> : encodage UTF-16

### NkString32

```cpp
using NkString32 = NkBasicString<char32>
```

Alias pour NkBasicString<char32_t> : encodage UTF-32

### NkWString

```cpp
using NkWString = NkBasicString<wchar>
```

Alias pour NkBasicString<wchar_t> : encodage wide natif

