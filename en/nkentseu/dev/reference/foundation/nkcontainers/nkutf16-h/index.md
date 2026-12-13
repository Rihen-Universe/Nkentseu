# NkUTF16.h

`#include "NKContainers/String/Encoding/NkUTF16.h"`

## Functions

### NkIsHighSurrogate

```cpp
bool NkIsHighSurrogate(uint16 ch)
```

Checks whether a UTF-16 unit is a high surrogate

### NkIsLowSurrogate

```cpp
bool NkIsLowSurrogate(uint16 ch)
```

Checks whether a UTF-16 unit is a low surrogate

### NkIsSurrogate

```cpp
bool NkIsSurrogate(uint16 ch)
```

Checks whether a UTF-16 unit is a surrogate (high or low)

### NkDecodeChar

```cpp
usize NkDecodeChar(const uint16 *str, uint32 &outCodepoint)
```

Decodes a Unicode codepoint from one or two UTF-16 units

### NkEncodeChar

```cpp
usize NkEncodeChar(uint32 codepoint, uint16 *outBuffer)
```

Encodes a Unicode codepoint into one or two UTF-16 units

### NkCharLength

```cpp
usize NkCharLength(uint16 firstUnit)
```

Gets the length of a UTF-16 character from its first unit

### NkCodepointLength

```cpp
usize NkCodepointLength(uint32 codepoint)
```

Computes the number of UTF-16 units needed for a codepoint

### NkCountChars

```cpp
usize NkCountChars(const uint16 *str, usize unitLength)
```

Counts the number of characters (codepoints) in a UTF-16 sequence

### NkNextChar

```cpp
const uint16 *NkNextChar(const uint16 *str)
```

Moves forward to the start of the next UTF-16 character

### NkPrevChar

```cpp
const uint16 *NkPrevChar(const uint16 *str, const uint16 *start)
```

Moves back to the start of the previous UTF-16 character

### NkIsValid

```cpp
bool NkIsValid(const uint16 *str, usize length)
```

Validates the integrity of a sequence of UTF-16 units

### NkToUTF8

```cpp
NkConversionResult NkToUTF8(const uint16 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Converts a UTF-16 sequence to UTF-8

### NkToUTF32

```cpp
NkConversionResult NkToUTF32(const uint16 *src, usize srcLen, uint32 *dst, usize dstLen, usize &charsRead, usize &unitsWritten)
```

Converts a UTF-16 sequence to UTF-32

## Variables

### NK_HIGH_SURROGATE_START

```cpp
constexpr uint16 NK_HIGH_SURROGATE_START = 0xD800
```

Start of the range of high surrogates (U+D800)

### NK_HIGH_SURROGATE_END

```cpp
constexpr uint16 NK_HIGH_SURROGATE_END = 0xDBFF
```

End of the range of high surrogates (U+DBFF)

### NK_LOW_SURROGATE_START

```cpp
constexpr uint16 NK_LOW_SURROGATE_START = 0xDC00
```

Start of the range of low surrogates (U+DC00)

### NK_LOW_SURROGATE_END

```cpp
constexpr uint16 NK_LOW_SURROGATE_END = 0xDFFF
```

End of the range of low surrogates (U+DFFF)

