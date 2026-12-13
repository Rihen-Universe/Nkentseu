# NkUTF32.h

`#include "NKContainers/String/Encoding/NkUTF32.h"`

## Functions

### NkIsValidCodepoint

```cpp
bool NkIsValidCodepoint(uint32 codepoint)
```

Checks whether a codepoint is valid in the Unicode space

### NkCharLength

```cpp
usize NkCharLength(uint32)
```

Returns the fixed length of a UTF-32 character

### NkCountChars

```cpp
usize NkCountChars(const uint32 *, usize length)
```

Counts the characters in a UTF-32 sequence

### NkNextChar

```cpp
const uint32 *NkNextChar(const uint32 *str)
```

Moves forward to the next UTF-32 character

### NkPrevChar

```cpp
const uint32 *NkPrevChar(const uint32 *str, const uint32 *)
```

Moves back to the previous UTF-32 character

### NkIsValid

```cpp
bool NkIsValid(const uint32 *str, usize length)
```

Validates that a UTF-32 sequence contains only valid codepoints

### NkToUTF8

```cpp
NkConversionResult NkToUTF8(const uint32 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Converts a UTF-32 sequence to UTF-8

### NkToUTF16

```cpp
NkConversionResult NkToUTF16(const uint32 *src, usize srcLen, uint16 *dst, usize dstLen, usize &charsRead, usize &unitsWritten)
```

Converts a UTF-32 sequence to UTF-16

## Variables

### NK_MAX_UNICODE

```cpp
constexpr uint32 NK_MAX_UNICODE = 0x10FFFF
```

Maximum valid value for a Unicode codepoint (U+10FFFF)

