# nkentseu::NkSet

Template class implementing an ordered set using a Red-Black tree

`#include "NKContainers/Associative/NkSet.h"`


## Tutorials

- Your first program with NKPlatform
- Your first program with NKContainers
- NKPlatform: know what you run on
- NKContainers: containers, strings and printing
- NKPlatform examples
- The NKContainers examples

## Method descriptions

### NkSet

```cpp
explicit NkSet(Allocator *allocator = nullptr)
```

Default constructor with an optional allocator

### NkSet

```cpp
NkSet(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkSet

```cpp
NkSet(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### NkSet

```cpp
NkSet(const NkSet &other)
```

Copy constructor for deep duplication of the Set

### NkSet

```cpp
NkSet(NkSet &&other) NKENTSEU_NOEXCEPT
```

Move constructor for efficient transfer of resources

### ~NkSet

```cpp
~NkSet()
```

Destructor that frees all the nodes and the structure of the tree

### operator=

```cpp
NkSet &operator=(const NkSet &other)
```

Copy assignment operator with self-assignment handling

### operator=

```cpp
NkSet &operator=(NkSet &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with transfer of resources

### operator=

```cpp
NkSet &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkSet &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

### begin

```cpp
Iterator begin()
```

Returns a mutable iterator to the first element (minimum value)

### begin

```cpp
ConstIterator begin() const
```

Returns a const iterator to the first element (minimum value)

### end

```cpp
Iterator end()
```

Returns a mutable iterator to the "end" position (sentinel)

### end

```cpp
ConstIterator end() const
```

Returns a const iterator to the "end" position (sentinel)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the Set has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements stored in the Set

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the memory of the nodes

### Insert

```cpp
bool Insert(const T &value)
```

Inserts a new element in the ordered Set if it is missing

### Insert

```cpp
bool Insert(T &&value)
```

Inserts an element by MOVING it into the set

### Emplace

```cpp
template <typename... Args> bool Emplace(Args &&...args)
```

Builds the element IN PLACE in the node, without copy or move

### Contains

```cpp
bool Contains(const T &value) const
```

Tests the presence of an element in the Set

### Find

```cpp
Iterator Find(const T &value)
```

Looks for an element and returns a mutable iterator to it

### Erase

```cpp
bool Erase(const T &value)
```

Removes an element by value if it is present in the Set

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



### Iterator

```cpp
class Iterator
```

Bidirectional iterator to visit the sorted elements of the Set

### ConstIterator

```cpp
using ConstIterator = Iterator
```

Alias for the read-only iterator
