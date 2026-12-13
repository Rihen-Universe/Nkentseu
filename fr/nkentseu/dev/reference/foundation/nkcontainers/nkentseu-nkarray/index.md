# nkentseu::NkArray

Structure template représentant un tableau de taille fixe

`#include "NKContainers/CacheFriendly/NkArray.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des propriétés

### mData

```cpp
T mData[N > 0 ? N : 1]
```

Tableau de données brut, exposé publiquement pour aggregate initialization

## Descriptions des méthodes

### At

```cpp
Reference At(SizeType i)
```

Accès borné à un élément avec vérification d'index en debug

### At

```cpp
ConstReference At(SizeType i) const
```

Accès borné à un élément avec vérification d'index en debug (version const)

### operator[]

```cpp
Reference operator[](SizeType i) NKENTSEU_NOEXCEPT
```

Accès non-borné à un élément via operator[]

### operator[]

```cpp
ConstReference operator[](SizeType i) const NKENTSEU_NOEXCEPT
```

Accès non-borné à un élément via operator[] (version const)

### Front

```cpp
NKENTSEU_CONSTEXPR Reference Front() NKENTSEU_NOEXCEPT
```

Accès au premier élément du tableau (version mutable)

### Front

```cpp
NKENTSEU_CONSTEXPR ConstReference Front() const NKENTSEU_NOEXCEPT
```

Accès au premier élément du tableau (version const)

### Back

```cpp
NKENTSEU_CONSTEXPR Reference Back() NKENTSEU_NOEXCEPT
```

Accès au dernier élément du tableau (version mutable)

### Back

```cpp
NKENTSEU_CONSTEXPR ConstReference Back() const NKENTSEU_NOEXCEPT
```

Accès au dernier élément du tableau (version const)

### Data

```cpp
NKENTSEU_CONSTEXPR Pointer Data() NKENTSEU_NOEXCEPT
```

Accès au pointeur brut vers le début du tableau (version mutable)

### Data

```cpp
NKENTSEU_CONSTEXPR ConstPointer Data() const NKENTSEU_NOEXCEPT
```

Accès au pointeur brut vers le début du tableau (version const)

### front

```cpp
NKENTSEU_CONSTEXPR Reference front() NKENTSEU_NOEXCEPT
```

Alias lowercase de Front() pour compatibilité STL

### front

```cpp
NKENTSEU_CONSTEXPR ConstReference front() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Front() pour compatibilité STL (const)

### back

```cpp
NKENTSEU_CONSTEXPR Reference back() NKENTSEU_NOEXCEPT
```

Alias lowercase de Back() pour compatibilité STL

### back

```cpp
NKENTSEU_CONSTEXPR ConstReference back() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Back() pour compatibilité STL (const)

### data

```cpp
NKENTSEU_CONSTEXPR Pointer data() NKENTSEU_NOEXCEPT
```

Alias lowercase de Data() pour compatibilité STL

### data

```cpp
NKENTSEU_CONSTEXPR ConstPointer data() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Data() pour compatibilité STL (const)

### begin

```cpp
NKENTSEU_CONSTEXPR Iterator begin() NKENTSEU_NOEXCEPT
```

Retourne un itérateur mutable vers le premier élément

### begin

```cpp
NKENTSEU_CONSTEXPR ConstIterator begin() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur const vers le premier élément

### cbegin

```cpp
NKENTSEU_CONSTEXPR ConstIterator cbegin() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur const vers le premier élément (alias cbegin)

### end

```cpp
NKENTSEU_CONSTEXPR Iterator end() NKENTSEU_NOEXCEPT
```

Retourne un itérateur mutable vers la position "fin" (sentinelle)

### end

```cpp
NKENTSEU_CONSTEXPR ConstIterator end() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur const vers la position "fin" (sentinelle)

### cend

```cpp
NKENTSEU_CONSTEXPR ConstIterator cend() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur const vers la position "fin" (alias cend)

### rbegin

```cpp
NKENTSEU_CONSTEXPR ReverseIterator rbegin() NKENTSEU_NOEXCEPT
```

Retourne un itérateur inverse mutable vers le dernier élément

### rbegin

```cpp
NKENTSEU_CONSTEXPR ConstReverseIterator rbegin() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur inverse const vers le dernier élément

### rend

```cpp
NKENTSEU_CONSTEXPR ReverseIterator rend() NKENTSEU_NOEXCEPT
```

Retourne un itérateur inverse mutable vers la position "fin inverse"

### rend

```cpp
NKENTSEU_CONSTEXPR ConstReverseIterator rend() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur inverse const vers la position "fin inverse"

### Empty

```cpp
NKENTSEU_CONSTEXPR bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le tableau ne contient aucun élément

### Size

```cpp
NKENTSEU_CONSTEXPR SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments dans le tableau

### MaxSize

```cpp
NKENTSEU_CONSTEXPR SizeType MaxSize() const NKENTSEU_NOEXCEPT
```

Retourne la taille maximale possible (identique à Size() pour tableau fixe)

### empty

```cpp
NKENTSEU_CONSTEXPR bool empty() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Empty() pour compatibilité STL

### size

```cpp
NKENTSEU_CONSTEXPR SizeType size() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Size() pour compatibilité STL

### max_size

```cpp
NKENTSEU_CONSTEXPR SizeType max_size() const NKENTSEU_NOEXCEPT
```

Alias lowercase de MaxSize() pour compatibilité STL

### Fill

```cpp
void Fill(const T &value)
```

Remplit tous les éléments du tableau avec une valeur donnée

### fill

```cpp
void fill(const T &value)
```

Alias lowercase de Fill() pour compatibilité STL

### Swap

```cpp
void Swap(NkArray &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de ce tableau avec un autre de même type et taille

### swap

```cpp
void swap(NkArray &other) NKENTSEU_NOEXCEPT
```

Alias lowercase de Swap() pour compatibilité STL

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



### Iterator

```cpp
using Iterator = T *
```



### ConstIterator

```cpp
using ConstIterator = const T *
```



### ReverseIterator

```cpp
using ReverseIterator = NkReverseIterator<Iterator>
```



### ConstReverseIterator

```cpp
using ConstReverseIterator = NkReverseIterator<ConstIterator>
```



### value_type

```cpp
using value_type = T
```



### size_type

```cpp
using size_type = usize
```



### reference

```cpp
using reference = T &
```



### const_reference

```cpp
using const_reference = const T &
```



### pointer

```cpp
using pointer = T *
```



### const_pointer

```cpp
using const_pointer = const T *
```



### iterator

```cpp
using iterator = T *
```



### const_iterator

```cpp
using const_iterator = const T *
```


