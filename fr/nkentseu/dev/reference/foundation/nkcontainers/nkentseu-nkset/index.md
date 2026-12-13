# nkentseu::NkSet

Classe template implémentant un ensemble ordonné via arbre Rouge-Noir

`#include "NKContainers/Associative/NkSet.h"`


## Tutoriels

- Ton premier programme avec NKPlatform
- Ton premier programme avec NKContainers
- NKPlatform : savoir sur quoi tu tournes
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKPlatform
- Les exemples de NKContainers

## Descriptions des méthodes

### NkSet

```cpp
explicit NkSet(Allocator *allocator = nullptr)
```

Constructeur par défaut avec allocateur optionnel

### NkSet

```cpp
NkSet(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkSet

```cpp
NkSet(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### NkSet

```cpp
NkSet(const NkSet &other)
```

Constructeur de copie pour duplication profonde du Set

### NkSet

```cpp
NkSet(NkSet &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transfert efficace des ressources

### ~NkSet

```cpp
~NkSet()
```

Destructeur libérant tous les nœuds et la structure de l'arbre

### operator=

```cpp
NkSet &operator=(const NkSet &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### operator=

```cpp
NkSet &operator=(NkSet &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec transfert de ressources

### operator=

```cpp
NkSet &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkSet &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list

### begin

```cpp
Iterator begin()
```

Retourne un itérateur mutable vers le premier élément (valeur minimale)

### begin

```cpp
ConstIterator begin() const
```

Retourne un itérateur const vers le premier élément (valeur minimale)

### end

```cpp
Iterator end()
```

Retourne un itérateur mutable vers la position "fin" (sentinelle)

### end

```cpp
ConstIterator end() const
```

Retourne un itérateur const vers la position "fin" (sentinelle)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le Set ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments stockés dans le Set

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire des nœuds

### Insert

```cpp
bool Insert(const T &value)
```

Insère un nouvel élément dans le Set ordonné si absent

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

### Contains

```cpp
bool Contains(const T &value) const
```

Teste la présence d'un élément dans le Set

### Find

```cpp
Iterator Find(const T &value)
```

Recherche un élément et retourne un itérateur mutable vers lui

### Erase

```cpp
bool Erase(const T &value)
```

Supprime un élément par valeur si présent dans le Set

## Descriptions des types membres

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
using Reference = T &
```



### ConstReference

```cpp
using ConstReference = const T &
```



### Iterator

```cpp
class Iterator
```

Itérateur bidirectionnel pour parcourir les éléments triés du Set

### ConstIterator

```cpp
using ConstIterator = Iterator
```

Alias pour l'itérateur en lecture seule
