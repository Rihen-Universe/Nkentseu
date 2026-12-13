# nkentseu::NkInitializerList

Read-only view on a contiguous sequence of elements

`#include "NKContainers/Iterators/NkInitializerList.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = nkentseu::nk_size
```



### Reference

```cpp
using Reference = const T &
```



### ConstReference

```cpp
using ConstReference = const T &
```



### Pointer

```cpp
using Pointer = const T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```



### Iterator

```cpp
using Iterator = NkConstIterator<T>
```



### ConstIterator

```cpp
using ConstIterator = NkConstIterator<T>
```



### ReverseIterator

```cpp
using ReverseIterator = NkReverseIterator<ConstIterator>
```



### ConstReverseIterator

```cpp
using ConstReverseIterator = ReverseIterator
```



### NkInitializerList

```cpp
constexpr NkInitializerList() noexcept
```

Default constructor: empty list

### NkInitializerList

```cpp
constexpr NkInitializerList(const T *first, const T *last) noexcept
```

Constructor from a range of pointers [first, last)

### NkInitializerList

```cpp
constexpr NkInitializerList(const T *data, SizeType size) noexcept
```

Constructor from a pointer + a size

### NkInitializerList

```cpp
template <nkentseu::nk_size N> constexpr NkInitializerList(const T (&arr)[N]) noexcept
```

Constructor from a static array

### NkInitializerList

```cpp
constexpr NkInitializerList(std::initializer_list<T> init) noexcept
```

Constructor from std::initializer_list (STL interop)

### Begin

```cpp
[[nodiscard]] constexpr Iterator Begin() const noexcept
```

Constant iterator to the first element

### End

```cpp
[[nodiscard]] constexpr Iterator End() const noexcept
```

Constant iterator to after the last element

### CBegin

```cpp
[[nodiscard]] constexpr ConstIterator CBegin() const noexcept
```

CBegin() alias for STL compatibility

### CEnd

```cpp
[[nodiscard]] constexpr ConstIterator CEnd() const noexcept
```

CEnd() alias for STL compatibility

### RBegin

```cpp
[[nodiscard]] constexpr ReverseIterator RBegin() const noexcept
```

Reverse iterator to the last element

### REnd

```cpp
[[nodiscard]] constexpr ReverseIterator REnd() const noexcept
```

Reverse iterator to before the first element

### CRBegin

```cpp
[[nodiscard]] constexpr ConstReverseIterator CRBegin() const noexcept
```

CRBegin() alias for STL compatibility

### CREnd

```cpp
[[nodiscard]] constexpr ConstReverseIterator CREnd() const noexcept
```

CREnd() alias for STL compatibility

### Data

```cpp
[[nodiscard]] constexpr const T *Data() const noexcept
```

Pointer to the first element (or nullptr if empty)

### Size

```cpp
[[nodiscard]] constexpr SizeType Size() const noexcept
```

Number of elements in the list

### Empty

```cpp
[[nodiscard]] constexpr bool Empty() const noexcept
```

Tests whether the list is empty

### Front

```cpp
[[nodiscard]] constexpr Reference Front() const noexcept
```

Reference to the first element (undefined if Empty())

### Back

```cpp
[[nodiscard]] constexpr Reference Back() const noexcept
```

Reference to the last element (undefined if Empty())

### operator[]

```cpp
[[nodiscard]] constexpr Reference operator[](SizeType index) const noexcept
```

Access by index (without bounds checking)

### operator==

```cpp
[[nodiscard]] constexpr bool operator==(const NkInitializerList &other) const noexcept
```

Element-by-element equality

### operator!=

```cpp
[[nodiscard]] constexpr bool operator!=(const NkInitializerList &other) const noexcept
```

Inequality: inverse of operator==

### operator=

```cpp
constexpr NkInitializerList &operator=(const NkInitializerList &other) noexcept
```

Assignment from another NkInitializerList

### operator=

```cpp
constexpr NkInitializerList &operator=(std::initializer_list<T> init) noexcept
```

Assignment from std::initializer_list (non-const ref)

### operator=

```cpp
constexpr NkInitializerList &operator=(const std::initializer_list<T> &init) noexcept
```

Assignment from std::initializer_list (const ref)
