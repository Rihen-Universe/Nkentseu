# nkentseu::NkDoubleList

Doubly linked list: a sequential container with O(1) insertion and removal everywhere.

`#include "NKContainers/Sequential/NkDoubleList.h"`


## Tutorials

- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkDoubleList

```cpp
NkDoubleList()
```

Default constructor: empty list without allocation

### NkDoubleList

```cpp
explicit NkDoubleList(Allocator *allocator)
```

Constructor with a custom allocator

### NkDoubleList

```cpp
NkDoubleList(NkInitializerList<T> init)
```

Constructor from NkInitializerList: {a, b, c} syntax

### NkDoubleList

```cpp
NkDoubleList(std::initializer_list<T> init)
```

Constructor from std::initializer_list: STL interop

### NkDoubleList

```cpp
NkDoubleList(const NkDoubleList &other)
```

Copy constructor: deep duplication of a list

### NkDoubleList

```cpp
NkDoubleList(NkDoubleList &&other) NKENTSEU_NOEXCEPT
```

Move constructor: efficient transfer of ownership

### ~NkDoubleList

```cpp
~NkDoubleList()
```

Destructor: clean release of all the nodes

### operator=

```cpp
NkDoubleList &operator=(const NkDoubleList &other)
```

Copy assignment operator: list1 = list2 syntax

### operator=

```cpp
NkDoubleList &operator=(NkDoubleList &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator: efficient transfer

### operator=

```cpp
NkDoubleList &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkDoubleList &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

### begin

```cpp
Iterator begin()
```

Mutable iterator to the beginning of the list

### begin

```cpp
ConstIterator begin() const
```

Constant iterator to the beginning of the list

### cbegin

```cpp
ConstIterator cbegin() const
```

Explicit constant iterator to the beginning (STL compatibility)

### end

```cpp
Iterator end()
```

Mutable iterator to the end of the list (nullptr sentinel)

### end

```cpp
ConstIterator end() const
```

Constant iterator to the end of the list (nullptr sentinel)

### cend

```cpp
ConstIterator cend() const
```

Explicit constant iterator to the end (STL compatibility)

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

### crbegin

```cpp
ConstReverseIterator crbegin() const
```

Explicit constant reverse iterator (STL compatibility)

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

### crend

```cpp
ConstReverseIterator crend() const
```

Explicit constant reverse iterator (STL compatibility)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Checks whether the list is empty: PascalCase style

### empty

```cpp
bool empty() const NKENTSEU_NOEXCEPT
```

Checks whether the list is empty: STL empty() compatibility

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently stored

### size

```cpp
SizeType size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements: alias of Size() for STL compatibility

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

### Clear

```cpp
void Clear()
```

Destroys all the nodes and puts the list back to the empty state

### PushFront

```cpp
void PushFront(const T &value)
```

Adds a copy of the element at the beginning of the list

### PushBack

```cpp
void PushBack(const T &value)
```

Adds a copy of the element at the end of the list

### PushFront

```cpp
void PushFront(T &&value)
```

Adds an element by move at the beginning of the list

### PushBack

```cpp
void PushBack(T &&value)
```

Adds an element by move at the end of the list

### EmplaceFront

```cpp
template <typename... Args> void EmplaceFront(Args &&...args)
```

Builds an element in place at the beginning of the list

### EmplaceBack

```cpp
template <typename... Args> void EmplaceBack(Args &&...args)
```

Builds an element in place at the end of the list

### PopFront

```cpp
void PopFront()
```

Removes the first element of the list

### PopBack

```cpp
void PopBack()
```

Removes the last element of the list

### Insert

```cpp
Iterator Insert(ConstIterator pos, const T &value)
```

Inserts a copy of an element before a given position

### Erase

```cpp
Iterator Erase(ConstIterator pos)
```

Removes an element at a given position

### Reverse

```cpp
void Reverse()
```

Reverses the order of the nodes in the list in place

### Swap

```cpp
void Swap(NkDoubleList &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this list with another one in O(1)

## Member type descriptions

### Iterator

```cpp
class Iterator
```

Mutable iterator for bidirectional traversal of the list

### ConstIterator

```cpp
class ConstIterator
```

Constant iterator for read-only bidirectional traversal

### ValueType

```cpp
using ValueType = T
```

Type of the values stored in the container

### AllocatorType

```cpp
using AllocatorType = Allocator
```

Type of the allocator used for memory management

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
