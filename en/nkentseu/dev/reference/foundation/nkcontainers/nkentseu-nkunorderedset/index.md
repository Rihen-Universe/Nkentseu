# nkentseu::NkUnorderedSet

Template class implementing an unordered set using a hash table

`#include "NKContainers/Associative/NkUnorderedSet.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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
using Reference = const T &
```



### ConstReference

```cpp
using ConstReference = const T &
```



### NkUnorderedSet

```cpp
explicit NkUnorderedSet(Allocator *allocator = nullptr)
```

Default constructor with an optional allocator

### NkUnorderedSet

```cpp
NkUnorderedSet(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkUnorderedSet

```cpp
NkUnorderedSet(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### NkUnorderedSet

```cpp
NkUnorderedSet(const NkUnorderedSet &other)
```

Copy constructor for deep duplication of the UnorderedSet

### NkUnorderedSet

```cpp
NkUnorderedSet(NkUnorderedSet &&other) NKENTSEU_NOEXCEPT
```

Move constructor for efficient transfer of resources

### ~NkUnorderedSet

```cpp
~NkUnorderedSet()
```

Destructor that frees all the nodes and the internal structure

### operator=

```cpp
NkUnorderedSet &operator=(const NkUnorderedSet &other)
```

Copy assignment operator with self-assignment handling

### operator=

```cpp
NkUnorderedSet &operator=(NkUnorderedSet &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with transfer of resources

### operator=

```cpp
NkUnorderedSet &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkUnorderedSet &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the UnorderedSet has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements stored in the UnorderedSet

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the memory of the nodes

### Insert

```cpp
bool Insert(const T &value)
```

Inserts a new element in the UnorderedSet if it is missing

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

### Erase

```cpp
bool Erase(const T &value)
```

Removes an element by value if it is present in the UnorderedSet

### Contains

```cpp
bool Contains(const T &value) const
```

Tests the presence of an element in the UnorderedSet
