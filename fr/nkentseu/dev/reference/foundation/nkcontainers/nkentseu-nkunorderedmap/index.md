# nkentseu::NkUnorderedMap

Classe template implémentant une table de hachage non-ordonnée avec chaînage séparé

`#include "NKContainers/Associative/NkUnorderedMap.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkUnorderedMap

```cpp
explicit NkUnorderedMap(Allocator *allocator = nullptr)
```

Constructeur par défaut avec allocateur optionnel

### NkUnorderedMap

```cpp
NkUnorderedMap(NkInitializerList<ValueType> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkUnorderedMap

```cpp
NkUnorderedMap(std::initializer_list<ValueType> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### NkUnorderedMap

```cpp
NkUnorderedMap(const NkUnorderedMap &other)
```

Constructeur de copie pour duplication profonde de la UnorderedMap

### NkUnorderedMap

```cpp
NkUnorderedMap(NkUnorderedMap &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transfert efficace des ressources

### ~NkUnorderedMap

```cpp
~NkUnorderedMap()
```

Destructeur libérant tous les nœuds et la structure interne

### operator=

```cpp
NkUnorderedMap &operator=(const NkUnorderedMap &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### operator=

```cpp
NkUnorderedMap &operator=(NkUnorderedMap &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec transfert de ressources

### operator=

```cpp
NkUnorderedMap &operator=(NkInitializerList<ValueType> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkUnorderedMap &operator=(std::initializer_list<ValueType> init)
```

Opérateur d'affectation depuis std::initializer_list

### Rehash

```cpp
void Rehash(SizeType newBucketCount)
```

Redimensionne explicitement la table de hachage avec un nouveau nombre de buckets

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si la UnorderedMap ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments stockés dans la UnorderedMap

### empty

```cpp
bool empty() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Empty() pour compatibilité STL

### size

```cpp
SizeType size() const NKENTSEU_NOEXCEPT
```

Alias lowercase de Size() pour compatibilité STL

### BucketCount

```cpp
SizeType BucketCount() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total de buckets alloués dans la table

### LoadFactor

```cpp
float LoadFactor() const NKENTSEU_NOEXCEPT
```

Calcule le facteur de charge courant de la table de hachage

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire des nœuds

### Insert

```cpp
void Insert(const Key &key, const Value &value)
```

Insère ou met à jour une paire clé-valeur dans la UnorderedMap

### Insert

```cpp
void Insert(const Key &key, Value &&value)
```

Insère ou met à jour une paire clé-valeur en DÉPLAÇANT la valeur

### Emplace

```cpp
template <typename... Args> bool Emplace(const Key &key, Args &&...args)
```

Construit la valeur SUR PLACE dans le nœud, sans copie ni déplacement

### Erase

```cpp
bool Erase(const Key &key)
```

Supprime un élément par clé si présent dans la UnorderedMap

### Find

```cpp
Value *Find(const Key &key)
```

Recherche une valeur par clé et retourne un pointeur modifiable

### Find

```cpp
const Value *Find(const Key &key) const
```

Recherche une valeur par clé et retourne un pointeur en lecture seule

### Contains

```cpp
bool Contains(const Key &key) const
```

Teste la présence d'une clé dans la UnorderedMap

### operator[]

```cpp
Value &operator[](const Key &key)
```

Opérateur d'accès par clé avec insertion automatique si absent

### ForEach

```cpp
template <typename Fn> void ForEach(Fn &&fn)
```

Applique une fonction à chaque paire clé-valeur de la map (version mutable)

### ForEach

```cpp
template <typename Fn> void ForEach(Fn &&fn) const
```

Applique une fonction à chaque paire clé-valeur de la map (version const)

### Begin

```cpp
Iterator Begin()
```

Retourne un itérateur mutable vers le premier élément (convention NKEngine)

### End

```cpp
Iterator End()
```

Retourne un itérateur mutable vers la position "fin" (convention NKEngine)

### Begin

```cpp
ConstIterator Begin() const
```

Retourne un itérateur const vers le premier élément (convention NKEngine)

### End

```cpp
ConstIterator End() const
```

Retourne un itérateur const vers la position "fin" (convention NKEngine)

### CBegin

```cpp
ConstIterator CBegin() const
```

Alias const pour Begin() (convention NKEngine)

### CEnd

```cpp
ConstIterator CEnd() const
```

Alias const pour End() (convention NKEngine)

### begin

```cpp
Iterator begin()
```

Alias lowercase de Begin() pour compatibilité range-based for (C++11)

### end

```cpp
Iterator end()
```

Alias lowercase de End() pour compatibilité range-based for (C++11)

### begin

```cpp
ConstIterator begin() const
```

Alias lowercase const de Begin() pour range-based for sur const

### end

```cpp
ConstIterator end() const
```

Alias lowercase const de End() pour range-based for sur const

### cbegin

```cpp
ConstIterator cbegin() const
```

Alias lowercase de CBegin() pour compatibilité STL

### cend

```cpp
ConstIterator cend() const
```

Alias lowercase de CEnd() pour compatibilité STL

## Descriptions des types membres

### KeyType

```cpp
using KeyType = Key
```



### MappedType

```cpp
using MappedType = Value
```



### ValueType

```cpp
using ValueType = NkPair<const Key, Value>
```



### SizeType

```cpp
using SizeType = usize
```



### Reference

```cpp
using Reference = ValueType &
```



### ConstReference

```cpp
using ConstReference = const ValueType &
```


