# nkentseu::NkSpan

Light non-owning view on a contiguous sequence of elements

`#include "NKContainers/Views/NkSpan.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### ElementType

```cpp
using ElementType = T
```

Alias of the element type managed by this view

### ValueType

```cpp
using ValueType = traits::NkRemoveCV<T>
```

Alias of the value type (without qualifiers)

### SizeType

```cpp
using SizeType = usize
```

Alias of the type used for sizes and indexes

### Reference

```cpp
using Reference = T &
```

Alias for a modifiable reference to an element

### ConstReference

```cpp
using ConstReference = const T &
```

Alias for a constant reference to an element

### Pointer

```cpp
using Pointer = T *
```

Alias for a modifiable pointer to an element

### ConstPointer

```cpp
using ConstPointer = const T *
```

Alias for a constant pointer to an element

### Iterator

```cpp
using Iterator = T *
```

Alias for a modifiable iterator (raw pointer)

### ConstIterator

```cpp
using ConstIterator = const T *
```

Alias for a constant iterator (const raw pointer)

### NkSpan

```cpp
NKENTSEU_CONSTEXPR NkSpan() NKENTSEU_NOEXCEPT
```

Builds an empty view that points to nullptr

### NkSpan

```cpp
NKENTSEU_CONSTEXPR NkSpan(T *data, SizeType size) NKENTSEU_NOEXCEPT
```

Builds a view from a pointer and a number of elements

### NkSpan

```cpp
template <SizeType N> NKENTSEU_CONSTEXPR NkSpan(T (&arr)[N]) NKENTSEU_NOEXCEPT
```

Builds a view from a static C array

### NkSpan

```cpp
template <typename Container> NKENTSEU_CONSTEXPR NkSpan(Container &container) NKENTSEU_NOEXCEPT
```

Builds a view from a compatible container

### NkSpan

```cpp
NKENTSEU_CONSTEXPR NkSpan(const NkSpan &other) NKENTSEU_NOEXCEPT
```

Builds a view by copying another view

### operator=

```cpp
NKENTSEU_CONSTEXPR NkSpan &operator=(const NkSpan &other) NKENTSEU_NOEXCEPT
```

Assigns the content of another view

### operator[]

```cpp
Reference operator[](SizeType index) const NKENTSEU_NOEXCEPT
```

Gets the element at the given index (with an assertion)

### Front

```cpp
Reference Front() const NKENTSEU_NOEXCEPT
```

Returns a reference to the first element of the view

### Back

```cpp
Reference Back() const NKENTSEU_NOEXCEPT
```

Returns a reference to the last element of the view

### Data

```cpp
NKENTSEU_CONSTEXPR Pointer Data() const NKENTSEU_NOEXCEPT
```

Returns the pointer to the underlying data

### begin

```cpp
NKENTSEU_CONSTEXPR Iterator begin() const NKENTSEU_NOEXCEPT
```

Returns an iterator to the first element

### end

```cpp
NKENTSEU_CONSTEXPR Iterator end() const NKENTSEU_NOEXCEPT
```

Returns an iterator to the position after the last element

### Size

```cpp
NKENTSEU_CONSTEXPR SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements in the view

### SizeBytes

```cpp
NKENTSEU_CONSTEXPR SizeType SizeBytes() const NKENTSEU_NOEXCEPT
```

Returns the total size of the data in bytes

### Empty

```cpp
NKENTSEU_CONSTEXPR bool Empty() const NKENTSEU_NOEXCEPT
```

Tells whether the view contains no element

### First

```cpp
NkSpan First(SizeType count) const
```

Creates a sub-view with the first 'count' elements

### Last

```cpp
NkSpan Last(SizeType count) const
```

Creates a sub-view with the last 'count' elements

### Subspan

```cpp
NkSpan Subspan(SizeType offset, SizeType count) const
```

Creates a sub-view that starts at 'offset' with 'count' elements
