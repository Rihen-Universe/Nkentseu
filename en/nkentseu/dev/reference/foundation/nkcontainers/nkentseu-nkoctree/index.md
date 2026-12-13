# nkentseu::NkOctree

Template class implementing an Octree for 3D spatial partitioning

`#include "NKContainers/Specialized/NkOctree.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkOctree

```cpp
NkOctree(float x, float y, float z, float width, float height, float depth, Allocator *allocator = nullptr)
```

Main constructor that defines the root volume of the Octree

### ~NkOctree

```cpp
~NkOctree()
```

Destructor that recursively frees all the memory of the Octree

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the Octree contains no indexed object

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the total number of objects currently indexed

### Insert

```cpp
void Insert(const T &data, float x, float y, float z)
```

Inserts a new object at a 3D position in the Octree

### Clear

```cpp
void Clear()
```

Removes all the objects and resets the structure of the Octree

### Query

```cpp
template <typename Func> void Query(float x, float y, float z, float width, float height, float depth, Func visitor) const
```

Runs a bounding box (AABB) query on the Octree

### QueryRadius

```cpp
template <typename Func> void QueryRadius(float centerX, float centerY, float centerZ, float radius, Func visitor) const
```

Runs a sphere (radius) query on the Octree

### GetRootBounds

```cpp
const Bounds &GetRootBounds() const NKENTSEU_NOEXCEPT
```

Gets the root bounding volume of the Octree

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Returns the pointer to the allocator used by the Octree

## Member type descriptions

### Bounds

```cpp
struct Bounds
```

Structure representing a 3D axis-aligned bounding volume (AABB)

### Entry

```cpp
struct Entry
```

Structure that wraps an indexed object with its spatial coordinates

### SizeType

```cpp
using SizeType = usize
```


