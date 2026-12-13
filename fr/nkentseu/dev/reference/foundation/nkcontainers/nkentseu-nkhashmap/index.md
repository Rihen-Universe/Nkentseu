# nkentseu::NkHashMap

Classe template implémentant une table de hachage avec chaînage séparé

`#include "NKContainers/Associative/NkHashMap.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkHashMap

```cpp
explicit NkHashMap(Allocator *allocator = nullptr)
```

Constructeur par défaut avec allocateur optionnel

### NkHashMap

```cpp
NkHashMap(NkInitializerList<ValueType> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkHashMap

```cpp
NkHashMap(std::initializer_list<ValueType> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### NkHashMap

```cpp
NkHashMap(const NkHashMap &other)
```

Constructeur de copie pour duplication profonde de la HashMap

### NkHashMap

```cpp
NkHashMap(NkHashMap &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transfert efficace des ressources

### ~NkHashMap

```cpp
~NkHashMap()
```

Destructeur libérant tous les nœuds et la structure interne

### operator=

```cpp
NkHashMap &operator=(const NkHashMap &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### operator=

```cpp
NkHashMap &operator=(NkHashMap &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec transfert de ressources

### operator=

```cpp
NkHashMap &operator=(NkInitializerList<ValueType> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkHashMap &operator=(std::initializer_list<ValueType> init)
```

Opérateur d'affectation depuis std::initializer_list

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si la HashMap ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments stockés dans la HashMap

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

### MaxLoadFactor

```cpp
float MaxLoadFactor() const NKENTSEU_NOEXCEPT
```

Retourne le seuil de load factor configuré pour le réhash automatique

### SetMaxLoadFactor

```cpp
void SetMaxLoadFactor(float factor)
```

Configure le seuil de load factor pour le réhash automatique

### Begin

```cpp
Iterator Begin()
```

Retourne un itérateur mutable vers le premier élément valide

### Begin

```cpp
ConstIterator Begin() const
```

Retourne un itérateur const vers le premier élément valide

### CBegin

```cpp
ConstIterator CBegin() const
```

Alias const pour Begin() conforme aux conventions STL

### End

```cpp
Iterator End()
```

Retourne un itérateur mutable vers la position "fin" (sentinelle)

### End

```cpp
ConstIterator End() const
```

Retourne un itérateur const vers la position "fin" (sentinelle)

### CEnd

```cpp
ConstIterator CEnd() const
```

Alias const pour End() conforme aux conventions STL

### begin

```cpp
Iterator begin()
```

Alias lowercase de Begin() pour compatibilité range-based for

### begin

```cpp
ConstIterator begin() const
```

Alias lowercase const de Begin() pour range-based for sur const

### cbegin

```cpp
ConstIterator cbegin() const
```

Alias lowercase de CBegin() pour compatibilité STL

### end

```cpp
Iterator end()
```

Alias lowercase de End() pour compatibilité range-based for

### end

```cpp
ConstIterator end() const
```

Alias lowercase const de End() pour compatibilité STL

### cend

```cpp
ConstIterator cend() const
```

Alias lowercase de CEnd() pour compatibilité STL

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire des nœuds

### Rehash

```cpp
void Rehash(SizeType newBucketCount)
```

Redimensionne explicitement la table de hachage avec un nouveau nombre de buckets

### Reserve

```cpp
void Reserve(SizeType elementCount)
```

Réserve de la capacité pour un nombre attendu d'éléments sans réhash prématuré

### Swap

```cpp
void Swap(NkHashMap &other) NKENTSEU_NOEXCEPT
```

Échange le contenu de cette HashMap avec une autre en temps constant

### Insert

```cpp
void Insert(const Key &key, const Value &value)
```

Insère ou met à jour une paire clé-valeur dans la HashMap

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

Supprime un élément par clé si présent dans la HashMap

### Remove

```cpp
bool Remove(const Key &key)
```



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

Teste la présence d'une clé dans la HashMap

### FindIterator

```cpp
Iterator FindIterator(const Key &key)
```

Recherche une clé et retourne un itérateur mutable vers l'élément

### FindIterator

```cpp
ConstIterator FindIterator(const Key &key) const
```

Recherche une clé et retourne un itérateur const vers l'élément

### TryGet

```cpp
bool TryGet(const Key &key, Value &outValue) const
```

Tente d'extraire une valeur par clé avec sémantique optionnelle

### At

```cpp
Value &At(const Key &key)
```

Accède à une valeur par clé avec assertion sur présence

### At

```cpp
const Value &At(const Key &key) const
```

Accède à une valeur par clé en lecture seule avec assertion

### InsertOrAssign

```cpp
bool InsertOrAssign(const Key &key, const Value &value)
```

Insère une nouvelle paire ou met à jour une existante avec retour de statut

### operator[]

```cpp
Value &operator[](const Key &key)
```

Opérateur d'accès par clé avec insertion automatique si absent

## Descriptions des types membres

### KeyType

```cpp
using KeyType = Key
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



### MappedType

```cpp
using MappedType = Value
```



### Iterator

```cpp
class Iterator
```

Itérateur mutable pour parcourir les éléments de la HashMap

### ConstIterator

```cpp
class ConstIterator
```

Itérateur en lecture seule pour parcourir les éléments de la HashMap
