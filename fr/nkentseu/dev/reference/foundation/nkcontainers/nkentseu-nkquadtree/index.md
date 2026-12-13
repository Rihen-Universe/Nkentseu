# nkentseu::NkQuadTree

Classe template implémentant un QuadTree pour le partitionnement spatial 2D

`#include "NKContainers/Specialized/NkQuadTree.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkQuadTree

```cpp
NkQuadTree(float x, float y, float width, float height, Allocator *allocator = nullptr)
```

Constructeur principal définissant la zone racine du QuadTree

### ~NkQuadTree

```cpp
~NkQuadTree()
```

Destructeur libérant récursivement toute la mémoire du QuadTree

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le QuadTree ne contient aucun objet indexé

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total d'objets actuellement indexés

### Insert

```cpp
void Insert(const T &data, float x, float y)
```

Insère un nouvel objet à une position 2D dans le QuadTree

### Clear

```cpp
void Clear()
```

Supprime tous les objets et réinitialise la structure du QuadTree

### Query

```cpp
template <typename Func> void Query(float x, float y, float width, float height, Func visitor) const
```

Exécute une requête par rectangle (AABB) sur le QuadTree

### QueryRadius

```cpp
template <typename Func> void QueryRadius(float centerX, float centerY, float radius, Func visitor) const
```

Exécute une requête par cercle (rayon) sur le QuadTree

### GetRootBounds

```cpp
const Bounds &GetRootBounds() const NKENTSEU_NOEXCEPT
```

Récupère la zone englobante racine du QuadTree

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Retourne le pointeur vers l'allocateur utilisé par le QuadTree

## Descriptions des types membres

### Bounds

```cpp
struct Bounds
```

Structure représentant une zone englobante axis-aligned (AABB) en 2D

### Entry

```cpp
struct Entry
```

Structure encapsulant un objet indexé avec ses coordonnées spatiales

### SizeType

```cpp
using SizeType = usize
```


