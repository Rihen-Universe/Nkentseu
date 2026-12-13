# NkUTF8.h

`#include "NKContainers/String/Encoding/NkUTF8.h"`

## Functions

### NkDecodeChar

```cpp
usize NkDecodeChar(const char *str, uint32 &outCodepoint)
```

Decodes a Unicode codepoint from a UTF-8 sequence

### NkEncodeChar

```cpp
usize NkEncodeChar(uint32 codepoint, char *outBuffer)
```

Encodes a Unicode codepoint into a UTF-8 sequence

### NkCharLength

```cpp
usize NkCharLength(char firstByte)
```

Gets the expected length of a UTF-8 sequence from its first byte

### NkCodepointLength

```cpp
usize NkCodepointLength(uint32 codepoint)
```

Computes the number of bytes needed to encode a codepoint in UTF-8

### NkCountChars

```cpp
usize NkCountChars(const char *str, usize byteLength)
```

Counts the number of characters (codepoints) in a UTF-8 sequence

### NkNextChar

```cpp
const char *NkNextChar(const char *str)
```

Moves the pointer forward to the start of the next UTF-8 character

### NkPrevChar

```cpp
const char *NkPrevChar(const char *str, const char *start)
```

Moves the pointer back to the start of the previous UTF-8 character

### NkIsContinuationByte

```cpp
bool NkIsContinuationByte(char byte)
```

Checks whether a byte is a UTF-8 continuation byte (10xxxxxx)

### NkIsValid

```cpp
bool NkIsValid(const char *str, usize length)
```

Validates the integrity of a byte sequence in UTF-8

### NkIsValidCodepoint

```cpp
bool NkIsValidCodepoint(uint32 codepoint)
```

Checks whether a codepoint is valid in the Unicode space

### NkToUTF16

```cpp
NkConversionResult NkToUTF16(const char *src, usize srcLen, uint16 *dst, usize dstLen, usize &bytesRead, usize &charsWritten)
```

Converts a UTF-8 sequence to UTF-16

### NkToUTF32

```cpp
NkConversionResult NkToUTF32(const char *src, usize srcLen, uint32 *dst, usize dstLen, usize &bytesRead, usize &charsWritten)
```

Converts a UTF-8 sequence to UTF-32

### NkFromUTF16

```cpp
NkConversionResult NkFromUTF16(const uint16 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Converts a UTF-16 sequence to UTF-8

### NkFromUTF32

```cpp
NkConversionResult NkFromUTF32(const uint32 *src, usize srcLen, char *dst, usize dstLen, usize &charsRead, usize &bytesWritten)
```

Converts a UTF-32 sequence to UTF-8

