# nkentseu::NkMap

Template class implementing an ordered map using a Red-Black tree

`#include "NKContainers/Associative/NkMap.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkMap

```cpp
explicit NkMap(Allocator *allocator = nullptr)
```

Default constructor with an optional allocator

### NkMap

```cpp
NkMap(NkInitializerList<ValueType> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkMap

```cpp
NkMap(std::initializer_list<ValueType> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### NkMap

```cpp
NkMap(const NkMap &other)
```

Copy constructor for deep duplication of the Map

### NkMap

```cpp
NkMap(NkMap &&other) NKENTSEU_NOEXCEPT
```

Move constructor for efficient transfer of resources

### ~NkMap

```cpp
~NkMap()
```

Destructor that frees all the nodes and the structure of the tree

### operator=

```cpp
NkMap &operator=(const NkMap &other)
```

Copy assignment operator with self-assignment handling

### operator=

```cpp
NkMap &operator=(NkMap &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with transfer of resources

### operator=

```cpp
NkMap &operator=(NkInitializerList<ValueType> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkMap &operator=(std::initializer_list<ValueType> init)
```

Assignment operator from std::initializer_list

### begin

```cpp
Iterator begin()
```

Returns a mutable iterator to the first element (minimum key)

### begin

```cpp
ConstIterator begin() const
```

Returns a const iterator to the first element (minimum key)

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

### Begin

```cpp
Iterator Begin()
```

Uppercase alias of begin() for compatibility with the internal conventions

### Begin

```cpp
ConstIterator Begin() const
```

Uppercase const alias of begin() for internal compatibility

### End

```cpp
Iterator End()
```

Uppercase alias of end() for compatibility with the internal conventions

### End

```cpp
ConstIterator End() const
```

Uppercase const alias of end() for internal compatibility

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the Map has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements stored in the Map

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the memory of the nodes

### Insert

```cpp
void Insert(const Key &key, const Value &value)
```

Inserts or updates a key-value pair in the ordered Map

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

### Contains

```cpp
bool Contains(const Key &key) const
```

Tests the presence of a key in the Map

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

### FindIterator

```cpp
Iterator FindIterator(const Key &key)
```

Looks for a key and returns a mutable iterator to the element

### FindIterator

```cpp
ConstIterator FindIterator(const Key &key) const
```

Looks for a key and returns a const iterator to the element

### At

```cpp
Value &At(const Key &key)
```

Gets a value by key with an assertion on its presence

### At

```cpp
const Value &At(const Key &key) const
```

Gets a value by key for reading, with an assertion on its presence

### TryGet

```cpp
bool TryGet(const Key &key, Value &outValue) const
```

Tries to get a value by key with optional semantics

### InsertOrAssign

```cpp
bool InsertOrAssign(const Key &key, const Value &value)
```

Inserts a new pair or updates an existing one and returns a status

### Erase

```cpp
bool Erase(const Key &key)
```

Removes an element by key if it is present in the Map

### Erase

```cpp
Iterator Erase(Iterator position)
```

Removes an element through an iterator and returns the next iterator

### operator[]

```cpp
Value &operator[](const Key &key)
```

Access operator by key that inserts automatically if the key is missing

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



### Iterator

```cpp
class Iterator
```

Bidirectional iterator to visit the sorted elements of the Map

### ConstIterator

```cpp
using ConstIterator = Iterator
```

Alias for the read-only iterator
