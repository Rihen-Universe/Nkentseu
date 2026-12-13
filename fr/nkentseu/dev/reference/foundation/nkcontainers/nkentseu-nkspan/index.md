# nkentseu::NkSpan

Vue légère non-possessive sur une séquence contiguë d'éléments

`#include "NKContainers/Views/NkSpan.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ElementType

```cpp
using ElementType = T
```

Alias du type d'élément géré par cette vue

### ValueType

```cpp
using ValueType = traits::NkRemoveCV<T>
```

Alias du type de valeur (sans qualifiers)

### SizeType

```cpp
using SizeType = usize
```

Alias du type utilisé pour les tailles et indices

### Reference

```cpp
using Reference = T &
```

Alias pour référence modifiable vers un élément

### ConstReference

```cpp
using ConstReference = const T &
```

Alias pour référence constante vers un élément

### Pointer

```cpp
using Pointer = T *
```

Alias pour pointeur modifiable vers un élément

### ConstPointer

```cpp
using ConstPointer = const T *
```

Alias pour pointeur constant vers un élément

### Iterator

```cpp
using Iterator = T *
```

Alias pour itérateur modifiable (pointeur brut)

### ConstIterator

```cpp
using ConstIterator = const T *
```

Alias pour itérateur constant (pointeur brut const)

### NkSpan

```cpp
NKENTSEU_CONSTEXPR NkSpan() NKENTSEU_NOEXCEPT
```

Construit une vue vide pointant vers nullptr

### NkSpan

```cpp
NKENTSEU_CONSTEXPR NkSpan(T *data, SizeType size) NKENTSEU_NOEXCEPT
```

Construit une vue depuis un pointeur et un nombre d'éléments

### NkSpan

```cpp
template <SizeType N> NKENTSEU_CONSTEXPR NkSpan(T (&arr)[N]) NKENTSEU_NOEXCEPT
```

Construit une vue depuis un tableau C statique

### NkSpan

```cpp
template <typename Container> NKENTSEU_CONSTEXPR NkSpan(Container &container) NKENTSEU_NOEXCEPT
```

Construit une vue depuis un conteneur compatible

### NkSpan

```cpp
NKENTSEU_CONSTEXPR NkSpan(const NkSpan &other) NKENTSEU_NOEXCEPT
```

Construit une vue par copie d'une autre vue

### operator=

```cpp
NKENTSEU_CONSTEXPR NkSpan &operator=(const NkSpan &other) NKENTSEU_NOEXCEPT
```

Assigne le contenu d'une autre vue

### operator[]

```cpp
Reference operator[](SizeType index) const NKENTSEU_NOEXCEPT
```

Accède à l'élément à l'index spécifié (avec assertion)

### Front

```cpp
Reference Front() const NKENTSEU_NOEXCEPT
```

Retourne une référence au premier élément de la vue

### Back

```cpp
Reference Back() const NKENTSEU_NOEXCEPT
```

Retourne une référence au dernier élément de la vue

### Data

```cpp
NKENTSEU_CONSTEXPR Pointer Data() const NKENTSEU_NOEXCEPT
```

Retourne le pointeur vers les données sous-jacentes

### begin

```cpp
NKENTSEU_CONSTEXPR Iterator begin() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur vers le premier élément

### end

```cpp
NKENTSEU_CONSTEXPR Iterator end() const NKENTSEU_NOEXCEPT
```

Retourne un itérateur vers la position après le dernier élément

### Size

```cpp
NKENTSEU_CONSTEXPR SizeType Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre d'éléments dans la vue

### SizeBytes

```cpp
NKENTSEU_CONSTEXPR SizeType SizeBytes() const NKENTSEU_NOEXCEPT
```

Retourne la taille totale en octets des données

### Empty

```cpp
NKENTSEU_CONSTEXPR bool Empty() const NKENTSEU_NOEXCEPT
```

Indique si la vue ne contient aucun élément

### First

```cpp
NkSpan First(SizeType count) const
```

Crée une sous-vue contenant les 'count' premiers éléments

### Last

```cpp
NkSpan Last(SizeType count) const
```

Crée une sous-vue contenant les 'count' derniers éléments

### Subspan

```cpp
NkSpan Subspan(SizeType offset, SizeType count) const
```

Crée une sous-vue commençant à 'offset' avec 'count' éléments
