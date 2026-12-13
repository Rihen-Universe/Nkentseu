# nkentseu::NkReverseIterator

Adaptateur pour itérer en sens inverse

`#include "NKContainers/Iterators/NkIterator.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### Traits

```cpp
using Traits = NkIteratorTraits<Iterator>
```



### ValueType

```cpp
using ValueType = typename Traits::ValueType
```



### Pointer

```cpp
using Pointer = typename Traits::Pointer
```



### Reference

```cpp
using Reference = typename Traits::Reference
```



### DifferenceType

```cpp
using DifferenceType = typename Traits::DifferenceType
```



### IteratorCategory

```cpp
using IteratorCategory = typename Traits::IteratorCategory
```



### NkReverseIterator

```cpp
constexpr NkReverseIterator() NKENTSEU_NOEXCEPT
```



### NkReverseIterator

```cpp
explicit constexpr NkReverseIterator(Iterator it) NKENTSEU_NOEXCEPT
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
NkReverseIterator &operator++() NKENTSEU_NOEXCEPT
```



### operator++

```cpp
[[nodiscard]] NkReverseIterator operator++(int) NKENTSEU_NOEXCEPT
```



### operator--

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkBidirectionalIteratorTag, C)) *> NkReverseIterator &operator--() NKENTSEU_NOEXCEPT
```



### operator--

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkBidirectionalIteratorTag, C)) *> [[nodiscard]] NkReverseIterator operator--(int) NKENTSEU_NOEXCEPT
```



### operator+

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] NkReverseIterator operator+(DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator-

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] NkReverseIterator operator-(DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator+=

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> NkReverseIterator & operator+=(DifferenceType offset) NKENTSEU_NOEXCEPT
```



### operator-=

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> NkReverseIterator & operator-=(DifferenceType offset) NKENTSEU_NOEXCEPT
```



### operator[]

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] Reference operator[](DifferenceType offset) const NKENTSEU_NOEXCEPT
```



### operator-

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] DifferenceType operator-(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```



### operator==

```cpp
[[nodiscard]] bool operator==(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```



### operator!=

```cpp
[[nodiscard]] bool operator!=(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```



### operator<

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator<(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```



### operator<=

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator<=(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```



### operator>

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator>(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```



### operator>=

```cpp
template <typename C = IteratorCategory, NK_ENABLE_IF_T(NK_IS_BASE_OF_V(NkRandomAccessIteratorTag, C)) *> [[nodiscard]] bool operator>=(const NkReverseIterator &other) const NKENTSEU_NOEXCEPT
```


