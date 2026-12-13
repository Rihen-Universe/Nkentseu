# nkentseu::NkPool

Classe template implémentant un pool d'objets pour allocation rapide

`#include "NKContainers/CacheFriendly/NkPool.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkPool

```cpp
explicit NkPool(SizeType capacity)
```

Constructeur principal avec capacité et allocateur par défaut

### NkPool

```cpp
explicit NkPool(SizeType capacity, Allocator *allocator)
```

Constructeur avec capacité et allocateur personnalisé

### ~NkPool

```cpp
~NkPool()
```

Destructeur libérant le bloc mémoire alloué

### NkPool

```cpp
NkPool(const NkPool &) = delete
```

Constructeur de copie supprimé

### operator=

```cpp
NkPool &operator=(const NkPool &) = delete
```

Opérateur d'affectation par copie supprimé

### Allocate

```cpp
T *Allocate()
```

Alloue un slot du pool et retourne un pointeur vers l'objet brut

### Deallocate

```cpp
void Deallocate(T *ptr)
```

Libère un slot du pool en le retournant à la free list

### Construct

```cpp
template <typename... Args> T *Construct(Args &&...args)
```

Alloue et construit un objet avec forwarding parfait des arguments

### Destroy

```cpp
void Destroy(T *ptr)
```

Détruit un objet et le retourne au pool

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Retourne la capacité totale du pool (nombre de slots)

### Allocated

```cpp
SizeType Allocated() const NKENTSEU_NOEXCEPT
```

Retourne le nombre de slots actuellement alloués

### Available

```cpp
SizeType Available() const NKENTSEU_NOEXCEPT
```

Retourne le nombre de slots disponibles pour allocation

### IsFull

```cpp
bool IsFull() const NKENTSEU_NOEXCEPT
```

Teste si le pool est plein (aucun slot disponible)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le pool est vide (aucune allocation active)

### Owns

```cpp
bool Owns(const T *ptr) const NKENTSEU_NOEXCEPT
```

Vérifie si un pointeur appartient au bloc mémoire de ce pool

### Reset

```cpp
void Reset()
```

Réinitialise le pool en reconstruisant la free list sans détruire les objets

### Clear

```cpp
void Clear()
```

Libère tous les slots sans destruction automatique des objets

## Descriptions des types membres

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```


