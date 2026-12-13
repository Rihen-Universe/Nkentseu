# nkentseu::NkQuadTree

Template class implementing a QuadTree for 2D spatial partitioning

`#include "NKContainers/Specialized/NkQuadTree.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkQuadTree

```cpp
NkQuadTree(float x, float y, float width, float height, Allocator *allocator = nullptr)
```

Main constructor that defines the root area of the QuadTree

### ~NkQuadTree

```cpp
~NkQuadTree()
```

Destructor that recursively frees all the memory of the QuadTree

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the QuadTree contains no indexed object

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the total number of objects currently indexed

### Insert

```cpp
void Insert(const T &data, float x, float y)
```

Inserts a new object at a 2D position in the QuadTree

### Clear

```cpp
void Clear()
```

Removes all the objects and resets the structure of the QuadTree

### Query

```cpp
template <typename Func> void Query(float x, float y, float width, float height, Func visitor) const
```

Runs a rectangle (AABB) query on the QuadTree

### QueryRadius

```cpp
template <typename Func> void QueryRadius(float centerX, float centerY, float radius, Func visitor) const
```

Runs a circle (radius) query on the QuadTree

### GetRootBounds

```cpp
const Bounds &GetRootBounds() const NKENTSEU_NOEXCEPT
```

Gets the root bounding area of the QuadTree

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Returns the pointer to the allocator used by the QuadTree

## Member type descriptions

### Bounds

```cpp
struct Bounds
```

Structure representing a 2D axis-aligned bounding area (AABB)

### Entry

```cpp
struct Entry
```

Structure that wraps an indexed object with its spatial coordinates

### SizeType

```cpp
using SizeType = usize
```


