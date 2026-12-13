# nkentseu::NkDoubleList

Liste doublement chaînée : conteneur séquentiel à insertion/suppression O(1) partout.

`#include "NKContainers/Sequential/NkDoubleList.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkDoubleList

```cpp
NkDoubleList()
```

Constructeur par défaut : liste vide sans allocation

### NkDoubleList

```cpp
explicit NkDoubleList(Allocator *allocator)
```

Constructeur avec allocateur personnalisé

### NkDoubleList

```cpp
NkDoubleList(NkInitializerList<T> init)
```

Constructeur depuis NkInitializerList : syntaxe {a, b, c}

### NkDoubleList

```cpp
NkDoubleList(std::initializer_list<T> init)
```

Constructeur depuis std::initializer_list : interop STL

### NkDoubleList

```cpp
NkDoubleList(const NkDoubleList &other)
```

Constructeur de copie : duplication profonde d'une liste

### NkDoubleList

```cpp
NkDoubleList(NkDoubleList &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement : transfert de propriété efficace

### ~NkDoubleList

```cpp
~NkDoubleList()
```

Destructeur : libération propre de tous les nœuds

### operator=

```cpp
NkDoubleList &operator=(const NkDoubleList &other)
```

Opérateur d'affectation par copie : syntaxe list1 = list2

### operator=

```cpp
NkDoubleList &operator=(NkDoubleList &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement : transfert efficace

### operator=

```cpp
NkDoubleList &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkDoubleList &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list

### begin

```cpp
Iterator begin()
```

Itérateur mutable vers le début de la liste

### begin

```cpp
ConstIterator begin() const
```

Itérateur constant vers le début de la liste

### cbegin

```cpp
ConstIterator cbegin() const
```

Itérateur constant explicite vers le début (compatibilité STL)

### end

```cpp
Iterator end()
```

Itérateur mutable vers la fin de la liste (sentinelle nullptr)

### end

```cpp
ConstIterator end() const
```

Itérateur constant vers la fin de la liste (sentinelle nullptr)

### cend

```cpp
ConstIterator cend() const
```

Itérateur constant explicite vers la fin (compatibilité STL)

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

### crbegin

```cpp
ConstReverseIterator crbegin() const
```

Itérateur inversé constant explicite (compatibilité STL)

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

### crend

```cpp
ConstReverseIterator crend() const
```

Itérateur inversé constant explicite (compatibilité STL)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Vérifie si la liste est vide : style PascalCase

### empty

```cpp
bool empty() const NKENTSEU_NOEXCEPT
```

Vérifie si la liste est vide : compatibilité STL empty()

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement stockés

### size

```cpp
SizeType size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments : alias de Size() compatibilité STL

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

### Clear

```cpp
void Clear()
```

Détruit tous les nœuds et remet la liste à l'état vide

### PushFront

```cpp
void PushFront(const T &value)
```

Ajoute une copie de l'élément au début de la liste

### PushBack

```cpp
void PushBack(const T &value)
```

Ajoute une copie de l'élément à la fin de la liste

### PushFront

```cpp
void PushFront(T &&value)
```

Ajoute un élément par déplacement au début de la liste

### PushBack

```cpp
void PushBack(T &&value)
```

Ajoute un élément par déplacement à la fin de la liste

### EmplaceFront

```cpp
template <typename... Args> void EmplaceFront(Args &&...args)
```

Construit un élément in-place au début de la liste

### EmplaceBack

```cpp
template <typename... Args> void EmplaceBack(Args &&...args)
```

Construit un élément in-place à la fin de la liste

### PopFront

```cpp
void PopFront()
```

Supprime le premier élément de la liste

### PopBack

```cpp
void PopBack()
```

Supprime le dernier élément de la liste

### Insert

```cpp
Iterator Insert(ConstIterator pos, const T &value)
```

Insère une copie d'un élément avant une position donnée

### Erase

```cpp
Iterator Erase(ConstIterator pos)
```

Supprime un élément à une position donnée

### Reverse

```cpp
void Reverse()
```

Inverse l'ordre des nœuds dans la liste in-place

### Swap

```cpp
void Swap(NkDoubleList &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de cette liste avec une autre en O(1)

## Descriptions des types membres

### Iterator

```cpp
class Iterator
```

Itérateur mutable pour parcours bidirectionnel de la liste

### ConstIterator

```cpp
class ConstIterator
```

Itérateur constant pour parcours bidirectionnel en lecture seule

### ValueType

```cpp
using ValueType = T
```

Type des valeurs stockées dans le conteneur

### AllocatorType

```cpp
using AllocatorType = Allocator
```

Type de l'allocateur utilisé pour la gestion mémoire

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
