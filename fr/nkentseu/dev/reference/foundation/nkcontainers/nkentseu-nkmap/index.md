# nkentseu::NkMap

Classe template implémentant une map ordonnée via arbre Rouge-Noir

`#include "NKContainers/Associative/NkMap.h"`


## Tutoriels

- Ton premier programme avec NKContainers
- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des méthodes

### NkMap

```cpp
explicit NkMap(Allocator *allocator = nullptr)
```

Constructeur par défaut avec allocateur optionnel

### NkMap

```cpp
NkMap(NkInitializerList<ValueType> init, Allocator *allocator = nullptr)
```

Constructeur depuis NkInitializerList avec allocateur optionnel

### NkMap

```cpp
NkMap(std::initializer_list<ValueType> init, Allocator *allocator = nullptr)
```

Constructeur depuis std::initializer_list avec allocateur optionnel

### NkMap

```cpp
NkMap(const NkMap &other)
```

Constructeur de copie pour duplication profonde de la Map

### NkMap

```cpp
NkMap(NkMap &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transfert efficace des ressources

### ~NkMap

```cpp
~NkMap()
```

Destructeur libérant tous les nœuds et la structure de l'arbre

### operator=

```cpp
NkMap &operator=(const NkMap &other)
```

Opérateur d'affectation par copie avec gestion d'auto-affectation

### operator=

```cpp
NkMap &operator=(NkMap &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec transfert de ressources

### operator=

```cpp
NkMap &operator=(NkInitializerList<ValueType> init)
```

Opérateur d'affectation depuis NkInitializerList

### operator=

```cpp
NkMap &operator=(std::initializer_list<ValueType> init)
```

Opérateur d'affectation depuis std::initializer_list

### begin

```cpp
Iterator begin()
```

Retourne un itérateur mutable vers le premier élément (clé minimale)

### begin

```cpp
ConstIterator begin() const
```

Retourne un itérateur const vers le premier élément (clé minimale)

### end

```cpp
Iterator end()
```

Retourne un itérateur mutable vers la position "fin" (sentinelle)

### end

```cpp
ConstIterator end() const
```

Retourne un itérateur const vers la position "fin" (sentinelle)

### Begin

```cpp
Iterator Begin()
```

Alias uppercase de begin() pour compatibilité avec les conventions internes

### Begin

```cpp
ConstIterator Begin() const
```

Alias uppercase const de begin() pour compatibilité interne

### End

```cpp
Iterator End()
```

Alias uppercase de end() pour compatibilité avec les conventions internes

### End

```cpp
ConstIterator End() const
```

Alias uppercase const de end() pour compatibilité interne

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si la Map ne contient aucun élément

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments stockés dans la Map

### Clear

```cpp
void Clear()
```

Supprime tous les éléments et libère la mémoire des nœuds

### Insert

```cpp
void Insert(const Key &key, const Value &value)
```

Insère ou met à jour une paire clé-valeur dans la Map ordonnée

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

### Contains

```cpp
bool Contains(const Key &key) const
```

Teste la présence d'une clé dans la Map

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

### TryGet

```cpp
bool TryGet(const Key &key, Value &outValue) const
```

Tente d'extraire une valeur par clé avec sémantique optionnelle

### InsertOrAssign

```cpp
bool InsertOrAssign(const Key &key, const Value &value)
```

Insère une nouvelle paire ou met à jour une existante avec retour de statut

### Erase

```cpp
bool Erase(const Key &key)
```

Supprime un élément par clé si présent dans la Map

### Erase

```cpp
Iterator Erase(Iterator position)
```

Supprime un élément via itérateur et retourne l'itérateur suivant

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



### Iterator

```cpp
class Iterator
```

Itérateur bidirectionnel pour parcourir les éléments triés de la Map

### ConstIterator

```cpp
using ConstIterator = Iterator
```

Alias pour l'itérateur en lecture seule
