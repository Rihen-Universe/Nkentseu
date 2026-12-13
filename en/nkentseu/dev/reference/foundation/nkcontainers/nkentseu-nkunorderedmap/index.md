# nkentseu::NkUnorderedMap

Template class implementing an unordered hash table with separate chaining

`#include "NKContainers/Associative/NkUnorderedMap.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkUnorderedMap

```cpp
explicit NkUnorderedMap(Allocator *allocator = nullptr)
```

Default constructor with an optional allocator

### NkUnorderedMap

```cpp
NkUnorderedMap(NkInitializerList<ValueType> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkUnorderedMap

```cpp
NkUnorderedMap(std::initializer_list<ValueType> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### NkUnorderedMap

```cpp
NkUnorderedMap(const NkUnorderedMap &other)
```

Copy constructor for deep duplication of the UnorderedMap

### NkUnorderedMap

```cpp
NkUnorderedMap(NkUnorderedMap &&other) NKENTSEU_NOEXCEPT
```

Move constructor for efficient transfer of resources

### ~NkUnorderedMap

```cpp
~NkUnorderedMap()
```

Destructor that frees all the nodes and the internal structure

### operator=

```cpp
NkUnorderedMap &operator=(const NkUnorderedMap &other)
```

Copy assignment operator with self-assignment handling

### operator=

```cpp
NkUnorderedMap &operator=(NkUnorderedMap &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with transfer of resources

### operator=

```cpp
NkUnorderedMap &operator=(NkInitializerList<ValueType> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkUnorderedMap &operator=(std::initializer_list<ValueType> init)
```

Assignment operator from std::initializer_list

### Rehash

```cpp
void Rehash(SizeType newBucketCount)
```

Explicitly resizes the hash table with a new number of buckets

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the UnorderedMap has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements stored in the UnorderedMap

### empty

```cpp
bool empty() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Empty() for STL compatibility

### size

```cpp
SizeType size() const NKENTSEU_NOEXCEPT
```

Lowercase alias of Size() for STL compatibility

### BucketCount

```cpp
SizeType BucketCount() const NKENTSEU_NOEXCEPT
```

Returns the total number of buckets allocated in the table

### LoadFactor

```cpp
float LoadFactor() const NKENTSEU_NOEXCEPT
```

Computes the current load factor of the hash table

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the memory of the nodes

### Insert

```cpp
void Insert(const Key &key, const Value &value)
```

Inserts or updates a key-value pair in the UnorderedMap

### Insert

```cpp
void Insert(const Key &key, Value &&value)
```

Inserts or updates a key-value pair by MOVING the value

### Emplace

```cpp
template <typename... Args> bool Emplace(const Key &key, Args &&...args)
```

Builds the value IN PLACE in the node, without copy or move

### Erase

```cpp
bool Erase(const Key &key)
```

Removes an element by key if it is present in the UnorderedMap

### Find

```cpp
Value *Find(const Key &key)
```

Looks for a value by key and returns a modifiable pointer

### Find

```cpp
const Value *Find(const Key &key) const
```

Looks for a value by key and returns a read-only pointer

### Contains

```cpp
bool Contains(const Key &key) const
```

Tests the presence of a key in the UnorderedMap

### operator[]

```cpp
Value &operator[](const Key &key)
```

Access operator by key that inserts automatically if the key is missing

### ForEach

```cpp
template <typename Fn> void ForEach(Fn &&fn)
```

Applies a function to each key-value pair of the map (mutable version)

### ForEach

```cpp
template <typename Fn> void ForEach(Fn &&fn) const
```

Applies a function to each key-value pair of the map (const version)

### Begin

```cpp
Iterator Begin()
```

Returns a mutable iterator to the first element (NKEngine convention)

### End

```cpp
Iterator End()
```

Returns a mutable iterator to the "end" position (NKEngine convention)

### Begin

```cpp
ConstIterator Begin() const
```

Returns a const iterator to the first element (NKEngine convention)

### End

```cpp
ConstIterator End() const
```

Returns a const iterator to the "end" position (NKEngine convention)

### CBegin

```cpp
ConstIterator CBegin() const
```

Const alias for Begin() (NKEngine convention)

### CEnd

```cpp
ConstIterator CEnd() const
```

Const alias for End() (NKEngine convention)

### begin

```cpp
Iterator begin()
```

Lowercase alias of Begin() for range-based for compatibility (C++11)

### end

```cpp
Iterator end()
```

Lowercase alias of End() for range-based for compatibility (C++11)

### begin

```cpp
ConstIterator begin() const
```

Lowercase const alias of Begin() for range-based for on a const object

### end

```cpp
ConstIterator end() const
```

Lowercase const alias of End() for range-based for on a const object

### cbegin

```cpp
ConstIterator cbegin() const
```

Lowercase alias of CBegin() for STL compatibility

### cend

```cpp
ConstIterator cend() const
```

Lowercase alias of CEnd() for STL compatibility

## Member type descriptions

### KeyType

```cpp
using KeyType = Key
```



### MappedType

```cpp
using MappedType = Value
```



### ValueType

```cpp
using ValueType = NkPair<const Key, Value>
```



### SizeType

```cpp
using SizeType = usize
```



### Reference

```cpp
using Reference = ValueType &
```



### ConstReference

```cpp
using ConstReference = const ValueType &
```


