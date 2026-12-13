# nkentseu::NkGraph

Classe template implémentant un graphe générique avec sommets et arêtes pondérées

`#include "NKContainers/Specialized/NkGraph.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkGraph

```cpp
explicit NkGraph(bool directed = false, Allocator *allocator = nullptr)
```

Constructeur principal du graphe avec configuration directionnelle

### AddVertex

```cpp
void AddVertex(const VertexType &vertex)
```

Ajoute un nouveau sommet au graphe s'il n'existe pas dÃ©jÃ

### HasVertex

```cpp
bool HasVertex(const VertexType &vertex) const
```

Vérifie l'existence d'un sommet dans le graphe

### RemoveVertex

```cpp
void RemoveVertex(const VertexType &vertex)
```

Supprime un sommet et toutes les arêtes qui lui sont associées

### AddEdge

```cpp
void AddEdge(const VertexType &from, const VertexType &to, float weight = 1.0f)
```

Ajoute une arête pondérée entre deux sommets (création automatique des sommets)

### HasEdge

```cpp
bool HasEdge(const VertexType &from, const VertexType &to) const
```

Vérifie l'existence d'une arête entre deux sommets spécifiques

### RemoveEdge

```cpp
void RemoveEdge(const VertexType &from, const VertexType &to)
```

Supprime une arête spécifique entre deux sommets

### GetNeighbors

```cpp
const VertexList *GetNeighbors(const VertexType &vertex) const
```

Récupère la liste des voisins directs d'un sommet donné

### GetDegree

```cpp
SizeType GetDegree(const VertexType &vertex) const
```

Calcule et retourne le degré (nombre de connexions) d'un sommet

### VertexCount

```cpp
SizeType VertexCount() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total de sommets uniques dans le graphe

### EdgeCount

```cpp
SizeType EdgeCount() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total d'arêtes dans le graphe

### IsDirected

```cpp
bool IsDirected() const NKENTSEU_NOEXCEPT
```

Indique si le graphe est orienté (dirigé) ou non

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Vérifie si le graphe est vide (aucun sommet enregistré)

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Retourne le pointeur vers l'allocateur utilisé par le graphe

### DFS

```cpp
template <typename Func> void DFS(const VertexType &start, Func visitor)
```

Parcours en profondeur (DFS - Depth First Search) avec foncteur de visite

### BFS

```cpp
template <typename Func> void BFS(const VertexType &start, Func visitor)
```

Parcours en largeur (BFS - Breadth First Search) avec foncteur de visite

## Descriptions des types membres

### Edge

```cpp
struct Edge
```

Structure représentant une arête pondérée du graphe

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


