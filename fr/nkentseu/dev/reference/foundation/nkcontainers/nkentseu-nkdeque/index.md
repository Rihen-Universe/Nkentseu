# nkentseu::NkDeque

File d'attente double : conteneur séquentiel à accès aléatoire O(1).

`#include "NKContainers/Sequential/NkDeque.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkDeque

```cpp
explicit NkDeque(Allocator *allocator = nullptr)
```

Constructeur par défaut : deque vide sans allocation

### NkDeque

```cpp
NkDeque(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList : syntaxe {a, b, c}

### NkDeque

```cpp
NkDeque(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list : interop STL

### NkDeque

```cpp
NkDeque(const NkDeque &other)
```

Constructeur de copie : duplication profonde d'un deque

### NkDeque

```cpp
NkDeque(NkDeque &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement : transfert de propriété efficace

### ~NkDeque

```cpp
~NkDeque()
```

Destructeur : libération propre de tous les chunks

### operator=

```cpp
NkDeque &operator=(const NkDeque &other)
```

Opérateur d'affectation par copie : syntaxe deque1 = deque2

### operator=

```cpp
NkDeque &operator=(NkDeque &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement : transfert efficace

### operator=

```cpp
NkDeque &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkDeque &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list

### operator[]

```cpp
Reference operator[](SizeType index)
```

Accès non vérifié à un élément par index : version mutable

### operator[]

```cpp
ConstReference operator[](SizeType index) const
```

Accès non vérifié à un élément par index : version constante

### Front

```cpp
Reference Front()
```

Accès au premier élément : version mutable

### Front

```cpp
ConstReference Front() const
```

Accès au premier élément : version constante

### Back

```cpp
Reference Back()
```

Accès au dernier élément : version mutable

### Back

```cpp
ConstReference Back() const
```

Accès au dernier élément : version constante

### begin

```cpp
Iterator begin()
```

Itérateur mutable vers le début du deque

### begin

```cpp
ConstIterator begin() const
```

Itérateur constant vers le début du deque

### end

```cpp
Iterator end()
```

Itérateur mutable vers la fin du deque (one-past-last)

### end

```cpp
ConstIterator end() const
```

Itérateur constant vers la fin du deque (one-past-last)

### rbegin

```cpp
ReverseIterator rbegin()
```

Itérateur inversé mutable vers le dernier élément

### rbegin

```cpp
ConstReverseIterator rbegin() const
```

Itérateur inversé constant vers le dernier élément

### rend

```cpp
ReverseIterator rend()
```

Itérateur inversé mutable vers avant le premier élément

### rend

```cpp
ConstReverseIterator rend() const
```

Itérateur inversé constant vers avant le premier élément

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Vérifie si le deque est vide

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement stockés

### Clear

```cpp
void Clear()
```

Détruit tous les éléments et remet le deque à l'état vide

### PushBack

```cpp
void PushBack(const T &value)
```

Ajoute une copie de l'élément à la fin du deque

### PushFront

```cpp
void PushFront(const T &value)
```

Ajoute une copie de l'élément au début du deque

### EmplaceBack

```cpp
template <typename... Args> T &EmplaceBack(Args &&...args)
```

Construit un élément SUR PLACE à la fin du deque

### EmplaceFront

```cpp
template <typename... Args> T &EmplaceFront(Args &&...args)
```

Construit un élément SUR PLACE au début du deque

### PushBack

```cpp
void PushBack(T &&value)
```

Ajoute un élément à la fin en le DÉPLAÇANT

### PushFront

```cpp
void PushFront(T &&value)
```

Ajoute un élément au début en le DÉPLAÇANT

### PopBack

```cpp
void PopBack()
```

Supprime le dernier élément du deque

### PopFront

```cpp
void PopFront()
```

Supprime le premier élément du deque

## Descriptions des types membres

### ValueType

```cpp
using ValueType = T
```

Type des valeurs stockées dans le conteneur

### SizeType

```cpp
using SizeType = nk_size
```

Type utilisé pour représenter la taille et les index

### Reference

```cpp
using Reference = T &
```

Type de référence mutable aux éléments

### ConstReference

```cpp
using ConstReference = const T &
```

Type de référence constante aux éléments

### Pointer

```cpp
using Pointer = T *
```

Type de pointeur mutable vers les éléments

### ConstPointer

```cpp
using ConstPointer = const T *
```

Type de pointeur constant vers les éléments

### Iterator

```cpp
class Iterator
```

Itérateur mutable pour parcours random-access du deque

### ConstIterator

```cpp
class ConstIterator
```

Itérateur constant pour parcours random-access en lecture seule

### ReverseIterator

```cpp
using ReverseIterator = NkReverseIterator<Iterator>
```

Type d'itérateur inversé mutable

### ConstReverseIterator

```cpp
using ConstReverseIterator = NkReverseIterator<ConstIterator>
```

Type d'itérateur inversé constant
