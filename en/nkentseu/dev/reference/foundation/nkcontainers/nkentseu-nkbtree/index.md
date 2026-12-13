# nkentseu::NkBTree

Template class implementing a self-balancing B-tree

`#include "NKContainers/Associative/NkBTree.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkBTree

```cpp
explicit NkBTree(usize order = 3, Allocator *allocator = nullptr)
```

Main constructor with customizable order and allocator

### ~NkBTree

```cpp
~NkBTree()
```

Destructor that recursively frees the whole structure

### Insert

```cpp
void Insert(const T &key)
```

Inserts a new key while keeping the invariants of the B-tree

### Search

```cpp
bool Search(const T &key) const
```

Looks for the presence of a key in the tree

### Size

```cpp
usize Size() const NKENTSEU_NOEXCEPT
```

Returns the total number of stored keys

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the tree has no key
