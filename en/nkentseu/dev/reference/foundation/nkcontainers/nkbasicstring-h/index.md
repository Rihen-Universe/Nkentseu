# NkBasicString.h

`#include "NKContainers/String/NkBasicString.h"`

## Types

- [nkentseu::NkCharTraits](../nkentseu-nkchartraits/index.md)
- [nkentseu::NkBasicString](../nkentseu-nkbasicstring/index.md)

## Functions

### NkToUTF16

```cpp
NkString16 NkToUTF16(const NkString8 &utf8Str)
```

Converts a UTF-8 string to UTF-16

### NkToUTF32

```cpp
NkString32 NkToUTF32(const NkString8 &utf8Str)
```

Converts a UTF-8 string to UTF-32

### NkToUTF8

```cpp
NkString8 NkToUTF8(const NkString16 &utf16Str)
```

Converts a UTF-16 string to UTF-8

### NkToUTF8

```cpp
NkString8 NkToUTF8(const NkString32 &utf32Str)
```

Converts a UTF-32 string to UTF-8

### NkToWide

```cpp
NkWString NkToWide(const NkString8 &str)
```

Converts a UTF-8 string to a native wide string

### NkFromWide

```cpp
NkString8 NkFromWide(const NkWString &wstr)
```

Converts a native wide string to UTF-8

## Aliases

### NkString8

```cpp
using NkString8 = NkBasicString<Char>
```

Alias for NkBasicString<char>: UTF-8 encoding recommended

### NkString16

```cpp
using NkString16 = NkBasicString<char16>
```

Alias for NkBasicString<char16_t>: UTF-16 encoding

### NkString32

```cpp
using NkString32 = NkBasicString<char32>
```

Alias for NkBasicString<char32_t>: UTF-32 encoding

### NkWString

```cpp
using NkWString = NkBasicString<wchar>
```

Alias for NkBasicString<wchar_t>: native wide encoding

