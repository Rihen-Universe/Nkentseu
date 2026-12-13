# nkentseu::NkBTree

Classe template implémentant un arbre B (B-Tree) auto-équilibré

`#include "NKContainers/Associative/NkBTree.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkBTree

```cpp
explicit NkBTree(usize order = 3, Allocator *allocator = nullptr)
```

Constructeur principal avec ordre et allocateur personnalisables

### ~NkBTree

```cpp
~NkBTree()
```

Destructeur libérant récursivement toute la structure

### Insert

```cpp
void Insert(const T &key)
```

Insère une nouvelle clé en maintenant les invariants de l'arbre B

### Search

```cpp
bool Search(const T &key) const
```

Recherche la présence d'une clé dans l'arbre

### Size

```cpp
usize Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total de clés stockées

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si l'arbre ne contient aucune clé
