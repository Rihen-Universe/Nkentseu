# NkIterator.h

`#include "NKContainers/Iterators/NkIterator.h"`

## Types

- [nkentseu::NkInputIteratorTag](../nkentseu-nkinputiteratortag/index.md)
- [nkentseu::NkOutputIteratorTag](../nkentseu-nkoutputiteratortag/index.md)
- [nkentseu::NkForwardIteratorTag](../nkentseu-nkforwarditeratortag/index.md)
- [nkentseu::NkBidirectionalIteratorTag](../nkentseu-nkbidirectionaliteratortag/index.md)
- [nkentseu::NkRandomAccessIteratorTag](../nkentseu-nkrandomaccessiteratortag/index.md)
- [nkentseu::NkIteratorTraits](../nkentseu-nkiteratortraits/index.md)
- [nkentseu::NkIterator](../nkentseu-nkiterator/index.md)
- [nkentseu::NkConstIterator](../nkentseu-nkconstiterator/index.md)
- [nkentseu::NkReverseIterator](../nkentseu-nkreverseiterator/index.md)
- [nkentseu::NkIsIterator](../nkentseu-nkisiterator/index.md)

## Functions

### GetBegin

```cpp
template <typename T, nk_size N> NkIterator<T> GetBegin(T (&array)[N]) NKENTSEU_NOEXCEPT
```

Gets the begin iterator of an array

### GetEnd

```cpp
template <typename T, nk_size N> NkIterator<T> GetEnd(T (&array)[N]) NKENTSEU_NOEXCEPT
```

Gets the end iterator of an array

### GetBegin

```cpp
template <typename Container> auto GetBegin(Container &container) NKENTSEU_NOEXCEPT -> decltype(container.Begin())
```

Gets the begin iterator of a container

### GetEnd

```cpp
template <typename Container> auto GetEnd(Container &container) NKENTSEU_NOEXCEPT -> decltype(container.End())
```

Gets the end iterator of a container

### GetBegin

```cpp
template <typename Container> auto GetBegin(const Container &container) NKENTSEU_NOEXCEPT -> decltype(container.Begin())
```

Const version of GetBegin

### GetEnd

```cpp
template <typename Container> auto GetEnd(const Container &container) NKENTSEU_NOEXCEPT -> decltype(container.End())
```

Const version of GetEnd

### NkAdvance

```cpp
template <typename Iterator> void NkAdvance(Iterator &it, typename NkIteratorTraits<Iterator>::DifferenceType n) NKENTSEU_NOEXCEPT
```

Moves an iterator forward by n positions

### NkDistance

```cpp
template <typename Iterator> typename NkIteratorTraits<Iterator>::DifferenceType NkDistance(Iterator first, Iterator last) NKENTSEU_NOEXCEPT
```

Computes the distance between two iterators

### NkNext

```cpp
template <typename Iterator> Iterator NkNext(Iterator it, typename NkIteratorTraits<Iterator>::DifferenceType n = 1) NKENTSEU_NOEXCEPT
```

Returns an iterator moved forward by n positions (without changing the original)

### NkPrev

```cpp
template <typename Iterator> Iterator NkPrev(Iterator it, typename NkIteratorTraits<Iterator>::DifferenceType n = 1) NKENTSEU_NOEXCEPT
```

Returns an iterator moved back by n positions

### NkForeach

```cpp
template <typename Iterator, typename Operation> void NkForeach(Iterator begin, Iterator end, Operation op) NKENTSEU_NOEXCEPT
```

Applies an operation to each element of a range

### NkForeach

```cpp
template <typename Container, typename Operation> void NkForeach(const Container &container, Operation op) NKENTSEU_NOEXCEPT
```

Applies an operation to each element of a container

### NkForeachIndexed

```cpp
template <typename Iterator, typename Operation> void NkForeachIndexed(Iterator begin, Iterator end, Operation op)
```

Applies an operation with an index to each element

### NkForeachWithBreak

```cpp
template <typename Iterator, typename Operation, typename BreakCondition> void NkForeachWithBreak(Iterator begin, Iterator end, Operation op, BreakCondition breakCond)
```

Traversal with a custom stop condition

### NkWhileach

```cpp
template <typename Iterator, typename Condition, typename Operation> void NkWhileach(Iterator begin, Iterator end, Condition cond, Operation op) NKENTSEU_NOEXCEPT
```

Traversal while a condition is true

### NkWhileach

```cpp
template <typename Container, typename Condition, typename Operation> void NkWhileach(const Container &container, Condition cond, Operation op) NKENTSEU_NOEXCEPT
```

Container version of NkWhileach

## Variables

### NkIsIterator_v

```cpp
template <typename T> inline constexpr nk_bool NkIsIterator_v = NkIsIterator<T>::value
```

Constexpr variable template for NkIsIterator

## Macros

### NKENTSEU_CONTAINERS_NARG

```cpp
#define NKENTSEU_CONTAINERS_NARG(...)
```



### NKENTSEU_CONTAINERS_NARG_

```cpp
#define NKENTSEU_CONTAINERS_NARG_(_1, _2, _3, _4, _5, _6, _7, _8, N, ...)
```



### NKENTSEU_CONTAINERS_SELECT

```cpp
#define NKENTSEU_CONTAINERS_SELECT(_1, _2, _3, NAME, ...)
```



### NK_FOREACH

```cpp
#define NK_FOREACH(...)
```

NK_FOREACH macro for an intuitive loop over containers

### NKENTSEU_CONTAINERS_FOREACH_2

```cpp
#define NKENTSEU_CONTAINERS_FOREACH_2(container, value)
```



### NKENTSEU_CONTAINERS_FOREACH_3

```cpp
#define NKENTSEU_CONTAINERS_FOREACH_3(container, qualifier, value)
```



### NK_WHILEACH

```cpp
#define NK_WHILEACH(...)
```

NK_WHILEACH macro for a conditional loop

### NKENTSEU_CONTAINERS_WHILEACH_3

```cpp
#define NKENTSEU_CONTAINERS_WHILEACH_3(container, value, condition)
```



### NKENTSEU_CONTAINERS_WHILEACH_4

```cpp
#define NKENTSEU_CONTAINERS_WHILEACH_4(container, qualifier, value, condition)
```



