# nkentseu::NkBasicString

Generic string with Small String Optimization (SSO)

`#include "NKContainers/String/NkBasicString.h"`


## Method descriptions

### NkBasicString

```cpp
NkBasicString()
```

Builds an empty string that uses the default allocator

### NkBasicString

```cpp
explicit NkBasicString(memory::NkIAllocator &allocator)
```

Builds an empty string with a specific allocator

### NkBasicString

```cpp
NkBasicString(const CharT *str)
```

Builds a string from a C-string

### NkBasicString

```cpp
NkBasicString(const CharT *str, SizeType length)
```

Builds a string from a pointer and a length

### NkBasicString

```cpp
NkBasicString(const CharT *str, memory::NkIAllocator &allocator)
```

Builds a string from a C-string with a custom allocator

### NkBasicString

```cpp
NkBasicString(SizeType count, CharT ch)
```

Builds a string that contains count repetitions of ch

### NkBasicString

```cpp
NkBasicString(SizeType count, CharT ch, memory::NkIAllocator &allocator)
```

Builds a repeated string with a custom allocator

### NkBasicString

```cpp
NkBasicString(const NkBasicString &other)
```

Builds a string by deep copy of another one

### NkBasicString

```cpp
NkBasicString(NkBasicString &&other) NKENTSEU_NOEXCEPT
```

Builds a string by transfer of resources (move)

### ~NkBasicString

```cpp
~NkBasicString()
```

Releases the heap resources if needed

### operator=

```cpp
NkBasicString &operator=(const NkBasicString &other)
```

Assigns the content of another string by copy

### operator=

```cpp
NkBasicString &operator=(NkBasicString &&other) NKENTSEU_NOEXCEPT
```

Assigns by transfer of resources (move)

### operator=

```cpp
NkBasicString &operator=(const CharT *str)
```

Assigns the content of a C-string

### operator=

```cpp
NkBasicString &operator=(CharT ch)
```

Assigns a single character to the string

### operator[]

```cpp
CharT &operator[](SizeType index)
```

Gets the character at the given index (with a debug assertion)

### operator[]

```cpp
const CharT &operator[](SizeType index) const
```

Gets the character at the given index (const version)

### At

```cpp
CharT &At(SizeType index)
```

Gets the character with an explicit bounds check

### At

```cpp
const CharT &At(SizeType index) const
```

Gets the character with a check (const version)

### Front

```cpp
CharT &Front()
```

Returns a modifiable reference to the first character

### Front

```cpp
const CharT &Front() const
```

Returns a constant reference to the first character

### Back

```cpp
CharT &Back()
```

Returns a modifiable reference to the last character

### Back

```cpp
const CharT &Back() const
```

Returns a constant reference to the last character

### Data

```cpp
const CharT *Data() const NKENTSEU_NOEXCEPT
```

Returns a constant pointer to the data

### Data

```cpp
CharT *Data() NKENTSEU_NOEXCEPT
```

Returns a modifiable pointer to the data

### CStr

```cpp
const CharT *CStr() const NKENTSEU_NOEXCEPT
```

Alias of Data() for C-string semantic compatibility

### Length

```cpp
SizeType Length() const NKENTSEU_NOEXCEPT
```

Returns the number of characters in the string

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Alias of Length() for compatibility with STL containers

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Returns the maximum number of characters that can be stored

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tells whether the string contains no character

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Reserves memory for at least newCapacity characters

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Reduces the capacity to match the current length

### Clear

```cpp
void Clear() NKENTSEU_NOEXCEPT
```

Resets the string to the empty state

### Resize

```cpp
void Resize(SizeType count)
```

Resizes the string, fills with the null character when it grows

### Resize

```cpp
void Resize(SizeType count, CharT ch)
```

Resizes the string with a specified fill character

### Append

```cpp
NkBasicString &Append(const CharT *str)
```

Appends the content of a C-string at the end

### Append

```cpp
NkBasicString &Append(const CharT *str, SizeType length)
```

Appends length characters from str at the end

### Append

```cpp
NkBasicString &Append(const NkBasicString &str)
```

Appends the content of another string at the end

### Append

```cpp
NkBasicString &Append(SizeType count, CharT ch)
```

Appends count repetitions of the character ch at the end

### Append

```cpp
NkBasicString &Append(CharT ch)
```

Appends a single character at the end of the string

### operator+=

```cpp
NkBasicString &operator+=(const CharT *str)
```

Concatenation operator with a C-string

### operator+=

```cpp
NkBasicString &operator+=(const NkBasicString &str)
```

Concatenation operator with a NkBasicString

### operator+=

```cpp
NkBasicString &operator+=(CharT ch)
```

Concatenation operator with a character

### Insert

```cpp
NkBasicString &Insert(SizeType pos, const CharT *str)
```

Inserts a C-string at the specified position

### Insert

```cpp
NkBasicString &Insert(SizeType pos, const NkBasicString &str)
```

Inserts a NkBasicString at the specified position

### Insert

```cpp
NkBasicString &Insert(SizeType pos, SizeType count, CharT ch)
```

Inserts count repetitions of ch at the specified position

### Erase

```cpp
NkBasicString &Erase(SizeType pos = 0, SizeType count = npos)
```

Removes count characters starting at position pos

### PushBack

```cpp
void PushBack(CharT ch)
```

Adds a character at the end of the string

### PopBack

```cpp
void PopBack()
```

Removes the last character of the string

### Swap

```cpp
void Swap(NkBasicString &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this string with another one

### SubStr

```cpp
NkBasicString SubStr(SizeType pos = 0, SizeType count = npos) const
```

Creates a new string that contains a sub-part

### Compare

```cpp
int Compare(const NkBasicString &other) const NKENTSEU_NOEXCEPT
```

Compares this string with another one lexicographically

### Compare

```cpp
int Compare(const CharT *str) const NKENTSEU_NOEXCEPT
```

Compares this string with a C-string

### Find

```cpp
SizeType Find(const CharT *str, SizeType pos = 0) const NKENTSEU_NOEXCEPT
```

Looks for the first occurrence of a C-string

### Find

```cpp
SizeType Find(CharT ch, SizeType pos = 0) const NKENTSEU_NOEXCEPT
```

Looks for the first occurrence of a character

### RFind

```cpp
SizeType RFind(CharT ch, SizeType pos = npos) const NKENTSEU_NOEXCEPT
```

Looks for the last occurrence of a character

### StartsWith

```cpp
bool StartsWith(const CharT *prefix) const NKENTSEU_NOEXCEPT
```

Checks whether the string starts with the specified prefix

### EndsWith

```cpp
bool EndsWith(const CharT *suffix) const NKENTSEU_NOEXCEPT
```

Checks whether the string ends with the specified suffix

### Contains

```cpp
bool Contains(CharT ch) const NKENTSEU_NOEXCEPT
```

Checks whether the string contains the specified character

### CodeUnitCount

```cpp
SizeType CodeUnitCount() const NKENTSEU_NOEXCEPT
```

Returns the number of code units in the string

### CodePointCount

```cpp
SizeType CodePointCount() const NKENTSEU_NOEXCEPT
```

Returns an estimate of the number of Unicode codepoints

## Constant descriptions

### npos

```cpp
static constexpr SizeType npos = static_cast<SizeType>(-1)
```

Special value meaning "not found" or "end"

### SSO_CAPACITY

```cpp
static constexpr SizeType SSO_CAPACITY = (sizeof(CharT *) + sizeof(SizeType) * 2) / sizeof(CharT) - 1
```

Maximum capacity of the SSO storage (Small String Optimization)

## Member type descriptions

### CharType

```cpp
using CharType = CharT
```

Alias of the character type managed by this instance

### TraitsType

```cpp
using TraitsType = Traits
```

Alias of the associated traits class

### SizeType

```cpp
using SizeType = usize
```

Alias of the type used for sizes and indexes
