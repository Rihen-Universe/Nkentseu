# nkentseu::NkList

Liste chaînée simple : conteneur séquentiel à insertion/suppression rapide.

`#include "NKContainers/Sequential/NkList.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkList

```cpp
explicit NkList(Allocator *allocator = nullptr)
```

Constructeur par défaut : liste vide sans allocation

### NkList

```cpp
NkList(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList : syntaxe {a, b, c}

### NkList

```cpp
NkList(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list : interop STL

### NkList

```cpp
NkList(const NkList &other)
```

Constructeur de copie : duplication profonde d'une liste

### NkList

```cpp
NkList(NkList &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement : transfert de propriété efficace

### ~NkList

```cpp
~NkList()
```

Destructeur : libération propre de tous les nœuds

### operator=

```cpp
NkList &operator=(const NkList &other)
```

Opérateur d'affectation par copie : syntaxe list1 = list2

### operator=

```cpp
NkList &operator=(NkList &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement : transfert efficace

### operator=

```cpp
NkList &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkList &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list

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

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Vérifie si la liste est vide

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments actuellement stockés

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

### PushFront

```cpp
void PushFront(T &&value)
```

Ajoute un élément par déplacement au début de la liste

### PopFront

```cpp
void PopFront()
```

Supprime le premier élément de la liste

### PushBack

```cpp
void PushBack(const T &value)
```

Ajoute une copie de l'élément à la fin de la liste

### PushBack

```cpp
void PushBack(T &&value)
```

Ajoute un élément par déplacement à la fin de la liste

### Reverse

```cpp
void Reverse()
```

Inverse l'ordre des nœuds dans la liste in-place

### Swap

```cpp
void Swap(NkList &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de cette liste avec une autre en O(1)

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

### Iterator

```cpp
class Iterator
```

Itérateur mutable pour parcours unidirectionnel de la liste

### ConstIterator

```cpp
class ConstIterator
```

Itérateur constant pour parcours unidirectionnel en lecture seule
