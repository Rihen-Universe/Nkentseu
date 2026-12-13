# nkentseu::NkOctree

Classe template implémentant un Octree pour le partitionnement spatial 3D

`#include "NKContainers/Specialized/NkOctree.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkOctree

```cpp
NkOctree(float x, float y, float z, float width, float height, float depth, Allocator *allocator = nullptr)
```

Constructeur principal définissant le volume racine de l'Octree

### ~NkOctree

```cpp
~NkOctree()
```

Destructeur libérant récursivement toute la mémoire de l'Octree

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si l'Octree ne contient aucun objet indexé

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total d'objets actuellement indexés

### Insert

```cpp
void Insert(const T &data, float x, float y, float z)
```

Insère un nouvel objet à une position 3D dans l'Octree

### Clear

```cpp
void Clear()
```

Supprime tous les objets et réinitialise la structure de l'Octree

### Query

```cpp
template <typename Func> void Query(float x, float y, float z, float width, float height, float depth, Func visitor) const
```

Exécute une requête par boîte englobante (AABB) sur l'Octree

### QueryRadius

```cpp
template <typename Func> void QueryRadius(float centerX, float centerY, float centerZ, float radius, Func visitor) const
```

Exécute une requête par sphère (rayon) sur l'Octree

### GetRootBounds

```cpp
const Bounds &GetRootBounds() const NKENTSEU_NOEXCEPT
```

Récupère le volume englobant racine de l'Octree

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Retourne le pointeur vers l'allocateur utilisé par l'Octree

## Descriptions des types membres

### Bounds

```cpp
struct Bounds
```

Structure représentant un volume englobant axis-aligned (AABB) en 3D

### Entry

```cpp
struct Entry
```

Structure encapsulant un objet indexé avec ses coordonnées spatiales

### SizeType

```cpp
using SizeType = usize
```


