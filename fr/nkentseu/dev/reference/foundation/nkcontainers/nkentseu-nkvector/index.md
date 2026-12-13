# nkentseu::NkVector

Tableau dynamique : conteneur séquentiel principal du framework.

`#include "NKContainers/Sequential/NkVector.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- Ton premier programme avec NKFileSystem
- Noge : le rendu temps réel et ses réglages
- NKContainers : les conteneurs, les chaînes et l'affichage
- NKRenderer : l'étalonnage des couleurs, après le rendu
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKContainers
- Les exemples de NKFileSystem

## Descriptions des méthodes

### NkVector

```cpp
NkVector()
```

Constructeur par défaut : vecteur vide sans allocation

### NkVector

```cpp
explicit NkVector(Allocator *allocator)
```

Constructeur avec allocateur personnalisé

### NkVector

```cpp
explicit NkVector(SizeType count)
```

Constructeur avec taille initiale : éléments value-initialisés

### NkVector

```cpp
NkVector(SizeType count, const T &value)
```

Constructeur avec taille et valeur de remplissage

### NkVector

```cpp
NkVector(NkInitializerList<T> init)
```

Constructeur depuis NkInitializerList : syntaxe {a, b, c}

### NkVector

```cpp
NkVector(std::initializer_list<T> init)
```

Constructeur depuis std::initializer_list : interop STL

### NkVector

```cpp
NkVector(const T &value)
```

Constructeur depuis une valeur unique : vecteur de taille 1

### NkVector

```cpp
NkVector(const NkVector &other)
```

Constructeur de copie : duplication profonde d'un vecteur

### NkVector

```cpp
NkVector(NkVector &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement : transfert de propriété efficace

### ~NkVector

```cpp
~NkVector()
```

Destructeur : libération propre des ressources

### Reverse

```cpp
void Reverse()
```

Inverse l'ordre des éléments dans le vecteur in-place

### Assign

```cpp
void Assign(const T &value, SizeType count)
```

Remplace le contenu par 'count' copies de 'value'

### Assign

```cpp
void Assign(const T *values, SizeType count)
```

Remplace le contenu par copie d'un tableau brut

### Assign

```cpp
void Assign(NkInitializerList<T> init)
```

Remplace le contenu depuis une NkInitializerList

### Assign

```cpp
void Assign(const NkVector &other)
```

Remplace le contenu par copie d'un autre vecteur

### operator=

```cpp
NkVector &operator=(const NkVector &other)
```

Opérateur d'affectation par copie : syntaxe v1 = v2

### operator=

```cpp
NkVector &operator=(NkVector &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement : transfert efficace

### operator=

```cpp
NkVector &operator=(NkInitializerList<T> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkVector &operator=(std::initializer_list<T> init)
```

Opérateur d'affectation depuis std::initializer_list

### At

```cpp
Reference At(SizeType index)
```

Accès vérifié à un élément par index : version mutable

### At

```cpp
ConstReference At(SizeType index) const
```

Accès vérifié à un élément par index : version constante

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

### Data

```cpp
Pointer Data() NKENTSEU_NOEXCEPT
```

Accès au pointeur brut sous-jacent : version mutable

### Data

```cpp
ConstPointer Data() const NKENTSEU_NOEXCEPT
```

Accès au pointeur brut sous-jacent : version constante

### Begin

```cpp
Iterator Begin() NKENTSEU_NOEXCEPT
```

Itérateur mutable vers le début du vecteur

### Begin

```cpp
ConstIterator Begin() const NKENTSEU_NOEXCEPT
```

Itérateur constant vers le début du vecteur

### CBegin

```cpp
ConstIterator CBegin() const NKENTSEU_NOEXCEPT
```

Itérateur constant explicite vers le début (compatibilité STL)

### End

```cpp
Iterator End() NKENTSEU_NOEXCEPT
```

Itérateur mutable vers la fin du vecteur (one-past-last)

### End

```cpp
ConstIterator End() const NKENTSEU_NOEXCEPT
```

Itérateur constant vers la fin du vecteur (one-past-last)

### CEnd

```cpp
ConstIterator CEnd() const NKENTSEU_NOEXCEPT
```

Itérateur constant explicite vers la fin (compatibilité STL)

### RBegin

```cpp
ReverseIterator RBegin() NKENTSEU_NOEXCEPT
```

Itérateur inversé mutable vers le dernier élément

### RBegin

```cpp
ConstReverseIterator RBegin() const NKENTSEU_NOEXCEPT
```

Itérateur inversé constant vers le dernier élément

### CRBegin

```cpp
ConstReverseIterator CRBegin() const NKENTSEU_NOEXCEPT
```

Itérateur inversé constant explicite (compatibilité STL)

### REnd

```cpp
ReverseIterator REnd() NKENTSEU_NOEXCEPT
```

Itérateur inversé mutable vers avant le premier élément

### REnd

```cpp
ConstReverseIterator REnd() const NKENTSEU_NOEXCEPT
```

Itérateur inversé constant vers avant le premier élément

### CREnd

```cpp
ConstReverseIterator CREnd() const NKENTSEU_NOEXCEPT
```

Itérateur inversé constant explicite (compatibilité STL)

### begin

```cpp
Iterator begin() NKENTSEU_NOEXCEPT
```

Alias vers Begin() pour compatibilité range-based for

### begin

```cpp
ConstIterator begin() const NKENTSEU_NOEXCEPT
```

Alias vers Begin() const pour compatibilité range-based for const

### cbegin

```cpp
ConstIterator cbegin() const NKENTSEU_NOEXCEPT
```

Alias vers CBegin() pour compatibilité STL cbegin()

### end

```cpp
Iterator end() NKENTSEU_NOEXCEPT
```

Alias vers End() pour compatibilité range-based for

### end

```cpp
ConstIterator end() const NKENTSEU_NOEXCEPT
```

Alias vers End() const pour compatibilité range-based for const

### cend

```cpp
ConstIterator cend() const NKENTSEU_NOEXCEPT
```

Alias vers CEnd() pour compatibilité STL cend()

### rbegin

```cpp
ReverseIterator rbegin() NKENTSEU_NOEXCEPT
```

Alias vers RBegin() pour compatibilité STL rbegin()

### rbegin

```cpp
ConstReverseIterator rbegin() const NKENTSEU_NOEXCEPT
```

Alias vers RBegin() const pour compatibilité STL rbegin() const

### crbegin

```cpp
ConstReverseIterator crbegin() const NKENTSEU_NOEXCEPT
```

Alias vers CRBegin() pour compatibilité STL crbegin()

### rend

```cpp
ReverseIterator rend() NKENTSEU_NOEXCEPT
```

Alias vers REnd() pour compatibilité STL rend()

### rend

```cpp
ConstReverseIterator rend() const NKENTSEU_NOEXCEPT
```

Alias vers REnd() const pour compatibilité STL rend() const

### crend

```cpp
ConstReverseIterator crend() const NKENTSEU_NOEXCEPT
```

Alias vers CREnd() pour compatibilité STL crend()

### IsEmpty

```cpp
bool IsEmpty() const NKENTSEU_NOEXCEPT
```

Vérifie si le vecteur est vide : style PascalCase

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Vérifie si le vecteur est vide : alias de IsEmpty()

### empty

```cpp
bool empty() const NKENTSEU_NOEXCEPT
```

Vérifie si le vecteur est vide : compatibilité STL empty()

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

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Retourne la capacité actuelle du buffer alloué

### capacity

```cpp
SizeType capacity() const NKENTSEU_NOEXCEPT
```

Retourne la capacité : alias de Capacity() compatibilité STL

### MaxSize

```cpp
SizeType MaxSize() const NKENTSEU_NOEXCEPT
```

Retourne la taille maximale théorique représentable

### Reserve

```cpp
void Reserve(SizeType newCapacity)
```

Réserve de la capacité pour éviter les réallocations futures

### ShrinkToFit

```cpp
void ShrinkToFit()
```

Réduit la capacité pour correspondre exactement à la taille

### Clear

```cpp
void Clear() NKENTSEU_NOEXCEPT
```

Détruit tous les éléments et remet la taille à zéro

### PushBack

```cpp
void PushBack(const T &value)
```

Ajoute une copie de l'élément à la fin du vecteur

### PushBack

```cpp
void PushBack(T &&value)
```

Ajoute un élément par déplacement à la fin du vecteur

### EmplaceBack

```cpp
template <typename... Args> void EmplaceBack(Args &&...args)
```

Construit un élément in-place à la fin du vecteur

### PopBack

```cpp
void PopBack()
```

Supprime le dernier élément du vecteur

### Resize

```cpp
void Resize(SizeType newSize)
```

Redimensionne le vecteur avec value-initialization des nouveaux éléments

### Resize

```cpp
void Resize(SizeType newSize, const T &value)
```

Redimensionne le vecteur avec copie d'une valeur de remplissage

### Swap

```cpp
void Swap(NkVector &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de ce vecteur avec un autre en O(1)

### Insert

```cpp
Iterator Insert(ConstIterator pos, const T &value)
```

Insère une copie d'un élément à une position donnée

### Erase

```cpp
Iterator Erase(ConstIterator pos)
```

Supprime un élément à une position donnée

### Erase

```cpp
Iterator Erase(ConstIterator first, ConstIterator last)
```

Supprime une plage d'éléments [first, last)

### RemoveAt

```cpp
Iterator RemoveAt(SizeType pos)
```



### RemoveAt

```cpp
Iterator RemoveAt(SizeType pos, SizeType count)
```



### Find

```cpp
Iterator Find(const T &value)
```



### Find

```cpp
ConstIterator Find(const T &value) const
```



### IndexOf

```cpp
SizeType IndexOf(const T &value) const
```



### Contains

```cpp
bool Contains(const T &value) const
```



## Descriptions des types membres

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

### DifferenceType

```cpp
using DifferenceType = nkentseu::ptrdiff
```

Type utilisé pour les différences entre itérateurs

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
using Iterator = T *
```

Type d'itérateur mutable (pointeur brut pour performance)

### ConstIterator

```cpp
using ConstIterator = const T *
```

Type d'itérateur constant (pointeur constant)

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
