# nkentseu::NkGraph

Template class implementing a generic graph with vertices and weighted edges

`#include "NKContainers/Specialized/NkGraph.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkGraph

```cpp
explicit NkGraph(bool directed = false, Allocator *allocator = nullptr)
```

Main constructor of the graph with a direction setting

### AddVertex

```cpp
void AddVertex(const VertexType &vertex)
```

Adds a new vertex to the graph if it does not exist yet

### HasVertex

```cpp
bool HasVertex(const VertexType &vertex) const
```

Checks whether a vertex exists in the graph

### RemoveVertex

```cpp
void RemoveVertex(const VertexType &vertex)
```

Removes a vertex and all the edges linked to it

### AddEdge

```cpp
void AddEdge(const VertexType &from, const VertexType &to, float weight = 1.0f)
```

Adds a weighted edge between two vertices (the vertices are created automatically)

### HasEdge

```cpp
bool HasEdge(const VertexType &from, const VertexType &to) const
```

Checks whether an edge exists between two given vertices

### RemoveEdge

```cpp
void RemoveEdge(const VertexType &from, const VertexType &to)
```

Removes a specific edge between two vertices

### GetNeighbors

```cpp
const VertexList *GetNeighbors(const VertexType &vertex) const
```

Gets the list of the direct neighbors of a given vertex

### GetDegree

```cpp
SizeType GetDegree(const VertexType &vertex) const
```

Computes and returns the degree (number of connections) of a vertex

### VertexCount

```cpp
SizeType VertexCount() const NKENTSEU_NOEXCEPT
```

Returns the total number of unique vertices in the graph

### EdgeCount

```cpp
SizeType EdgeCount() const NKENTSEU_NOEXCEPT
```

Returns the total number of edges in the graph

### IsDirected

```cpp
bool IsDirected() const NKENTSEU_NOEXCEPT
```

Tells whether the graph is directed or not

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Checks whether the graph is empty (no registered vertex)

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Returns the pointer to the allocator used by the graph

### DFS

```cpp
template <typename Func> void DFS(const VertexType &start, Func visitor)
```

Depth-first traversal (DFS) with a visit functor

### BFS

```cpp
template <typename Func> void BFS(const VertexType &start, Func visitor)
```

Breadth-first traversal (BFS) with a visit functor

## Member type descriptions

### Edge

```cpp
struct Edge
```

Structure representing a weighted edge of the graph

### SizeType

```cpp
using SizeType = usize
```



### VertexList

```cpp
using VertexList = NkVector<VertexType, Allocator>
```



### EdgeList

```cpp
using EdgeList = NkVector<Edge, Allocator>
```



### AdjacencyList

```cpp
using AdjacencyList = NkHashMap<VertexType, VertexList, Allocator>
```


