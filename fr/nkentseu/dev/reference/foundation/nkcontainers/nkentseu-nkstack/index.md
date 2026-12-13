# nkentseu::NkStack

Classe template implémentant un adaptateur de pile LIFO (Last In First Out)

`#include "NKContainers/Adapters/NkStack.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkStack

```cpp
NkStack()
```

Constructeur par défaut avec conteneur vide

### NkStack

```cpp
explicit NkStack(const Container &cont)
```

Constructeur explicite depuis un conteneur existant

### NkStack

```cpp
explicit NkStack(Container &&cont)
```

Constructeur explicite par déplacement depuis un conteneur

### NkStack

```cpp
NkStack(NkInitializerList<T> init)
```

Constructeur depuis NkInitializerList

### NkStack

```cpp
NkStack(std::initializer_list<T> init)
```

Constructeur depuis std::initializer_list (C++11)

### operator=

```cpp
NkStack &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkStack &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list (C++11)

### Top

```cpp
Reference Top()
```

Accède à l'élément au sommet de la pile (version mutable)

### Top

```cpp
ConstReference Top() const
```

Accède à l'élément au sommet de la pile (version const)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si la pile ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement dans la pile

### Push

```cpp
void Push(const T &value)
```

Ajoute un nouvel élément au sommet de la pile

### Push

```cpp
void Push(T &&value)
```

Ajoute un élément par déplacement au sommet de la pile

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Construit et ajoute un élément directement au sommet de la pile

### Pop

```cpp
void Pop()
```

Supprime l'élément au sommet de la pile

### Swap

```cpp
void Swap(NkStack &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de cette pile avec une autre en temps constant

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


