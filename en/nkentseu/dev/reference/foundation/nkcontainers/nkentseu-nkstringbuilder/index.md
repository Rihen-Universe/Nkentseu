# nkentseu::NkStringBuilder

String builder for efficient concatenations

`#include "NKContainers/String/NkStringBuilder.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkStringBuilder

```cpp
NkStringBuilder()
```

Default constructor

### NkStringBuilder

```cpp
explicit NkStringBuilder(SizeType initialCapacity)
```

Constructor with a custom initial capacity

### NkStringBuilder

```cpp
explicit NkStringBuilder(memory::NkIAllocator &allocator)
```

Constructor with a custom allocator

### NkStringBuilder

```cpp
NkStringBuilder(SizeType initialCapacity, memory::NkIAllocator &allocator)
```

Full constructor: capacity + allocator

### NkStringBuilder

```cpp
explicit NkStringBuilder(NkStringView view)
```

Constructor from NkStringView

### NkStringBuilder

```cpp
explicit NkStringBuilder(const char *str)
```

Constructor from a null-terminated C string

### NkStringBuilder

```cpp
explicit NkStringBuilder(const NkString &str)
```

Constructor from NkString

### NkStringBuilder

```cpp
NkStringBuilder(const NkStringBuilder &other)
```

Copy constructor

### NkStringBuilder

```cpp
NkStringBuilder(NkStringBuilder &&other) noexcept
```

Move constructor

### ~NkStringBuilder

```cpp
~NkStringBuilder()
```

Destructor

### operator=

```cpp
NkStringBuilder &operator=(const NkStringBuilder &other)
```

Copy assignment

### operator=

```cpp
NkStringBuilder &operator=(NkStringBuilder &&other) noexcept
```

Move assignment

### operator=

```cpp
NkStringBuilder &operator=(NkStringView view)
```

Assignment from NkStringView

### operator=

```cpp
NkStringBuilder &operator=(const char *str)
```

Assignment from a C-style string

### operator=

```cpp
NkStringBuilder &operator=(const NkString &str)
```

Assignment from NkString

### Append

```cpp
NkStringBuilder &Append(const char *str)
```

Appends a C string at the end

### Append

```cpp
NkStringBuilder &Append(const char *str, SizeType length)
```

Appends N characters from a buffer at the end

### Append

```cpp
NkStringBuilder &Append(const NkString &str)
```

Appends the content of another NkString at the end

### Append

```cpp
NkStringBuilder &Append(NkStringView view)
```

Appends the content of a NkStringView at the end

### Append

```cpp
NkStringBuilder &Append(char ch)
```

Appends a single character at the end

### Append

```cpp
NkStringBuilder &Append(SizeType count, char ch)
```

Appends N repetitions of a character at the end

### Append

```cpp
template <typename InputIterator> NkStringBuilder &Append(InputIterator first, InputIterator last)
```

Appends a range of elements through iterators

### Append

```cpp
template <typename Container> NkStringBuilder &Append(const Container &container)
```

Appends all the elements of a container

### Append

```cpp
NkStringBuilder &Append(int8 value)
```

Appends a signed 8-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(int16 value)
```

Appends a signed 16-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(int32 value)
```

Appends a signed 32-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(int64 value)
```

Appends a signed 64-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(uint8 value)
```

Appends an unsigned 8-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(uint16 value)
```

Appends an unsigned 16-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(uint32 value)
```

Appends an unsigned 32-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(uint64 value)
```

Appends an unsigned 64-bit integer in decimal representation

### Append

```cpp
NkStringBuilder &Append(float32 value)
```

Appends a 32-bit float in decimal representation

### Append

```cpp
NkStringBuilder &Append(float64 value)
```

Appends a 64-bit float in decimal representation

### Append

```cpp
NkStringBuilder &Append(bool value)
```

Appends a boolean value as text

### AppendHex

```cpp
NkStringBuilder &AppendHex(uint32 value, bool prefix = false)
```

Appends an unsigned 32-bit integer in hexadecimal

### AppendHex

```cpp
NkStringBuilder &AppendHex(uint64 value, bool prefix = false)
```

Appends an unsigned 64-bit integer in hexadecimal

### AppendBinary

```cpp
NkStringBuilder &AppendBinary(uint32 value, SizeType bits = 32)
```

Appends an unsigned 32-bit integer in binary

### AppendBinary

```cpp
NkStringBuilder &AppendBinary(uint64 value, SizeType bits = 64)
```

Appends an unsigned 64-bit integer in binary

### AppendOctal

```cpp
NkStringBuilder &AppendOctal(uint32 value, bool prefix = false)
```

Appends an unsigned 32-bit integer in octal

### AppendOctal

```cpp
NkStringBuilder &AppendOctal(uint64 value, bool prefix = false)
```

Appends an unsigned 64-bit integer in octal

### operator<<

```cpp
NkStringBuilder &operator<<(const char *str)
```

Operator << for a C string

### operator<<

```cpp
NkStringBuilder &operator<<(const NkString &str)
```

Operator << for a NkString

### operator<<

```cpp
NkStringBuilder &operator<<(NkStringView view)
```

Operator << for a NkStringView

### operator<<

```cpp
NkStringBuilder &operator<<(char ch)
```

Operator << for a single character

### operator<<

```cpp
NkStringBuilder &operator<<(int8 value)
```

Operator << for a signed 8-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(int16 value)
```

Operator << for a signed 16-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(int32 value)
```

Operator << for a signed 32-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(int64 value)
```

Operator << for a signed 64-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(uint8 value)
```

Operator << for an unsigned 8-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(uint16 value)
```

Operator << for an unsigned 16-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(uint32 value)
```

Operator << for an unsigned 32-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(uint64 value)
```

Operator << for an unsigned 64-bit integer

### operator<<

```cpp
NkStringBuilder &operator<<(float32 value)
```

Operator << for a 32-bit float

### operator<<

```cpp
NkStringBuilder &operator<<(float64 value)
```

Operator << for a 64-bit float

### operator<<

```cpp
NkStringBuilder &operator<<(bool value)
```

Operator << for a boolean

### AppendLine

```cpp
NkStringBuilder &AppendLine()
```

Appends a line break (newline)

### AppendLine

```cpp
NkStringBuilder &AppendLine(NkStringView str)
```

Appends a string followed by a line break

### AppendLine

```cpp
NkStringBuilder &AppendLine(const char *str)
```

Appends a C string followed by a line break

### AppendLine

```cpp
NkStringBuilder &AppendLine(const NkString &str)
```

Appends a NkString followed by a line break

### AppendFormat

```cpp
NkStringBuilder &AppendFormat(const char *format, ...)
```

Appends a printf-style formatted string

### AppendVFormat

```cpp
NkStringBuilder &AppendVFormat(const char *format, va_list args)
```

Appends a string formatted with a va_list

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, char ch)
```

Inserts a character at a given position

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, const char *str)
```

Inserts a C string at a given position

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, const char *str, SizeType length)
```

Inserts N characters from a buffer at a position

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, NkStringView view)
```

Inserts a NkStringView at a given position

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, const NkString &str)
```

Inserts a NkString at a given position

### Insert

```cpp
NkStringBuilder &Insert(SizeType pos, SizeType count, char ch)
```

Inserts N repetitions of a character at a position

### Insert

```cpp
template <typename InputIterator> NkStringBuilder &Insert(SizeType pos, InputIterator first, InputIterator last)
```

Inserts a range of elements through iterators at a position

### Replace

```cpp
NkStringBuilder &Replace(SizeType pos, SizeType count, const char *str)
```

Replaces a range with a C string

### Replace

```cpp
NkStringBuilder &Replace(SizeType pos, SizeType count, NkStringView view)
```

Replaces a range with a NkStringView

### Replace

```cpp
NkStringBuilder &Replace(char oldChar, char newChar)
```

Replaces all the occurrences of a character by another one

### Replace

```cpp
NkStringBuilder &Replace(NkStringView oldStr, NkStringView newStr)
```

Replaces the first occurrence of a substring

### ReplaceAll

```cpp
NkStringBuilder &ReplaceAll(char oldChar, char newChar)
```

Replaces all the occurrences of a character by another one

### ReplaceAll

```cpp
NkStringBuilder &ReplaceAll(NkStringView oldStr, NkStringView newStr)
```

Replaces all the occurrences of a substring

### Remove

```cpp
NkStringBuilder &Remove(SizeType pos, SizeType count)
```

Removes a range of characters

### RemoveAt

```cpp
NkStringBuilder &RemoveAt(SizeType pos)
```

Removes the character at a given position

### RemovePrefix

```cpp
NkStringBuilder &RemovePrefix(SizeType count)
```

Removes N characters at the start of the string

### RemoveSuffix

```cpp
NkStringBuilder &RemoveSuffix(SizeType count)
```

Removes N characters at the end of the string

### RemoveAll

```cpp
NkStringBuilder &RemoveAll(char ch)
```

Removes all the occurrences of a character

### RemoveAll

```cpp
NkStringBuilder &RemoveAll(NkStringView str)
```

Removes all the occurrences of a substring

### RemoveWhitespace

```cpp
NkStringBuilder &RemoveWhitespace()
```

Removes all the whitespace characters

### Trim

```cpp
NkStringBuilder &Trim()
```

Removes the whitespace at both ends

### TrimLeft

```cpp
NkStringBuilder &TrimLeft()
```

Removes the whitespace on the left only

### TrimRight

```cpp
NkStringBuilder &TrimRight()
```

Removes the whitespace on the right only

### Clear

```cpp
void Clear() noexcept
```

Empties the builder without freeing the capacity

### Reset

```cpp
void Reset() noexcept
```

Resets the builder (alias for Clear)

### Release

```cpp
void Release()
```

Frees all the allocated memory

### Length

```cpp
SizeType Length() const noexcept
```

Returns the number of characters in the builder

### Size

```cpp
SizeType Size() const noexcept
```

Alias for Length() (STL convention)

### Count

```cpp
usize Count() const noexcept
```

Alias for Length() with an explicit usize cast

### Capacity

```cpp
SizeType Capacity() const noexcept
```

Returns the total allocated capacity

### MaxSize

```cpp
SizeType MaxSize() const noexcept
```

Returns the theoretical maximum size

### Empty

```cpp
bool Empty() const noexcept
```

Tests whether the builder is empty

### IsNull

```cpp
bool IsNull() const noexcept
```

Tests whether the internal buffer is nullptr

### IsNullOrEmpty

```cpp
bool IsNullOrEmpty() const noexcept
```

Tests whether the builder is nullptr OR empty

### IsFull

```cpp
bool IsFull() const noexcept
```

Tests whether the buffer is full (Length() == Capacity())

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Reserves capacity for future growth

### Resize

```cpp
void Resize(SizeType newSize, char fillChar = '\0')
```

Resizes the builder to a target length

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Reduces the capacity to the strict minimum

### operator[]

```cpp
char &operator[](SizeType index)
```

Indexed access without bounds checking (modifiable version)

### operator[]

```cpp
const char &operator[](SizeType index) const
```

Indexed access without bounds checking (constant version)

### At

```cpp
char &At(SizeType index)
```

Indexed access with bounds checking (modifiable version)

### At

```cpp
const char &At(SizeType index) const
```

Indexed access with bounds checking (constant version)

### Front

```cpp
char &Front()
```

Access to the first character (modifiable version)

### Front

```cpp
const char &Front() const
```

Access to the first character (constant version)

### Back

```cpp
char &Back()
```

Access to the last character (modifiable version)

### Back

```cpp
const char &Back() const
```

Access to the last character (constant version)

### Data

```cpp
char *Data() noexcept
```

Access to the raw data (modifiable version)

### Data

```cpp
const char *Data() const noexcept
```

Access to the raw data (constant version)

### CStr

```cpp
const char *CStr() const noexcept
```

C-string compatible access (null termination guaranteed)

### SubStr

```cpp
NkStringView SubStr(SizeType pos = 0, SizeType count = NkStringView::npos) const
```

Extracts a sub-view from a position

### Slice

```cpp
NkStringView Slice(SizeType start, SizeType end) const
```

Extracts a sub-view by bounds [start, end)

### Left

```cpp
NkStringView Left(SizeType count) const
```

Returns a view on the first N characters

### Right

```cpp
NkStringView Right(SizeType count) const
```

Returns a view on the last N characters

### Mid

```cpp
NkStringView Mid(SizeType pos, SizeType count = NkStringView::npos) const
```

Alias for SubStr() (Qt-style convention)

### ToString

```cpp
NkString ToString() const
```

Creates an owning copy of the current content

### ToString

```cpp
NkString ToString(SizeType pos, SizeType count) const
```

Creates an owning copy of a sub-part

### Find

```cpp
SizeType Find(char ch, SizeType pos = 0) const noexcept
```

Looks for the first occurrence of a character

### Find

```cpp
SizeType Find(NkStringView str, SizeType pos = 0) const noexcept
```

Looks for the first occurrence of a substring

### FindLast

```cpp
SizeType FindLast(char ch, SizeType pos = NkStringView::npos) const noexcept
```

Looks for the last occurrence of a character

### FindLast

```cpp
SizeType FindLast(NkStringView str, SizeType pos = NkStringView::npos) const noexcept
```

Looks for the last occurrence of a substring

### Contains

```cpp
bool Contains(char ch) const noexcept
```

Checks whether the builder contains a given character

### Contains

```cpp
bool Contains(NkStringView str) const noexcept
```

Checks whether the builder contains a given substring

### StartsWith

```cpp
bool StartsWith(char ch) const noexcept
```

Checks whether the builder starts with a given character

### StartsWith

```cpp
bool StartsWith(NkStringView prefix) const noexcept
```

Checks whether the builder starts with a given prefix

### EndsWith

```cpp
bool EndsWith(char ch) const noexcept
```

Checks whether the builder ends with a given character

### EndsWith

```cpp
bool EndsWith(NkStringView suffix) const noexcept
```

Checks whether the builder ends with a given suffix

### Compare

```cpp
int Compare(NkStringView other) const noexcept
```

Compares lexicographically with a NkStringView

### Compare

```cpp
int Compare(const NkStringBuilder &other) const noexcept
```

Compares lexicographically with another NkStringBuilder

### Equals

```cpp
bool Equals(NkStringView other) const noexcept
```

Tests the binary equality with a NkStringView

### Equals

```cpp
bool Equals(const NkStringBuilder &other) const noexcept
```

Tests the binary equality with another NkStringBuilder

### ToLower

```cpp
NkStringBuilder &ToLower()
```

Converts the content to lowercase (ASCII) in place

### ToUpper

```cpp
NkStringBuilder &ToUpper()
```

Converts the content to uppercase (ASCII) in place

### Capitalize

```cpp
NkStringBuilder &Capitalize()
```

Puts the first letter in uppercase, the rest in lowercase

### TitleCase

```cpp
NkStringBuilder &TitleCase()
```

Puts each word in Title Case (uppercase after a space)

### Reverse

```cpp
NkStringBuilder &Reverse()
```

Reverses the order of the characters in place

### PadLeft

```cpp
NkStringBuilder &PadLeft(SizeType totalWidth, char paddingChar = ' ')
```

Pads on the left with a character to reach a target width

### PadRight

```cpp
NkStringBuilder &PadRight(SizeType totalWidth, char paddingChar = ' ')
```

Pads on the right with a character to reach a target width

### PadCenter

```cpp
NkStringBuilder &PadCenter(SizeType totalWidth, char paddingChar = ' ')
```

Centers the content with symmetric padding

### begin

```cpp
Iterator begin() noexcept
```

Modifiable iterator to the first element

### begin

```cpp
ConstIterator begin() const noexcept
```

Constant iterator to the first element

### cbegin

```cpp
ConstIterator cbegin() const noexcept
```

Const alias for begin() (STL API consistency)

### end

```cpp
Iterator end() noexcept
```

Modifiable iterator to after the last element

### end

```cpp
ConstIterator end() const noexcept
```

Constant iterator to after the last element

### cend

```cpp
ConstIterator cend() const noexcept
```

Const alias for end() (STL API consistency)

### rbegin

```cpp
ReverseIterator rbegin() noexcept
```

Modifiable reverse iterator to the last element

### rbegin

```cpp
ConstReverseIterator rbegin() const noexcept
```

Constant reverse iterator to the last element

### crbegin

```cpp
ConstReverseIterator crbegin() const noexcept
```

Const alias for rbegin()

### rend

```cpp
ReverseIterator rend() noexcept
```

Modifiable reverse iterator to before the first element

### rend

```cpp
ConstReverseIterator rend() const noexcept
```

Constant reverse iterator to before the first element

### crend

```cpp
ConstReverseIterator crend() const noexcept
```

Const alias for rend()

### Write

```cpp
NkStringBuilder &Write(const void *data, SizeType size)
```

Writes raw data into the builder

### WriteChar

```cpp
NkStringBuilder &WriteChar(char ch)
```

Writes a single character

### WriteLine

```cpp
NkStringBuilder &WriteLine(NkStringView str = NkStringView())
```

Writes a string followed by a line break

### operator NkString

```cpp
explicit operator NkString() const
```

Explicit conversion to NkString

### operator NkStringView

```cpp
explicit operator NkStringView() const noexcept
```

Explicit conversion to NkStringView

### operator const char *

```cpp
operator const char *() const noexcept
```

Implicit conversion to a C string

### View

```cpp
NkStringView View() const noexcept
```

Returns a view on the current content

### Swap

```cpp
void Swap(NkStringBuilder &other) noexcept
```

Swaps the content with another builder in O(1)

### Hash

```cpp
SizeType Hash() const noexcept
```

Computes a fast hash of the current content

### Join

```cpp
static NkStringBuilder Join(NkStringView separator, const NkStringView *strings, SizeType count)
```

Joins an array of NkStringView with a separator

### Join

```cpp
static NkStringBuilder Join(NkStringView separator, const NkStringBuilder *builders, SizeType count)
```

Joins an array of NkStringBuilder with a separator

### Join

```cpp
template <typename Container> static NkStringBuilder Join(NkStringView separator, const Container &items)
```

Joins any container with a separator

## Constant descriptions

### DEFAULT_CAPACITY

```cpp
static constexpr SizeType DEFAULT_CAPACITY = 256
```

Default initial capacity for new builders

### MAX_CAPACITY

```cpp
static constexpr SizeType MAX_CAPACITY = (SizeType)-1 - 1
```

Theoretical maximum capacity (avoids overflow in calculations)

## Member type descriptions

### SizeType

```cpp
using SizeType = usize
```

Type used for sizes, indexes and capacities

### ValueType

```cpp
using ValueType = char
```

Type of the stored elements (characters)

### Iterator

```cpp
using Iterator = char *
```

Modifiable iterator on the internal buffer

### ConstIterator

```cpp
using ConstIterator = const char *
```

Constant iterator on the internal buffer

### ReverseIterator

```cpp
using ReverseIterator = char *
```

Modifiable reverse iterator

### ConstReverseIterator

```cpp
using ConstReverseIterator = const char *
```

Constant reverse iterator
