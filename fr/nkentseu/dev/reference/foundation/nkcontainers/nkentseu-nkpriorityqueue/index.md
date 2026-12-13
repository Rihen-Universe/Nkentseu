# nkentseu::NkPriorityQueue

Classe template implémentant une file de priorité par tas binaire

`#include "NKContainers/Associative/NkPriorityQueue.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkPriorityQueue

```cpp
NkPriorityQueue()
```

Constructeur par défaut avec allocateur global

### NkPriorityQueue

```cpp
explicit NkPriorityQueue(Allocator *allocator)
```

Constructeur avec allocateur personnalisé

### NkPriorityQueue

```cpp
NkPriorityQueue(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkPriorityQueue

```cpp
NkPriorityQueue(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### operator=

```cpp
NkPriorityQueue &operator=(NkInitializerList<T> init)
```

Opérateur d'assignation depuis NkInitializerList

### operator=

```cpp
NkPriorityQueue &operator=(std::initializer_list<T> init)
```

Opérateur d'assignation depuis std::initializer_list

### Top

```cpp
ConstReference Top() const
```

Accède à l'élément de plus haute priorité (sans le supprimer)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si la file de priorité est vide

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement dans la file

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Fournit un accès à l'allocateur utilisé par l'instance

### Push

```cpp
void Push(const T &value)
```

Insère un nouvel élément en maintenant l'invariant de heap

### Push

```cpp
void Push(T &&value)
```

Insère un élément par déplacement (move) pour éviter une copie

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Construit et insère un élément directement dans le heap

### Pop

```cpp
void Pop()
```

Supprime l'élément de plus haute priorité (en tête)

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire interne

### Swap

```cpp
void Swap(NkPriorityQueue &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de cette file avec une autre en temps constant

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


