# nkentseu::NkHashMap

Template class implementing a hash table with separate chaining

`#include "NKContainers/Associative/NkHashMap.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkHashMap

```cpp
explicit NkHashMap(Allocator *allocator = nullptr)
```

Default constructor with an optional allocator

### NkHashMap

```cpp
NkHashMap(NkInitializerList<ValueType> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkHashMap

```cpp
NkHashMap(std::initializer_list<ValueType> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### NkHashMap

```cpp
NkHashMap(const NkHashMap &other)
```

Copy constructor for deep duplication of the HashMap

### NkHashMap

```cpp
NkHashMap(NkHashMap &&other) NKENTSEU_NOEXCEPT
```

Move constructor for efficient transfer of resources

### ~NkHashMap

```cpp
~NkHashMap()
```

Destructor that frees all the nodes and the internal structure

### operator=

```cpp
NkHashMap &operator=(const NkHashMap &other)
```

Copy assignment operator with self-assignment handling

### operator=

```cpp
NkHashMap &operator=(NkHashMap &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with transfer of resources

### operator=

```cpp
NkHashMap &operator=(NkInitializerList<ValueType> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkHashMap &operator=(std::initializer_list<ValueType> init)
```

Assignment operator from std::initializer_list

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the HashMap has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements stored in the HashMap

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

### MaxLoadFactor

```cpp
float MaxLoadFactor() const NKENTSEU_NOEXCEPT
```

Returns the load factor threshold set for the automatic rehash

### SetMaxLoadFactor

```cpp
void SetMaxLoadFactor(float factor)
```

Sets the load factor threshold for the automatic rehash

### Begin

```cpp
Iterator Begin()
```

Returns a mutable iterator to the first valid element

### Begin

```cpp
ConstIterator Begin() const
```

Returns a const iterator to the first valid element

### CBegin

```cpp
ConstIterator CBegin() const
```

Const alias for Begin() following the STL conventions

### End

```cpp
Iterator End()
```

Returns a mutable iterator to the "end" position (sentinel)

### End

```cpp
ConstIterator End() const
```

Returns a const iterator to the "end" position (sentinel)

### CEnd

```cpp
ConstIterator CEnd() const
```

Const alias for End() following the STL conventions

### begin

```cpp
Iterator begin()
```

Lowercase alias of Begin() for range-based for compatibility

### begin

```cpp
ConstIterator begin() const
```

Lowercase const alias of Begin() for range-based for on a const object

### cbegin

```cpp
ConstIterator cbegin() const
```

Lowercase alias of CBegin() for STL compatibility

### end

```cpp
Iterator end()
```

Lowercase alias of End() for range-based for compatibility

### end

```cpp
ConstIterator end() const
```

Lowercase const alias of End() for STL compatibility

### cend

```cpp
ConstIterator cend() const
```

Lowercase alias of CEnd() for STL compatibility

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the memory of the nodes

### Rehash

```cpp
void Rehash(SizeType newBucketCount)
```

Explicitly resizes the hash table with a new number of buckets

### Reserve

```cpp
void Reserve(SizeType elementCount)
```

Reserves capacity for an expected number of elements without a premature rehash

### Swap

```cpp
void Swap(NkHashMap &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this HashMap with another one in constant time

### Insert

```cpp
void Insert(const Key &key, const Value &value)
```

Inserts or updates a key-value pair in the HashMap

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

Removes an element by key if it is present in the HashMap

### Remove

```cpp
bool Remove(const Key &key)
```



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

Tests the presence of a key in the HashMap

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

### TryGet

```cpp
bool TryGet(const Key &key, Value &outValue) const
```

Tries to get a value by key with optional semantics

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

### InsertOrAssign

```cpp
bool InsertOrAssign(const Key &key, const Value &value)
```

Inserts a new pair or updates an existing one and returns a status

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



### MappedType

```cpp
using MappedType = Value
```



### Iterator

```cpp
class Iterator
```

Mutable iterator to visit the elements of the HashMap

### ConstIterator

```cpp
class ConstIterator
```

Read-only iterator to visit the elements of the HashMap
