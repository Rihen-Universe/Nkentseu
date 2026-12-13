# NkASCII.h

`#include "NKContainers/String/Encoding/NkASCII.h"`

## Functions

### NkIsASCII

```cpp
bool NkIsASCII(char ch) noexcept
```

Checks whether a character belongs to the ASCII set (0-127)

### NkIsValid

```cpp
bool NkIsValid(const char *str, usize length) noexcept
```

Validates that a whole string contains only ASCII characters

### NkIsControl

```cpp
bool NkIsControl(char ch) noexcept
```

Tells whether a character is an ASCII control character

### NkIsPrintable

```cpp
bool NkIsPrintable(char ch) noexcept
```

Checks whether a character is printable in ASCII

### NkIsWhitespace

```cpp
bool NkIsWhitespace(char ch) noexcept
```

Identifies the ASCII whitespace characters

### NkIsDigit

```cpp
bool NkIsDigit(char ch) noexcept
```

Checks whether a character is a decimal digit (0-9)

### NkIsAlpha

```cpp
bool NkIsAlpha(char ch) noexcept
```

Checks whether a character is an alphabetic letter (A-Z, a-z)

### NkIsAlphaNumeric

```cpp
bool NkIsAlphaNumeric(char ch) noexcept
```

Checks whether a character is alphanumeric (letter or digit)

### NkIsUpper

```cpp
bool NkIsUpper(char ch) noexcept
```

Checks whether a character is an uppercase letter (A-Z)

### NkIsLower

```cpp
bool NkIsLower(char ch) noexcept
```

Checks whether a character is a lowercase letter (a-z)

### NkIsHexDigit

```cpp
bool NkIsHexDigit(char ch) noexcept
```

Checks whether a character is a hexadecimal digit (0-9, A-F, a-f)

### NkIsPunctuation

```cpp
bool NkIsPunctuation(char ch) noexcept
```

Checks whether a character is an ASCII punctuation mark

### NkToUpper

```cpp
char NkToUpper(char ch) noexcept
```

Converts a character to uppercase if possible

### NkToLower

```cpp
char NkToLower(char ch) noexcept
```

Converts a character to lowercase if possible

### NkToDigit

```cpp
int32 NkToDigit(char ch) noexcept
```

Converts a digit character to its numeric value

### NkToHexDigit

```cpp
int32 NkToHexDigit(char ch) noexcept
```

Converts a hexadecimal character to its numeric value

### NkFromDigit

```cpp
char NkFromDigit(int32 digit) noexcept
```

Converts a numeric value to a digit character

### NkFromHexDigit

```cpp
char NkFromHexDigit(int32 digit, bool uppercase = true) noexcept
```

Converts a hexadecimal value to the matching character

### NkCompareIgnoreCase

```cpp
int32 NkCompareIgnoreCase(const char *lhs, const char *rhs, usize length) noexcept
```

Compares two ASCII strings ignoring the case

### NkEqualsIgnoreCase

```cpp
bool NkEqualsIgnoreCase(const char *lhs, const char *rhs, usize length) noexcept
```

Tests the equality of two ASCII strings ignoring the case

### NkToUpperInPlace

```cpp
void NkToUpperInPlace(char *str, usize length) noexcept
```

Converts a string to uppercase in place

### NkToLowerInPlace

```cpp
void NkToLowerInPlace(char *str, usize length) noexcept
```

Converts a string to lowercase in place

