# nkentseu::NkVector

Dynamic array: the main sequential container of the framework.

`#include "NKContainers/Sequential/NkVector.h"`


## Tutorials

- Your first program with NKContainers
- Your first program with NKFileSystem
- Noge: real-time rendering and its settings
- NKContainers: containers, strings and printing
- NKRenderer: colour grading, after the render
- NKFileSystem: paths, files and directories
- The NKContainers examples
- The NKFileSystem examples

## Method descriptions

### NkVector

```cpp
NkVector()
```

Default constructor: empty vector without allocation

### NkVector

```cpp
explicit NkVector(Allocator *allocator)
```

Constructor with a custom allocator

### NkVector

```cpp
explicit NkVector(SizeType count)
```

Constructor with an initial size: value-initialized elements

### NkVector

```cpp
NkVector(SizeType count, const T &value)
```

Constructor with a size and a fill value

### NkVector

```cpp
NkVector(NkInitializerList<T> init)
```

Constructor from NkInitializerList: {a, b, c} syntax

### NkVector

```cpp
NkVector(std::initializer_list<T> init)
```

Constructor from std::initializer_list: STL interop

### NkVector

```cpp
NkVector(const T &value)
```

Constructor from a single value: vector of size 1

### NkVector

```cpp
NkVector(const NkVector &other)
```

Copy constructor: deep duplication of a vector

### NkVector

```cpp
NkVector(NkVector &&other) NKENTSEU_NOEXCEPT
```

Move constructor: efficient transfer of ownership

### ~NkVector

```cpp
~NkVector()
```

Destructor: clean release of the resources

### Reverse

```cpp
void Reverse()
```

Reverses the order of the elements in the vector in place

### Assign

```cpp
void Assign(const T &value, SizeType count)
```

Replaces the content with 'count' copies of 'value'

### Assign

```cpp
void Assign(const T *values, SizeType count)
```

Replaces the content by copying a raw array

### Assign

```cpp
void Assign(NkInitializerList<T> init)
```

Replaces the content from a NkInitializerList

### Assign

```cpp
void Assign(const NkVector &other)
```

Replaces the content by copying another vector

### operator=

```cpp
NkVector &operator=(const NkVector &other)
```

Copy assignment operator: v1 = v2 syntax

### operator=

```cpp
NkVector &operator=(NkVector &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator: efficient transfer

### operator=

```cpp
NkVector &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkVector &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

### At

```cpp
Reference At(SizeType index)
```

Checked access to an element by index: mutable version

### At

```cpp
ConstReference At(SizeType index) const
```

Checked access to an element by index: constant version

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

### Data

```cpp
Pointer Data() NKENTSEU_NOEXCEPT
```

Access to the underlying raw pointer: mutable version

### Data

```cpp
ConstPointer Data() const NKENTSEU_NOEXCEPT
```

Access to the underlying raw pointer: constant version

### Begin

```cpp
Iterator Begin() NKENTSEU_NOEXCEPT
```

Mutable iterator to the beginning of the vector

### Begin

```cpp
ConstIterator Begin() const NKENTSEU_NOEXCEPT
```

Constant iterator to the beginning of the vector

### CBegin

```cpp
ConstIterator CBegin() const NKENTSEU_NOEXCEPT
```

Explicit constant iterator to the beginning (STL compatibility)

### End

```cpp
Iterator End() NKENTSEU_NOEXCEPT
```

Mutable iterator to the end of the vector (one-past-last)

### End

```cpp
ConstIterator End() const NKENTSEU_NOEXCEPT
```

Constant iterator to the end of the vector (one-past-last)

### CEnd

```cpp
ConstIterator CEnd() const NKENTSEU_NOEXCEPT
```

Explicit constant iterator to the end (STL compatibility)

### RBegin

```cpp
ReverseIterator RBegin() NKENTSEU_NOEXCEPT
```

Mutable reverse iterator to the last element

### RBegin

```cpp
ConstReverseIterator RBegin() const NKENTSEU_NOEXCEPT
```

Constant reverse iterator to the last element

### CRBegin

```cpp
ConstReverseIterator CRBegin() const NKENTSEU_NOEXCEPT
```

Explicit constant reverse iterator (STL compatibility)

### REnd

```cpp
ReverseIterator REnd() NKENTSEU_NOEXCEPT
```

Mutable reverse iterator to before the first element

### REnd

```cpp
ConstReverseIterator REnd() const NKENTSEU_NOEXCEPT
```

Constant reverse iterator to before the first element

### CREnd

```cpp
ConstReverseIterator CREnd() const NKENTSEU_NOEXCEPT
```

Explicit constant reverse iterator (STL compatibility)

### begin

```cpp
Iterator begin() NKENTSEU_NOEXCEPT
```

Alias of Begin() for range-based for compatibility

### begin

```cpp
ConstIterator begin() const NKENTSEU_NOEXCEPT
```

Alias of Begin() const for const range-based for compatibility

### cbegin

```cpp
ConstIterator cbegin() const NKENTSEU_NOEXCEPT
```

Alias of CBegin() for STL cbegin() compatibility

### end

```cpp
Iterator end() NKENTSEU_NOEXCEPT
```

Alias of End() for range-based for compatibility

### end

```cpp
ConstIterator end() const NKENTSEU_NOEXCEPT
```

Alias of End() const for const range-based for compatibility

### cend

```cpp
ConstIterator cend() const NKENTSEU_NOEXCEPT
```

Alias of CEnd() for STL cend() compatibility

### rbegin

```cpp
ReverseIterator rbegin() NKENTSEU_NOEXCEPT
```

Alias of RBegin() for STL rbegin() compatibility

### rbegin

```cpp
ConstReverseIterator rbegin() const NKENTSEU_NOEXCEPT
```

Alias of RBegin() const for STL rbegin() const compatibility

### crbegin

```cpp
ConstReverseIterator crbegin() const NKENTSEU_NOEXCEPT
```

Alias of CRBegin() for STL crbegin() compatibility

### rend

```cpp
ReverseIterator rend() NKENTSEU_NOEXCEPT
```

Alias of REnd() for STL rend() compatibility

### rend

```cpp
ConstReverseIterator rend() const NKENTSEU_NOEXCEPT
```

Alias of REnd() const for STL rend() const compatibility

### crend

```cpp
ConstReverseIterator crend() const NKENTSEU_NOEXCEPT
```

Alias of CREnd() for STL crend() compatibility

### IsEmpty

```cpp
bool IsEmpty() const NKENTSEU_NOEXCEPT
```

Checks whether the vector is empty: PascalCase style

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Checks whether the vector is empty: alias of IsEmpty()

### empty

```cpp
bool empty() const NKENTSEU_NOEXCEPT
```

Checks whether the vector is empty: STL empty() compatibility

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

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Returns the current capacity of the allocated buffer

### capacity

```cpp
SizeType capacity() const NKENTSEU_NOEXCEPT
```

Returns the capacity: alias of Capacity() for STL compatibility

### MaxSize

```cpp
SizeType MaxSize() const NKENTSEU_NOEXCEPT
```

Returns the theoretical maximum representable size

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Reserves capacity to avoid future reallocations

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Reduces the capacity to match the size exactly

### Clear

```cpp
void Clear() NKENTSEU_NOEXCEPT
```

Destroys all the elements and sets the size to zero

### PushBack

```cpp
void PushBack(const T &value)
```

Adds a copy of the element at the end of the vector

### PushBack

```cpp
void PushBack(T &&value)
```

Adds an element by move at the end of the vector

### EmplaceBack

```cpp
template <typename... Args> void EmplaceBack(Args &&...args)
```

Builds an element in place at the end of the vector

### PopBack

```cpp
void PopBack()
```

Removes the last element of the vector

### Resize

```cpp
void Resize(SizeType newSize)
```

Resizes the vector with value-initialization of the new elements

### Resize

```cpp
void Resize(SizeType newSize, const T &value)
```

Resizes the vector by copying a fill value

### Swap

```cpp
void Swap(NkVector &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this vector with another one in O(1)

### Insert

```cpp
Iterator Insert(ConstIterator pos, const T &value)
```

Inserts a copy of an element at a given position

### Erase

```cpp
Iterator Erase(ConstIterator pos)
```

Removes an element at a given position

### Erase

```cpp
Iterator Erase(ConstIterator first, ConstIterator last)
```

Removes a range of elements [first, last)

### RemoveAt

```cpp
Iterator RemoveAt(SizeType pos)
```



### RemoveAt

```cpp
Iterator RemoveAt(SizeType pos, SizeType count)
```



### Find

```cpp
Iterator Find(const T &value)
```



### Find

```cpp
ConstIterator Find(const T &value) const
```



### IndexOf

```cpp
SizeType IndexOf(const T &value) const
```



### Contains

```cpp
bool Contains(const T &value) const
```



## Member type descriptions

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

### DifferenceType

```cpp
using DifferenceType = nkentseu::ptrdiff
```

Type used for the differences between iterators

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
using Iterator = T *
```

Type of mutable iterator (raw pointer for performance)

### ConstIterator

```cpp
using ConstIterator = const T *
```

Type of constant iterator (constant pointer)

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
