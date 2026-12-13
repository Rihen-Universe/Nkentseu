# nkentseu::NkDeque

Double-ended queue: a sequential container with O(1) random access.

`#include "NKContainers/Sequential/NkDeque.h"`


## Tutorials

- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkDeque

```cpp
explicit NkDeque(Allocator *allocator = nullptr)
```

Default constructor: empty deque without allocation

### NkDeque

```cpp
NkDeque(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList: {a, b, c} syntax

### NkDeque

```cpp
NkDeque(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list: STL interop

### NkDeque

```cpp
NkDeque(const NkDeque &other)
```

Copy constructor: deep duplication of a deque

### NkDeque

```cpp
NkDeque(NkDeque &&other) NKENTSEU_NOEXCEPT
```

Move constructor: efficient transfer of ownership

### ~NkDeque

```cpp
~NkDeque()
```

Destructor: clean release of all the chunks

### operator=

```cpp
NkDeque &operator=(const NkDeque &other)
```

Copy assignment operator: deque1 = deque2 syntax

### operator=

```cpp
NkDeque &operator=(NkDeque &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator: efficient transfer

### operator=

```cpp
NkDeque &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkDeque &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

### operator[]

```cpp
Reference operator[](SizeType index)
```

Unchecked access to an element by index: mutable version

### operator[]

```cpp
ConstReference operator[](SizeType index) const
```

Unchecked access to an element by index: constant version

### Front

```cpp
Reference Front()
```

Access to the first element: mutable version

### Front

```cpp
ConstReference Front() const
```

Access to the first element: constant version

### Back

```cpp
Reference Back()
```

Access to the last element: mutable version

### Back

```cpp
ConstReference Back() const
```

Access to the last element: constant version

### begin

```cpp
Iterator begin()
```

Mutable iterator to the beginning of the deque

### begin

```cpp
ConstIterator begin() const
```

Constant iterator to the beginning of the deque

### end

```cpp
Iterator end()
```

Mutable iterator to the end of the deque (one-past-last)

### end

```cpp
ConstIterator end() const
```

Constant iterator to the end of the deque (one-past-last)

### rbegin

```cpp
ReverseIterator rbegin()
```

Mutable reverse iterator to the last element

### rbegin

```cpp
ConstReverseIterator rbegin() const
```

Constant reverse iterator to the last element

### rend

```cpp
ReverseIterator rend()
```

Mutable reverse iterator to before the first element

### rend

```cpp
ConstReverseIterator rend() const
```

Constant reverse iterator to before the first element

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Checks whether the deque is empty

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently stored

### Clear

```cpp
void Clear()
```

Destroys all the elements and puts the deque back to the empty state

### PushBack

```cpp
void PushBack(const T &value)
```

Adds a copy of the element at the end of the deque

### PushFront

```cpp
void PushFront(const T &value)
```

Adds a copy of the element at the beginning of the deque

### EmplaceBack

```cpp
template <typename... Args> T &EmplaceBack(Args &&...args)
```

Builds an element IN PLACE at the end of the deque

### EmplaceFront

```cpp
template <typename... Args> T &EmplaceFront(Args &&...args)
```

Builds an element IN PLACE at the beginning of the deque

### PushBack

```cpp
void PushBack(T &&value)
```

Adds an element at the end by MOVING it

### PushFront

```cpp
void PushFront(T &&value)
```

Adds an element at the beginning by MOVING it

### PopBack

```cpp
void PopBack()
```

Removes the last element of the deque

### PopFront

```cpp
void PopFront()
```

Removes the first element of the deque

## Member type descriptions

### ValueType

```cpp
using ValueType = T
```

Type of the values stored in the container

### SizeType

```cpp
using SizeType = nk_size
```

Type used to represent sizes and indexes

### Reference

```cpp
using Reference = T &
```

Type of mutable reference to the elements

### ConstReference

```cpp
using ConstReference = const T &
```

Type of constant reference to the elements

### Pointer

```cpp
using Pointer = T *
```

Type of mutable pointer to the elements

### ConstPointer

```cpp
using ConstPointer = const T *
```

Type of constant pointer to the elements

### Iterator

```cpp
class Iterator
```

Mutable iterator for random-access traversal of the deque

### ConstIterator

```cpp
class ConstIterator
```

Constant iterator for read-only random-access traversal

### ReverseIterator

```cpp
using ReverseIterator = NkReverseIterator<Iterator>
```

Type of mutable reverse iterator

### ConstReverseIterator

```cpp
using ConstReverseIterator = NkReverseIterator<ConstIterator>
```

Type of constant reverse iterator
