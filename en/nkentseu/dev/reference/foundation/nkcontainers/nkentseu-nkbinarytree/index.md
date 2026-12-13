# nkentseu::NkBinaryTree

Template class representing a generic binary search tree

`#include "NKContainers/Associative/NkBinaryTree.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkBinaryTree

```cpp
explicit NkBinaryTree(Allocator *allocator = nullptr)
```

Default constructor with an optional allocator

### NkBinaryTree

```cpp
NkBinaryTree(const NkBinaryTree &other)
```

Copy constructor for value semantics

### ~NkBinaryTree

```cpp
~NkBinaryTree()
```

Destructor that frees all the allocated resources

### operator=

```cpp
NkBinaryTree &operator=(const NkBinaryTree &other)
```

Copy assignment operator with self-assignment handling

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the tree has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the total number of stored elements

### Height

```cpp
usize Height() const
```

Computes the maximum height of the tree

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the associated memory

### Insert

```cpp
void Insert(const T &value)
```

Inserts a new value while respecting the binary order

### Contains

```cpp
bool Contains(const T &value) const
```

Checks the presence of a value in the tree

### Find

```cpp
const T *Find(const T &value) const
```

Looks for a value and returns a pointer to it

### GetRoot

```cpp
Node *GetRoot() const NKENTSEU_NOEXCEPT
```

Gives direct access to the root node

### InOrder

```cpp
template <typename Func> void InOrder(Func visitor) const
```

In-order traversal (increasing order) applying a visitor

### PreOrder

```cpp
template <typename Func> void PreOrder(Func visitor) const
```

Pre-order traversal (root first) with a visitor

### PostOrder

```cpp
template <typename Func> void PostOrder(Func visitor) const
```

Post-order traversal (root last) with a visitor

### LevelOrder

```cpp
template <typename Func> void LevelOrder(Func visitor) const
```

Level-by-level traversal (breadth-first) with a visitor

### Min

```cpp
T Min() const
```

Returns the minimum value of the tree (leftmost)

### Max

```cpp
T Max() const
```

Returns the maximum value of the tree (rightmost)

### IsBalanced

```cpp
bool IsBalanced() const
```

Checks whether the tree respects the AVL balance criterion

## Member type descriptions

### Node

```cpp
struct Node
```

Internal structure representing a node of the tree

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```


