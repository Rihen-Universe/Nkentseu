# nkentseu::NkRingBuffer

Classe template implémentant un tampon circulaire FIFO à capacité fixe

`#include "NKContainers/CacheFriendly/NkRingBuffer.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkRingBuffer

```cpp
explicit NkRingBuffer(SizeType capacity)
```

Constructeur principal avec capacité et allocateur par défaut

### NkRingBuffer

```cpp
NkRingBuffer(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkRingBuffer

```cpp
NkRingBuffer(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### NkRingBuffer

```cpp
explicit NkRingBuffer(SizeType capacity, Allocator *allocator)
```

Constructeur avec capacité et allocateur personnalisé explicite

### NkRingBuffer

```cpp
NkRingBuffer(const NkRingBuffer &other)
```

Constructeur de copie pour duplication profonde du tampon

### NkRingBuffer

```cpp
NkRingBuffer(NkRingBuffer &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transfert efficace des ressources

### ~NkRingBuffer

```cpp
~NkRingBuffer()
```

Destructeur libérant le bloc mémoire et détruisant les éléments actifs

### operator=

```cpp
NkRingBuffer &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkRingBuffer &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list (C++11)

### operator=

```cpp
NkRingBuffer &operator=(const NkRingBuffer &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### operator=

```cpp
NkRingBuffer &operator=(NkRingBuffer &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec transfert de ressources

### Front

```cpp
Reference Front()
```

Accède à l'élément à l'avant du tampon (le plus ancien, version mutable)

### Front

```cpp
ConstReference Front() const
```

Accède à l'élément à l'avant du tampon (version const)

### Back

```cpp
Reference Back()
```

Accède à l'élément à l'arrière du tampon (le plus récent, version mutable)

### Back

```cpp
ConstReference Back() const
```

Accède à l'élément à l'arrière du tampon (version const)

### operator[]

```cpp
Reference operator[](SizeType index)
```

Accès par index avec vérification des bornes en debug

### operator[]

```cpp
ConstReference operator[](SizeType index) const
```

Accès par index avec vérification des bornes en debug (version const)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le tampon ne contient aucun élément

### IsFull

```cpp
bool IsFull() const NKENTSEU_NOEXCEPT
```

Teste si le tampon a atteint sa capacité maximale

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement stockés

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Retourne la capacité maximale fixe du tampon

### Clear

```cpp
void Clear()
```

Supprime tous les éléments en appelant leurs destructeurs

### Push

```cpp
void Push(const T &value)
```

Ajoute un nouvel élément à l'arrière du tampon (Push FIFO)

### Push

```cpp
void Push(T &&value)
```

Ajoute un élément par déplacement à l'arrière du tampon

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Construit et ajoute un élément directement à l'arrière du tampon

### Pop

```cpp
T Pop()
```

Supprime et retourne l'élément à l'avant du tampon (Pop FIFO)

### PopDiscard

```cpp
void PopDiscard()
```

Supprime l'élément à l'avant sans retourner sa valeur (optimisation)

### Swap

```cpp
void Swap(NkRingBuffer &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de ce tampon avec un autre en temps constant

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



### Pointer

```cpp
using Pointer = T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```


