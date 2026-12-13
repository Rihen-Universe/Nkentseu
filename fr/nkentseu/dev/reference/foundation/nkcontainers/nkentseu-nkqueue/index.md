# nkentseu::NkQueue

Classe template implémentant un adaptateur de file FIFO (First In First Out)

`#include "NKContainers/Adapters/NkQueue.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkQueue

```cpp
NkQueue()
```

Constructeur par défaut avec conteneur vide

### NkQueue

```cpp
explicit NkQueue(const Container &cont)
```

Constructeur explicite depuis un conteneur existant

### NkQueue

```cpp
explicit NkQueue(Container &&cont)
```

Constructeur explicite par déplacement depuis un conteneur

### NkQueue

```cpp
NkQueue(NkInitializerList<T> init)
```

Constructeur depuis NkInitializerList

### NkQueue

```cpp
NkQueue(std::initializer_list<T> init)
```

Constructeur depuis std::initializer_list (C++11)

### operator=

```cpp
NkQueue &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkQueue &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list (C++11)

### Front

```cpp
Reference Front()
```

Accède à l'élément à l'avant de la file (version mutable)

### Front

```cpp
ConstReference Front() const
```

Accède à l'élément à l'avant de la file (version const)

### Back

```cpp
Reference Back()
```

Accède à l'élément à l'arrière de la file (version mutable)

### Back

```cpp
ConstReference Back() const
```

Accède à l'élément à l'arrière de la file (version const)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si la file ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement dans la file

### Push

```cpp
void Push(const T &value)
```

Ajoute un nouvel élément à l'arrière de la file

### Push

```cpp
void Push(T &&value)
```

Ajoute un élément par déplacement à l'arrière de la file

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Construit et ajoute un élément directement à l'arrière de la file

### Pop

```cpp
void Pop()
```

Supprime l'élément à l'avant de la file (le plus ancien)

### Swap

```cpp
void Swap(NkQueue &other) NKENTSEU_NOEXCEPT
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



### ContainerType

```cpp
using ContainerType = Container
```


