# nkentseu::NkArray

Template structure representing a fixed-size array

`#include "NKContainers/CacheFriendly/NkArray.h"`


## Tutorials

- NKContainers: containers, strings and printing
- The NKContainers examples

## Property descriptions

### mData

```cpp
T mData[N > 0 ? N : 1]
```

Raw data array, public for aggregate initialization

## Method descriptions

### At

```cpp
Reference At(SizeType i)
```

Bounded access to an element with an index check in debug

### At

```cpp
ConstReference At(SizeType i) const
```

Bounded access to an element with an index check in debug (const version)

### operator[]

```cpp
Reference operator[](SizeType i) NKENTSEU_NOEXCEPT
```

Unbounded access to an element through operator[]

### operator[]

```cpp
ConstReference operator[](SizeType i) const NKENTSEU_NOEXCEPT
```

Unbounded access to an element through operator[] (const version)

### Front

```cpp
NKENTSEU_CONSTEXPR Reference Front() NKENTSEU_NOEXCEPT
```

Access to the first element of the array (mutable version)

### Front

```cpp
NKENTSEU_CONSTEXPR ConstReference Front() const NKENTSEU_NOEXCEPT
```

Access to the first element of the array (const version)

### Back

```cpp
NKENTSEU_CONSTEXPR Reference Back() NKENTSEU_NOEXCEPT
```

Access to the last element of the array (mutable version)

### Back

```cpp
NKENTSEU_CONSTEXPR ConstReference Back() const NKENTSEU_NOEXCEPT
```

Access to the last element of the array (const version)

### Data

```cpp
NKENTSEU_CONSTEXPR Pointer Data() NKENTSEU_NOEXCEPT
```

Access to the raw pointer to the start of the array (mutable version)

### Data

```cpp
NKENTSEU_CONSTEXPR ConstPointer Data() const NKENTSEU_NOEXCEPT
```

Access to the raw pointer to the start of the array (const version)

### front

```cpp
NKENTSEU_CONSTEXPR Reference front() NKENTSEU_NOEXCEPT
```

Lowercase alias of Front() for STL compatibility

### front

```cpp
NKENTSEU_CONSTEXPR ConstReference front() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Front() for STL compatibility (const)

### back

```cpp
NKENTSEU_CONSTEXPR Reference back() NKENTSEU_NOEXCEPT
```

Lowercase alias of Back() for STL compatibility

### back

```cpp
NKENTSEU_CONSTEXPR ConstReference back() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Back() for STL compatibility (const)

### data

```cpp
NKENTSEU_CONSTEXPR Pointer data() NKENTSEU_NOEXCEPT
```

Lowercase alias of Data() for STL compatibility

### data

```cpp
NKENTSEU_CONSTEXPR ConstPointer data() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Data() for STL compatibility (const)

### begin

```cpp
NKENTSEU_CONSTEXPR Iterator begin() NKENTSEU_NOEXCEPT
```

Returns a mutable iterator to the first element

### begin

```cpp
NKENTSEU_CONSTEXPR ConstIterator begin() const NKENTSEU_NOEXCEPT
```

Returns a const iterator to the first element

### cbegin

```cpp
NKENTSEU_CONSTEXPR ConstIterator cbegin() const NKENTSEU_NOEXCEPT
```

Returns a const iterator to the first element (cbegin alias)

### end

```cpp
NKENTSEU_CONSTEXPR Iterator end() NKENTSEU_NOEXCEPT
```

Returns a mutable iterator to the "end" position (sentinel)

### end

```cpp
NKENTSEU_CONSTEXPR ConstIterator end() const NKENTSEU_NOEXCEPT
```

Returns a const iterator to the "end" position (sentinel)

### cend

```cpp
NKENTSEU_CONSTEXPR ConstIterator cend() const NKENTSEU_NOEXCEPT
```

Returns a const iterator to the "end" position (cend alias)

### rbegin

```cpp
NKENTSEU_CONSTEXPR ReverseIterator rbegin() NKENTSEU_NOEXCEPT
```

Returns a mutable reverse iterator to the last element

### rbegin

```cpp
NKENTSEU_CONSTEXPR ConstReverseIterator rbegin() const NKENTSEU_NOEXCEPT
```

Returns a const reverse iterator to the last element

### rend

```cpp
NKENTSEU_CONSTEXPR ReverseIterator rend() NKENTSEU_NOEXCEPT
```

Returns a mutable reverse iterator to the "reverse end" position

### rend

```cpp
NKENTSEU_CONSTEXPR ConstReverseIterator rend() const NKENTSEU_NOEXCEPT
```

Returns a const reverse iterator to the "reverse end" position

### Empty

```cpp
NKENTSEU_CONSTEXPR bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the array has no element

### Size

```cpp
NKENTSEU_CONSTEXPR SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements in the array

### MaxSize

```cpp
NKENTSEU_CONSTEXPR SizeType MaxSize() const NKENTSEU_NOEXCEPT
```

Returns the maximum possible size (same as Size() for a fixed array)

### empty

```cpp
NKENTSEU_CONSTEXPR bool empty() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Empty() for STL compatibility

### size

```cpp
NKENTSEU_CONSTEXPR SizeType size() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Size() for STL compatibility

### max_size

```cpp
NKENTSEU_CONSTEXPR SizeType max_size() const NKENTSEU_NOEXCEPT
```

Lowercase alias of MaxSize() for STL compatibility

### Fill

```cpp
void Fill(const T &value)
```

Fills all the elements of the array with a given value

### fill

```cpp
void fill(const T &value)
```

Lowercase alias of Fill() for STL compatibility

### Swap

```cpp
void Swap(NkArray &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this array with another one of the same type and size

### swap

```cpp
void swap(NkArray &other) NKENTSEU_NOEXCEPT
```

Lowercase alias of Swap() for STL compatibility

## Member type descriptions

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```



### Reference

```cpp
using Reference = T &
```



### ConstReference

```cpp
using ConstReference = const T &
```



### Pointer

```cpp
using Pointer = T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```



### Iterator

```cpp
using Iterator = T *
```



### ConstIterator

```cpp
using ConstIterator = const T *
```



### ReverseIterator

```cpp
using ReverseIterator = NkReverseIterator<Iterator>
```



### ConstReverseIterator

```cpp
using ConstReverseIterator = NkReverseIterator<ConstIterator>
```



### value_type

```cpp
using value_type = T
```



### size_type

```cpp
using size_type = usize
```



### reference

```cpp
using reference = T &
```



### const_reference

```cpp
using const_reference = const T &
```



### pointer

```cpp
using pointer = T *
```



### const_pointer

```cpp
using const_pointer = const T *
```



### iterator

```cpp
using iterator = T *
```



### const_iterator

```cpp
using const_iterator = const T *
```


