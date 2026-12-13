# nkentseu::NkConstIterator

Itérateur constant pour conteneurs NKContainers

`#include "NKContainers/Iterators/NkIterator.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ValueType

```cpp
using ValueType = T
```



### Pointer

```cpp
using Pointer = const T *
```



### Reference

```cpp
using Reference = const T &
```



### DifferenceType

```cpp
using DifferenceType = nkentseu::ptrdiff
```



### IteratorCategory

```cpp
using IteratorCategory = Category
```



### NkConstIterator

```cpp
constexpr NkConstIterator() NKENTSEU_NOEXCEPT
```



### NkConstIterator

```cpp
explicit constexpr NkConstIterator(Pointer ptr) NKENTSEU_NOEXCEPT
```



### NkConstIterator

```cpp
template <typename U = T, NK_ENABLE_IF_T(!NK_IS_CONST_V(U)) *> constexpr NkConstIterator(const NkIterator<U, Category> &other) NKENTSEU_NOEXCEPT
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
NkConstIterator &operator++() NKENTSEU_NOEXCEPT
```



### operator++

```cpp
[[nodiscard]] NkConstIterator operator++(int) NKENTSEU_NOEXCEPT
```



### operator--

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkBidirectionalIteratorTag, C)) *> NkConstIterator &operator--() NKENTSEU_NOEXCEPT
```



### operator--

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkBidirectionalIteratorTag, C)) *> [[nodiscard]] NkConstIterator operator--(int) NKENTSEU_NOEXCEPT
```



### operator+

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] NkConstIterator operator+(DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator-

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] NkConstIterator operator-(DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator+=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> NkConstIterator &operator+=(DifferenceType offset) NKENTSEU_NOEXCEPT
```



### operator-=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> NkConstIterator &operator-=(DifferenceType offset) NKENTSEU_NOEXCEPT
```



### operator[]

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] Reference operator[](DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator-

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] DifferenceType operator-(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
```



### operator==

```cpp
[[nodiscard]] bool operator==(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
```



### operator!=

```cpp
[[nodiscard]] bool operator!=(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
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
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator<(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
```



### operator<=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator<=(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
```



### operator>

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator>(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
```



### operator>=

```cpp
template <typename C = Category, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator>=(const NkConstIterator &other) const NKENTSEU_NOEXCEPT
```



### operator==

```cpp
[[nodiscard]] bool operator==(const NkIterator<T, Category> &other) const NKENTSEU_NOEXCEPT
```



### operator!=

```cpp
[[nodiscard]] bool operator!=(const NkIterator<T, Category> &other) const NKENTSEU_NOEXCEPT
```


