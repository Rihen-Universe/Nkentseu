# nkentseu::NkUnorderedSet

Classe template implémentant un ensemble non-ordonné via table de hachage

`#include "NKContainers/Associative/NkUnorderedSet.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```



### Reference

```cpp
using Reference = const T &
```



### ConstReference

```cpp
using ConstReference = const T &
```



### NkUnorderedSet

```cpp
explicit NkUnorderedSet(Allocator *allocator = nullptr)
```

Constructeur par défaut avec allocateur optionnel

### NkUnorderedSet

```cpp
NkUnorderedSet(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkUnorderedSet

```cpp
NkUnorderedSet(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### NkUnorderedSet

```cpp
NkUnorderedSet(const NkUnorderedSet &other)
```

Constructeur de copie pour duplication profonde du UnorderedSet

### NkUnorderedSet

```cpp
NkUnorderedSet(NkUnorderedSet &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transfert efficace des ressources

### ~NkUnorderedSet

```cpp
~NkUnorderedSet()
```

Destructeur libérant tous les nœuds et la structure interne

### operator=

```cpp
NkUnorderedSet &operator=(const NkUnorderedSet &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### operator=

```cpp
NkUnorderedSet &operator=(NkUnorderedSet &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec transfert de ressources

### operator=

```cpp
NkUnorderedSet &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkUnorderedSet &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le UnorderedSet ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments stockés dans le UnorderedSet

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire des nœuds

### Insert

```cpp
bool Insert(const T &value)
```

Insère un nouvel élément dans le UnorderedSet si absent

### Insert

```cpp
bool Insert(T &&value)
```

Insère un élément en le DÉPLAÇANT dans l'ensemble

### Emplace

```cpp
template <typename... Args> bool Emplace(Args &&...args)
```

Construit l'élément SUR PLACE dans le nœud, sans copie ni déplacement

### Erase

```cpp
bool Erase(const T &value)
```

Supprime un élément par valeur si présent dans le UnorderedSet

### Contains

```cpp
bool Contains(const T &value) const
```

Teste la présence d'un élément dans le UnorderedSet
