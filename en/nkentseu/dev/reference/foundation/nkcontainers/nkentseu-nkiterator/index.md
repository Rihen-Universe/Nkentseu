# nkentseu::NkIterator

Mutable iterator for NKContainers containers

`#include "NKContainers/Iterators/NkIterator.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### ValueType

```cpp
using ValueType = T
```



### Pointer

```cpp
using Pointer = T *
```



### Reference

```cpp
using Reference = T &
```



### DifferenceType

```cpp
using DifferenceType = nkentseu::ptrdiff
```



### IteratorCategory

```cpp
using IteratorCategory = Category
```



### NkIterator

```cpp
constexpr NkIterator() NKENTSEU_NOEXCEPT
```



### NkIterator

```cpp
explicit constexpr NkIterator(Pointer ptr) NKENTSEU_NOEXCEPT
```



### operator*

```cpp
[[nodiscard]] Reference operator*() const NKENTSEU_NOEXCEPT
```



### operator->

```cpp
[[nodiscard]] Pointer operator->() const NKENTSEU_NOEXCEPT
```



### operator++

```cpp
NkIterator &operator++() NKENTSEU_NOEXCEPT
```



### operator++

```cpp
[[nodiscard]] NkIterator operator++(int) NKENTSEU_NOEXCEPT
```



### operator--

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkBidirectionalIteratorTag, C)) *> NkIterator &operator--() NKENTSEU_NOEXCEPT
```



### operator--

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkBidirectionalIteratorTag, C)) *> [[nodiscard]] NkIterator operator--(int) NKENTSEU_NOEXCEPT
```



### operator+

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] NkIterator operator+(DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator-

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] NkIterator operator-(DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator+=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> NkIterator &operator+=(DifferenceType offset) NKENTSEU_NOEXCEPT
```



### operator-=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> NkIterator &operator-=(DifferenceType offset) NKENTSEU_NOEXCEPT
```



### operator[]

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] Reference operator[](DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator-

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] DifferenceType operator-(const NkIterator &other) const NKENTSEU_NOEXCEPT
```



### operator==

```cpp
[[nodiscard]] bool operator==(const NkIterator &other) const NKENTSEU_NOEXCEPT
```



### operator!=

```cpp
[[nodiscard]] bool operator!=(const NkIterator &other) const NKENTSEU_NOEXCEPT
```



### operator==

```cpp
[[nodiscard]] bool operator==(std::nullptr_t) const NKENTSEU_NOEXCEPT
```



### operator!=

```cpp
[[nodiscard]] bool operator!=(std::nullptr_t) const NKENTSEU_NOEXCEPT
```



### operator<

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator<(const NkIterator &other) const NKENTSEU_NOEXCEPT
```



### operator<=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator<=(const NkIterator &other) const NKENTSEU_NOEXCEPT
```



### operator>

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator>(const NkIterator &other) const NKENTSEU_NOEXCEPT
```



### operator>=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator>=(const NkIterator &other) const NKENTSEU_NOEXCEPT
```


