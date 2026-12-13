# nkentseu::NkBinaryTree

Classe template représentant un arbre binaire de recherche générique

`#include "NKContainers/Associative/NkBinaryTree.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkBinaryTree

```cpp
explicit NkBinaryTree(Allocator *allocator = nullptr)
```

Constructeur par défaut avec allocateur optionnel

### NkBinaryTree

```cpp
NkBinaryTree(const NkBinaryTree &other)
```

Constructeur de copie pour la sémantique de valeur

### ~NkBinaryTree

```cpp
~NkBinaryTree()
```

Destructeur libérant toutes les ressources allouées

### operator=

```cpp
NkBinaryTree &operator=(const NkBinaryTree &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si l'arbre ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total d'éléments stockés

### Height

```cpp
usize Height() const
```

Calcule la hauteur maximale de l'arbre

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire associée

### Insert

```cpp
void Insert(const T &value)
```

Insère une nouvelle valeur en respectant l'ordre binaire

### Contains

```cpp
bool Contains(const T &value) const
```

Vérifie la présence d'une valeur dans l'arbre

### Find

```cpp
const T *Find(const T &value) const
```

Recherche une valeur et retourne un pointeur vers celle-ci

### GetRoot

```cpp
Node *GetRoot() const NKENTSEU_NOEXCEPT
```

Fournit un accès direct au nœud racine

### InOrder

```cpp
template <typename Func> void InOrder(Func visitor) const
```

Parcours en ordre croissant avec application d'un visiteur

### PreOrder

```cpp
template <typename Func> void PreOrder(Func visitor) const
```

Parcours pré-ordre (racine en premier) avec visiteur

### PostOrder

```cpp
template <typename Func> void PostOrder(Func visitor) const
```

Parcours post-ordre (racine en dernier) avec visiteur

### LevelOrder

```cpp
template <typename Func> void LevelOrder(Func visitor) const
```

Parcours niveau par niveau (breadth-first) avec visiteur

### Min

```cpp
T Min() const
```

Retourne la valeur minimale de l'arbre (plus à gauche)

### Max

```cpp
T Max() const
```

Retourne la valeur maximale de l'arbre (plus à droite)

### IsBalanced

```cpp
bool IsBalanced() const
```

Vérifie si l'arbre respecte le critère d'équilibrage AVL

## Descriptions des types membres

### Node

```cpp
struct Node
```

Structure interne représentant un nœud de l'arbre

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```


