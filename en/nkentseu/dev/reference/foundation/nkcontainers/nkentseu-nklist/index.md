# nkentseu::NkList

Singly linked list: a sequential container with fast insertion and removal.

`#include "NKContainers/Sequential/NkList.h"`


## Tutorials

- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkList

```cpp
explicit NkList(Allocator *allocator = nullptr)
```

Default constructor: empty list without allocation

### NkList

```cpp
NkList(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList: {a, b, c} syntax

### NkList

```cpp
NkList(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list: STL interop

### NkList

```cpp
NkList(const NkList &other)
```

Copy constructor: deep duplication of a list

### NkList

```cpp
NkList(NkList &&other) NKENTSEU_NOEXCEPT
```

Move constructor: efficient transfer of ownership

### ~NkList

```cpp
~NkList()
```

Destructor: clean release of all the nodes

### operator=

```cpp
NkList &operator=(const NkList &other)
```

Copy assignment operator: list1 = list2 syntax

### operator=

```cpp
NkList &operator=(NkList &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator: efficient transfer

### operator=

```cpp
NkList &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkList &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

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

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Checks whether the list is empty

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently stored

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

### PushFront

```cpp
void PushFront(T &&value)
```

Adds an element by move at the beginning of the list

### PopFront

```cpp
void PopFront()
```

Removes the first element of the list

### PushBack

```cpp
void PushBack(const T &value)
```

Adds a copy of the element at the end of the list

### PushBack

```cpp
void PushBack(T &&value)
```

Adds an element by move at the end of the list

### Reverse

```cpp
void Reverse()
```

Reverses the order of the nodes in the list in place

### Swap

```cpp
void Swap(NkList &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this list with another one in O(1)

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

### Iterator

```cpp
class Iterator
```

Mutable iterator for one-direction traversal of the list

### ConstIterator

```cpp
class ConstIterator
```

Constant iterator for read-only one-direction traversal
