# nkentseu::NkString

Dynamic string class with SSO optimization

`#include "NKContainers/String/NkString.h"`


## Tutorials

- Your first program with NKContainers
- Your first program with NKTime
- Your first program with NKFileSystem
- NKContainers: containers, strings and printing
- Unkeny: the game interface in detail (reference)
- NKTime: measure time, say a duration, read the date
- NKFileSystem: paths, files and directories
- The NKContainers examples
- The NKTime examples
- The NKFileSystem examples

## Method descriptions

### NkString

```cpp
NkString()
```

Default constructor: empty string

### NkString

```cpp
explicit NkString(memory::NkIAllocator &allocator)
```

Constructor with a custom allocator

### NkString

```cpp
NkString(const char *str)
```

Constructor from a null-terminated C string

### NkString

```cpp
NkString(const char *str, memory::NkIAllocator &allocator)
```

Constructor from a C-string with a custom allocator

### NkString

```cpp
NkString(const char *str, SizeType length)
```

Constructor from a buffer + an explicit length

### NkString

```cpp
NkString(const char *str, SizeType length, memory::NkIAllocator &allocator)
```

Constructor from a buffer + a length with an allocator

### NkString

```cpp
NkString(NkStringView view)
```

Constructor from NkStringView

### NkString

```cpp
NkString(NkStringView view, memory::NkIAllocator &allocator)
```

Constructor from NkStringView with an allocator

### NkString

```cpp
NkString(SizeType count, char ch)
```

Fill constructor: repeats a character N times

### NkString

```cpp
NkString(SizeType count, char ch, memory::NkIAllocator &allocator)
```

Fill constructor with a custom allocator

### NkString

```cpp
NkString(const NkString &other)
```

Copy constructor

### NkString

```cpp
NkString(const NkString &other, memory::NkIAllocator &allocator)
```

Copy constructor with a custom allocator

### NkString

```cpp
NkString(NkString &&other) noexcept
```

Move constructor

### ~NkString

```cpp
~NkString()
```

Destructor

### operator=

```cpp
NkString &operator=(const NkString &other)
```

Copy assignment

### operator=

```cpp
NkString &operator=(NkString &&other) noexcept
```

Move assignment

### operator=

```cpp
NkString &operator=(const char *str)
```

Assignment from a C-style string

### operator=

```cpp
NkString &operator=(NkStringView view)
```

Assignment from NkStringView

### operator=

```cpp
NkString &operator=(char ch)
```

Assignment from a single character

### operator[]

```cpp
char &operator[](SizeType index)
```

Indexed access without bounds checking

### operator[]

```cpp
const char &operator[](SizeType index) const
```

Constant indexed access without bounds checking

### At

```cpp
char &At(SizeType index)
```

Indexed access with bounds checking

### At

```cpp
const char &At(SizeType index) const
```

Constant indexed access with bounds checking

### Front

```cpp
char &Front()
```

Access to the first character (modifiable)

### Front

```cpp
const char &Front() const
```

Access to the first character (read-only)

### Back

```cpp
char &Back()
```

Access to the last character (modifiable)

### Back

```cpp
const char &Back() const
```

Access to the last character (read-only)

### Data

```cpp
const char *Data() const noexcept
```

Access to the raw data (constant version)

### Data

```cpp
char *Data() noexcept
```

Access to the raw data (modifiable version)

### CStr

```cpp
const char *CStr() const noexcept
```

C-string compatible access (null termination guaranteed)

### Length

```cpp
SizeType Length() const noexcept
```

Returns the number of characters in the string

### Size

```cpp
SizeType Size() const noexcept
```

Alias for Length() (STL convention)

### Capacity

```cpp
SizeType Capacity() const noexcept
```

Returns the total allocated capacity

### Empty

```cpp
bool Empty() const noexcept
```

Tests whether the string is empty

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Reserves capacity for future growth

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Reduces the capacity to the strict minimum

### Clear

```cpp
void Clear() noexcept
```

Empties the string without freeing the capacity

### Append

```cpp
NkString &Append(const char *str)
```

Appends a C string at the end

### Append

```cpp
NkString &Append(const char *str, SizeType length)
```

Appends N characters from a buffer at the end

### Append

```cpp
NkString &Append(const NkString &str)
```

Appends the content of another NkString at the end

### Append

```cpp
NkString &Append(NkStringView view)
```

Appends the content of a NkStringView at the end

### Append

```cpp
NkString &Append(SizeType count, char ch)
```

Appends N repetitions of a character at the end

### Append

```cpp
NkString &Append(char ch)
```

Appends a single character at the end

### operator+=

```cpp
NkString &operator+=(const char *str)
```

Operator += for a C string

### operator+=

```cpp
NkString &operator+=(const NkString &str)
```

Operator += for a NkString

### operator+=

```cpp
NkString &operator+=(NkStringView view)
```

Operator += for a NkStringView

### operator+=

```cpp
NkString &operator+=(char ch)
```

Operator += for a single character

### Insert

```cpp
NkString &Insert(SizeType pos, const char *str)
```

Inserts a C string at a given position

### Insert

```cpp
NkString &Insert(SizeType pos, const NkString &str)
```

Inserts a NkString at a given position

### Insert

```cpp
NkString &Insert(SizeType pos, NkStringView view)
```

Inserts a NkStringView at a given position

### Insert

```cpp
NkString &Insert(SizeType pos, SizeType count, char ch)
```

Inserts N repetitions of a character at a position

### Erase

```cpp
NkString &Erase(SizeType pos = 0, SizeType count = npos)
```

Removes a range of characters

### PushBack

```cpp
void PushBack(char ch)
```

Adds a character at the end (Push alias)

### PopBack

```cpp
void PopBack()
```

Removes the last character

### Replace

```cpp
NkString &Replace(SizeType pos, SizeType count, const char *str)
```

Replaces a range with a C string

### Replace

```cpp
NkString &Replace(SizeType pos, SizeType count, const NkString &str)
```

Replaces a range with a NkString

### Replace

```cpp
NkString &Replace(SizeType pos, SizeType count, NkStringView view)
```

Replaces a range with a NkStringView

### Resize

```cpp
void Resize(SizeType count)
```

Resizes the string to a target length

### Resize

```cpp
void Resize(SizeType count, char ch)
```

Resizes with a custom fill character

### Swap

```cpp
void Swap(NkString &other) noexcept
```

Swaps the content with another instance in O(1)

### SubStr

```cpp
NkString SubStr(SizeType pos = 0, SizeType count = npos) const
```

Extracts an owning substring

### Compare

```cpp
int32 Compare(const NkString &other) const noexcept
```

Compares lexicographically with another NkString

### Compare

```cpp
int32 Compare(NkStringView other) const noexcept
```

Compares with a NkStringView

### Compare

```cpp
int32 Compare(const char *str) const noexcept
```

Compares with a C-style string

### StartsWith

```cpp
bool StartsWith(NkStringView prefix) const noexcept
```

Checks whether the string starts with a given prefix

### StartsWith

```cpp
bool StartsWith(char ch) const noexcept
```

Checks whether the string starts with a given character

### StartsWith

```cpp
bool StartsWith(const char *prefix) const noexcept
```

Checks the prefix with a C string (wrapper)

### EndsWith

```cpp
bool EndsWith(NkStringView suffix) const noexcept
```

Checks whether the string ends with a given suffix

### EndsWith

```cpp
bool EndsWith(char ch) const noexcept
```

Checks whether the string ends with a given character

### EndsWith

```cpp
bool EndsWith(const char *suffix) const noexcept
```

Checks the suffix with a C string (wrapper)

### Contains

```cpp
bool Contains(NkStringView str) const noexcept
```

Checks whether the string contains a given substring

### Contains

```cpp
bool Contains(char ch) const noexcept
```

Checks whether the string contains a given character

### Contains

```cpp
bool Contains(const char *str) const noexcept
```

Checks the presence of a substring with a C string (wrapper)

### Find

```cpp
SizeType Find(NkStringView str, SizeType pos = 0) const noexcept
```

Looks for the first occurrence of a substring

### Find

```cpp
SizeType Find(char ch, SizeType pos = 0) const noexcept
```

Looks for the first occurrence of a character

### Find

```cpp
SizeType Find(const char *str, SizeType pos = 0) const noexcept
```

Search with a C string (wrapper)

### RFind

```cpp
SizeType RFind(NkStringView str, SizeType pos = npos) const noexcept
```

Looks for the last occurrence of a substring

### RFind

```cpp
SizeType RFind(char ch, SizeType pos = npos) const noexcept
```

Looks for the last occurrence of a character

### RFind

```cpp
SizeType RFind(const char *str, SizeType pos = npos) const noexcept
```

Backward search with a C string (wrapper)

### operator NkStringView

```cpp
operator NkStringView() const noexcept
```

Implicit conversion to NkStringView

### View

```cpp
NkStringView View() const noexcept
```

Explicit conversion to NkStringView

### begin

```cpp
char *begin() noexcept
```

Modifiable iterator to the first element

### begin

```cpp
const char *begin() const noexcept
```

Constant iterator to the first element

### end

```cpp
char *end() noexcept
```

Modifiable iterator to after the last element

### end

```cpp
const char *end() const noexcept
```

Constant iterator to after the last element

### GetAllocator

```cpp
memory::NkIAllocator &GetAllocator() const noexcept
```

Returns a reference to the allocator used

### FindFirstOf

```cpp
SizeType FindFirstOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Finds the first character that belongs to a set

### FindLastOf

```cpp
SizeType FindLastOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Finds the last character that belongs to a set

### FindFirstNotOf

```cpp
SizeType FindFirstNotOf(NkStringView chars, SizeType pos = 0) const noexcept
```

Finds the first character that does NOT belong to a set

### FindLastNotOf

```cpp
SizeType FindLastNotOf(NkStringView chars, SizeType pos = npos) const noexcept
```

Finds the last character that does NOT belong to a set

### ToLower

```cpp
NkString &ToLower()
```

Converts the string to lowercase (ASCII) in place

### ToUpper

```cpp
NkString &ToUpper()
```

Converts the string to uppercase (ASCII) in place

### Trim

```cpp
NkString &Trim()
```

Removes the whitespace at both ends in place

### TrimLeft

```cpp
NkString &TrimLeft()
```

Removes the whitespace on the left only, in place

### TrimRight

```cpp
NkString &TrimRight()
```

Removes the whitespace on the right only, in place

### ToInt

```cpp
bool ToInt(int32 &out) const noexcept
```

Tries to parse the string as a signed 32-bit integer

### ToFloat

```cpp
bool ToFloat(float32 &out) const noexcept
```

Tries to parse as a 32-bit float

### ToInt64

```cpp
bool ToInt64(int64 &out) const noexcept
```

Tries to parse as a signed 64-bit integer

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

### ToDouble

```cpp
bool ToDouble(float64 &out) const noexcept
```

Tries to parse as a 64-bit float

### ToBool

```cpp
bool ToBool(bool &out) const noexcept
```

Tries to parse as a text boolean value

### ToInt32

```cpp
int32 ToInt32(int32 defaultValue = 0) const noexcept
```

Parses as int32 or returns the default value

### ToFloat32

```cpp
float32 ToFloat32(float32 defaultValue = 0.0f) const noexcept
```

Parses as float32 with a fallback

### IsDigits

```cpp
bool IsDigits() const noexcept
```

Checks whether the string contains only decimal digits

### IsAlpha

```cpp
bool IsAlpha() const noexcept
```

Checks whether the string contains only ASCII letters

### IsAlphaNumeric

```cpp
bool IsAlphaNumeric() const noexcept
```

Checks whether the string is ASCII alphanumeric

### IsWhitespace

```cpp
bool IsWhitespace() const noexcept
```

Checks whether the string contains only whitespace

### IsNumeric

```cpp
bool IsNumeric() const noexcept
```

Checks whether the string represents a valid number

### IsInteger

```cpp
bool IsInteger() const noexcept
```

Checks whether the string represents a valid integer

### Reverse

```cpp
NkString &Reverse()
```

Reverses the order of the characters in place

### Capitalize

```cpp
NkString &Capitalize()
```

Puts the first letter in uppercase, the rest in lowercase

### TitleCase

```cpp
NkString &TitleCase()
```

Puts each word in Title Case (uppercase after a space)

### RemoveChars

```cpp
NkString &RemoveChars(NkStringView charsToRemove)
```

Removes all the occurrences of the specified characters

### RemoveAll

```cpp
NkString &RemoveAll(char ch)
```

Removes all the occurrences of a specific character

### Format

```cpp
static NkString Format(const char *format, ...)
```

printf-style formatting with variable arguments

### VFormat

```cpp
static NkString VFormat(const char *format, va_list args)
```

printf-style formatting with a va_list

### Fmtf

```cpp
static NkString Fmtf(const char *format, ...)
```

Alias for Format() (alternative name)

### VFmtf

```cpp
static NkString VFmtf(const char *format, va_list args)
```

Alias for VFormat() (alternative name)

### Fmt

```cpp
template <typename... Args> static NkString Fmt(const char *format, const Args &...args)
```

Modern formatting with {index:options} placeholders

### Hash

```cpp
uint64 Hash() const noexcept
```

Computes a 64-bit hash of the string

## Constant descriptions

### npos

```cpp
static constexpr SizeType npos = static_cast<SizeType>(-1)
```

Special value meaning "not found" or an invalid position

### SSO_SIZE

```cpp
static constexpr SizeType SSO_SIZE = NK_STRING_SSO_SIZE
```

Size of the SSO buffer: strings <= this value are stored inline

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

Type used for sizes, indexes and capacities
