# nkentseu::NkStringView

Non-owning read-only string view

`#include "NKContainers/String/NkStringView.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView() noexcept
```

Default constructor: empty and null view

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(const char *str) noexcept
```

Constructor from a null-terminated C string

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(const char *str, SizeType length) noexcept
```

Constructor from a pointer + an explicit length

### NkStringView

```cpp
NkStringView(const NkString &str) noexcept
```

Constructor from a NkString instance

### NkStringView

```cpp
template <SizeType N> NKENTSEU_CONSTEXPR NkStringView(const char (&str)[N]) noexcept
```

Constructor from a static character array

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(const NkStringView &) noexcept = default
```

Default copy constructor

### NkStringView

```cpp
NKENTSEU_CONSTEXPR NkStringView(NkStringView &&) noexcept = default
```

Default move constructor

### ~NkStringView

```cpp
~NkStringView() = default
```

Default destructor

### operator=

```cpp
NkStringView &operator=(const NkStringView &) noexcept = default
```

Copy assignment operator

### operator=

```cpp
NkStringView &operator=(NkStringView &&) noexcept = default
```

Move assignment operator

### operator=

```cpp
NkStringView &operator=(const char *str) noexcept
```

Assignment from a C-style string

### operator[]

```cpp
char operator[](SizeType index) const noexcept
```

Indexed access without bounds checking (release)

### At

```cpp
char At(SizeType index) const
```

Indexed access with bounds checking

### Front

```cpp
char Front() const noexcept
```

Access to the first character of the view

### Back

```cpp
char Back() const noexcept
```

Access to the last character of the view

### Data

```cpp
const char *Data() const noexcept
```

Direct access to the raw data pointer

### CStr

```cpp
NKENTSEU_CONSTEXPR const char *CStr() const noexcept
```

C-string compatible access (with a warning)

### DataMutable

```cpp
NKENTSEU_CONSTEXPR char *DataMutable() noexcept
```

Mutable access to the data (bypasses const)

### Length

```cpp
NKENTSEU_CONSTEXPR SizeType Length() const noexcept
```

Returns the number of characters in the view

### Size

```cpp
NKENTSEU_CONSTEXPR SizeType Size() const noexcept
```

Alias for Length() (STL convention)

### Count

```cpp
NKENTSEU_CONSTEXPR usize Count() const noexcept
```

Alias for Length() with an explicit usize cast

### Empty

```cpp
NKENTSEU_CONSTEXPR bool Empty() const noexcept
```

Tests whether the view contains no character

### IsNull

```cpp
NKENTSEU_CONSTEXPR bool IsNull() const noexcept
```

Tests whether the internal pointer is nullptr

### IsNullOrEmpty

```cpp
NKENTSEU_CONSTEXPR bool IsNullOrEmpty() const noexcept
```

Tests whether the view is nullptr OR empty

### Capacity

```cpp
NKENTSEU_CONSTEXPR SizeType Capacity() const noexcept
```

Returns the theoretical capacity (same as Length for a view)

### MaxSize

```cpp
NKENTSEU_CONSTEXPR SizeType MaxSize() const noexcept
```

Returns the theoretical maximum size

### Clear

```cpp
void Clear() noexcept
```

Resets the view to the empty/null state

### Reset

```cpp
void Reset() noexcept
```

Alias for Clear() (reset semantics)

### RemovePrefix

```cpp
void RemovePrefix(SizeType n) noexcept
```

Shrinks the view by removing N characters at the start

### RemoveSuffix

```cpp
void RemoveSuffix(SizeType n) noexcept
```

Shrinks the view by removing N characters at the end

### ShrinkToFit

```cpp
NKENTSEU_CONSTEXPR void ShrinkToFit() noexcept
```

No-op for container API compatibility

### SubStr

```cpp
NkStringView SubStr(SizeType pos = 0, SizeType count = npos) const
```

Extracts a sub-view from a position

### Slice

```cpp
NkStringView Slice(SizeType start, SizeType end) const
```

Extracts a sub-view by bounds [start, end)

### Left

```cpp
NkStringView Left(SizeType count) const noexcept
```

Returns the first N characters

### Right

```cpp
NkStringView Right(SizeType count) const noexcept
```

Returns the last N characters

### Mid

```cpp
NkStringView Mid(SizeType pos, SizeType count = npos) const
```

Alias for SubStr() (Qt-style convention)

### Trimmed

```cpp
NkStringView Trimmed() const noexcept
```

Returns a view with the whitespace removed at both ends

### TrimmedLeft

```cpp
NkStringView TrimmedLeft() const noexcept
```

Returns a view with the whitespace removed on the left only

### TrimmedRight

```cpp
NkStringView TrimmedRight() const noexcept
```

Returns a view with the whitespace removed on the right only

### TrimmedChars

```cpp
NkStringView TrimmedChars(const char *chars) const noexcept
```

Trims the specified characters at both ends

### TrimmedLeftChars

```cpp
NkStringView TrimmedLeftChars(const char *chars) const noexcept
```

Trims the specified characters on the left only

### TrimmedRightChars

```cpp
NkStringView TrimmedRightChars(const char *chars) const noexcept
```

Trims the specified characters on the right only

### Swap

```cpp
void Swap(NkStringView &other) noexcept
```

Swaps the content of two views in O(1)

### Compare

```cpp
int Compare(NkStringView other) const noexcept
```

Compares lexicographically with another view

### CompareIgnoreCase

```cpp
int CompareIgnoreCase(NkStringView other) const noexcept
```

Compares ignoring the ASCII case

### CompareNatural

```cpp
int CompareNatural(NkStringView other) const noexcept
```

Compares with a "natural" sort (numbers compared numerically)

### Equals

```cpp
bool Equals(NkStringView other) const noexcept
```

Tests the binary equality with another view

### EqualsIgnoreCase

```cpp
bool EqualsIgnoreCase(NkStringView other) const noexcept
```

Tests the equality ignoring the ASCII case

### EqualsNatural

```cpp
bool EqualsNatural(NkStringView other) const noexcept
```

Tests the equality with a natural comparison

### StartsWith

```cpp
bool StartsWith(NkStringView prefix) const noexcept
```

Checks whether the view starts with a given prefix

### StartsWith

```cpp
bool StartsWith(char c) const noexcept
```

Checks whether the view starts with a given character

### StartsWithIgnoreCase

```cpp
bool StartsWithIgnoreCase(NkStringView prefix) const noexcept
```

Checks the prefix ignoring the case

### EndsWith

```cpp
bool EndsWith(NkStringView suffix) const noexcept
```

Checks whether the view ends with a given suffix

### EndsWith

```cpp
bool EndsWith(char c) const noexcept
```

Checks whether the view ends with a given character

### EndsWithIgnoreCase

```cpp
bool EndsWithIgnoreCase(NkStringView suffix) const noexcept
```

Checks the suffix ignoring the case

### Contains

```cpp
bool Contains(NkStringView str) const noexcept
```

Checks whether the view contains a given substring

### Contains

```cpp
bool Contains(char c) const noexcept
```

Checks whether the view contains a given character

### ContainsIgnoreCase

```cpp
bool ContainsIgnoreCase(NkStringView str) const noexcept
```

Checks the presence of a substring (case-insensitive)

### ContainsAny

```cpp
bool ContainsAny(const char *chars) const noexcept
```

Checks whether the view contains at least one of the given characters

### ContainsAll

```cpp
bool ContainsAll(const char *chars) const noexcept
```

Checks whether the view contains ALL the given characters

### ContainsNone

```cpp
bool ContainsNone(const char *chars) const noexcept
```

Checks whether the view contains NONE of the given characters

### Find

```cpp
SizeType Find(NkStringView str, SizeType pos = 0) const noexcept
```

Looks for the first occurrence of a substring

### Find

```cpp
SizeType Find(char c, SizeType pos = 0) const noexcept
```

Looks for the first occurrence of a character

### FindIgnoreCase

```cpp
SizeType FindIgnoreCase(NkStringView str, SizeType pos = 0) const noexcept
```

Case-insensitive search of a substring

### RFind

```cpp
SizeType RFind(NkStringView str, SizeType pos = npos) const noexcept
```

Looks for the last occurrence of a substring

### RFind

```cpp
SizeType RFind(char c, SizeType pos = npos) const noexcept
```

Looks for the last occurrence of a character

### RFindIgnoreCase

```cpp
SizeType RFindIgnoreCase(NkStringView str, SizeType pos = npos) const noexcept
```

Case-insensitive backward search of a substring

### FindFirstOf

```cpp
SizeType FindFirstOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Finds the first character that belongs to a set

### FindFirstOf

```cpp
SizeType FindFirstOf(const char *chars, SizeType pos = 0) const noexcept
```

Finds the first character that belongs to a set (C-string)

### FindFirstOf

```cpp
SizeType FindFirstOf(char c, SizeType pos = 0) const noexcept
```

Alias for Find(char, pos) through the FindFirstOf interface

### FindLastOf

```cpp
SizeType FindLastOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Finds the last character that belongs to a set

### FindLastOf

```cpp
SizeType FindLastOf(const char *chars, SizeType pos = npos) const noexcept
```

Finds the last character that belongs to a set (C-string)

### FindLastOf

```cpp
SizeType FindLastOf(char c, SizeType pos = npos) const noexcept
```

Alias for RFind(char, pos) through the FindLastOf interface

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Finds the first character that does NOT belong to a set

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(const char *chars, SizeType pos = 0) const noexcept
```

Finds the first character that does NOT belong to a set (C-string)

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(char c, SizeType pos = 0) const noexcept
```

Alias to search a specific character by exclusion

### FindLastNotOf

```cpp
SizeType FindLastNotOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Finds the last character that does NOT belong to a set

### FindLastNotOf

```cpp
SizeType FindLastNotOf(const char *chars, SizeType pos = npos) const noexcept
```

Finds the last character that does NOT belong to a set (C-string)

### FindLastNotOf

```cpp
SizeType FindLastNotOf(char c, SizeType pos = npos) const noexcept
```

Alias to search backward a specific character by exclusion

### Count

```cpp
SizeType Count(NkStringView str) const noexcept
```

Counts the number of occurrences of a substring

### Count

```cpp
SizeType Count(char c) const noexcept
```

Counts the number of occurrences of a character

### CountAny

```cpp
SizeType CountAny(const char *chars) const noexcept
```

Counts the total occurrences of the characters of a set

### ToInt

```cpp
bool ToInt(int &out) const noexcept
```

Tries to parse the view as a signed integer

### ToInt32

```cpp
bool ToInt32(int32 &out) const noexcept
```

Tries to parse as an explicit int32

### ToInt64

```cpp
bool ToInt64(int64 &out) const noexcept
```

Tries to parse as an int64 for big values

### ToUInt

```cpp
bool ToUInt(uint32 &out) const noexcept
```

Tries to parse as an unsigned 32-bit integer

### ToUInt64

```cpp
bool ToUInt64(uint64 &out) const noexcept
```

Tries to parse as an unsigned 64-bit integer

### ToFloat

```cpp
bool ToFloat(float32 &out) const noexcept
```

Tries to parse as a single-precision float

### ToDouble

```cpp
bool ToDouble(float64 &out) const noexcept
```

Tries to parse as a double-precision float

### ToBool

```cpp
bool ToBool(bool &out) const noexcept
```

Tries to parse as a boolean value

### ToIntOrDefault

```cpp
int ToIntOrDefault(int defaultValue = 0) const noexcept
```

Parses as an int or returns the default value

### ToInt32OrDefault

```cpp
int32 ToInt32OrDefault(int32 defaultValue = 0) const noexcept
```

Parses as int32 with a fallback

### ToInt64OrDefault

```cpp
int64 ToInt64OrDefault(int64 defaultValue = 0) const noexcept
```

Parses as int64 with a fallback

### ToUIntOrDefault

```cpp
uint32 ToUIntOrDefault(uint32 defaultValue = 0) const noexcept
```

Parses as uint32 with a fallback

### ToUInt64OrDefault

```cpp
uint64 ToUInt64OrDefault(uint64 defaultValue = 0) const noexcept
```

Parses as uint64 with a fallback

### ToFloatOrDefault

```cpp
float32 ToFloatOrDefault(float32 defaultValue = 0.0f) const noexcept
```

Parses as float32 with a fallback

### ToDoubleOrDefault

```cpp
float64 ToDoubleOrDefault(float64 defaultValue = 0.0) const noexcept
```

Parses as float64 with a fallback

### ToBoolOrDefault

```cpp
bool ToBoolOrDefault(bool defaultValue = false) const noexcept
```

Parses as bool with a fallback

### ToString

```cpp
NkString ToString() const noexcept
```

Creates an owning copy of the view

### ToLower

```cpp
NkString ToLower() const noexcept
```

Returns a lowercase version (ASCII)

### ToUpper

```cpp
NkString ToUpper() const noexcept
```

Returns an uppercase version (ASCII)

### ToCapitalized

```cpp
NkString ToCapitalized() const noexcept
```

Returns a version with the first letter in uppercase

### ToTitleCase

```cpp
NkString ToTitleCase() const noexcept
```

Returns a Title Case version (uppercase after a space)

### IsWhitespace

```cpp
bool IsWhitespace() const noexcept
```

Checks whether the view contains only whitespace

### IsDigits

```cpp
bool IsDigits() const noexcept
```

Checks whether the view contains only decimal digits

### IsAlpha

```cpp
bool IsAlpha() const noexcept
```

Checks whether the view contains only ASCII letters

### IsAlphaNumeric

```cpp
bool IsAlphaNumeric() const noexcept
```

Checks whether the view is ASCII alphanumeric

### IsHexDigits

```cpp
bool IsHexDigits() const noexcept
```

Checks whether the view contains only hexadecimal digits

### IsLower

```cpp
bool IsLower() const noexcept
```

Checks whether all the alphabetic characters are lowercase

### IsUpper

```cpp
bool IsUpper() const noexcept
```

Checks whether all the alphabetic characters are uppercase

### IsPrintable

```cpp
bool IsPrintable() const noexcept
```

Checks whether all the characters are ASCII printable

### IsNumeric

```cpp
bool IsNumeric() const noexcept
```

Checks whether the view represents a valid number (integer or float)

### IsInteger

```cpp
bool IsInteger() const noexcept
```

Checks whether the view represents a valid integer

### IsFloat

```cpp
bool IsFloat() const noexcept
```

Checks whether the view represents a valid float

### IsBoolean

```cpp
bool IsBoolean() const noexcept
```

Checks whether the view represents a text boolean value

### IsPalindrome

```cpp
bool IsPalindrome() const noexcept
```

Checks whether the view is a palindrome (reads the same in both directions)

### begin

```cpp
ConstIterator begin() const noexcept
```

Iterator to the first element

### end

```cpp
ConstIterator end() const noexcept
```

Iterator to the position after the last element

### cbegin

```cpp
ConstIterator cbegin() const noexcept
```

Const alias for begin() (STL API consistency)

### cend

```cpp
ConstIterator cend() const noexcept
```

Const alias for end() (STL API consistency)

### rbegin

```cpp
ReverseIterator rbegin() const noexcept
```

Reverse iterator to the last element

### rend

```cpp
ReverseIterator rend() const noexcept
```

Reverse iterator to before the first element

### crbegin

```cpp
ConstReverseIterator crbegin() const noexcept
```

Const alias for rbegin()

### crend

```cpp
ConstReverseIterator crend() const noexcept
```

Const alias for rend()

### Hash

```cpp
SizeType Hash() const noexcept
```

Computes a fast hash of the view

### HashIgnoreCase

```cpp
SizeType HashIgnoreCase() const noexcept
```

Computes a case-insensitive hash

### HashFNV1a

```cpp
SizeType HashFNV1a() const noexcept
```

Computes a hash with the FNV-1a algorithm

### HashFNV1aIgnoreCase

```cpp
SizeType HashFNV1aIgnoreCase() const noexcept
```

Computes a case-insensitive FNV-1a hash

### LevenshteinDistance

```cpp
SizeType LevenshteinDistance(NkStringView other) const noexcept
```

Computes the Levenshtein distance (number of edits)

### Similarity

```cpp
float64 Similarity(NkStringView other) const noexcept
```

Computes a normalized similarity score [0.0 - 1.0]

### WithoutPrefix

```cpp
NkStringView WithoutPrefix(SizeType count) const noexcept
```

Returns a view without the first N characters

### WithoutSuffix

```cpp
NkStringView WithoutSuffix(SizeType count) const noexcept
```

Returns a view without the last N characters

### WithoutPadding

```cpp
NkStringView WithoutPadding() const noexcept
```

Alias for Trimmed() (padding removal semantics)

### MatchesPattern

```cpp
bool MatchesPattern(NkStringView pattern) const noexcept
```

Checks whether the view matches a pattern with wildcards

### MatchesRegex

```cpp
bool MatchesRegex(NkStringView regex) const noexcept
```

Checks whether the view matches a regular expression

### FindLast

```cpp
SizeType FindLast(NkStringView str, SizeType pos = npos) const noexcept
```

Alias for RFind(str, pos) (alternative name)

### FindLast

```cpp
SizeType FindLast(char c, SizeType pos = npos) const noexcept
```

Alias for RFind(c, pos) (alternative name)

### operator*

```cpp
char operator*() const noexcept
```

Access to the first character through an iterator dereference

### operator+=

```cpp
NkStringView &operator+=(NkStringView other) noexcept
```

Append operator: no-op for StringView

### operator==

```cpp
template <typename T> bool operator==(const T &other) const noexcept
```

Generic equality operator through implicit conversion

### operator!=

```cpp
template <typename T> bool operator!=(const T &other) const noexcept
```

Generic inequality operator

### operator<

```cpp
template <typename T> bool operator<(const T &other) const noexcept
```

Generic less-than comparison operator

### operator<=

```cpp
template <typename T> bool operator<=(const T &other) const noexcept
```

Generic less-than-or-equal comparison operator

### operator>

```cpp
template <typename T> bool operator>(const T &other) const noexcept
```

Generic greater-than comparison operator

### operator>=

```cpp
template <typename T> bool operator>=(const T &other) const noexcept
```

Generic greater-than-or-equal comparison operator

## Constant descriptions

### npos

```cpp
static constexpr SizeType npos = static_cast<SizeType>(-1)
```

Special value meaning "not found" or "infinite"

## Member type descriptions

### ValueType

```cpp
using ValueType = char
```

Type of the stored elements (characters)

### SizeType

```cpp
using SizeType = usize
```

Type used for sizes and indexes

### Iterator

```cpp
using Iterator = const char *
```

Read-only iterator over the characters

### ConstIterator

```cpp
using ConstIterator = const char *
```

Alias for the constant iterator (API consistency)

### ReverseIterator

```cpp
using ReverseIterator = const char *
```

Read-only reverse iterator

### ConstReverseIterator

```cpp
using ConstReverseIterator = const char *
```

Alias for the constant reverse iterator
