# nkentseu::NkInitializerList

Vue en lecture seule sur une séquence contiguë d'éléments

`#include "NKContainers/Iterators/NkInitializerList.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = nkentseu::nk_size
```



### Reference

```cpp
using Reference = const T &
```



### ConstReference

```cpp
using ConstReference = const T &
```



### Pointer

```cpp
using Pointer = const T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```



### Iterator

```cpp
using Iterator = NkConstIterator<T>
```



### ConstIterator

```cpp
using ConstIterator = NkConstIterator<T>
```



### ReverseIterator

```cpp
using ReverseIterator = NkReverseIterator<ConstIterator>
```



### ConstReverseIterator

```cpp
using ConstReverseIterator = ReverseIterator
```



### NkInitializerList

```cpp
constexpr NkInitializerList() noexcept
```

Constructeur par défaut : liste vide

### NkInitializerList

```cpp
constexpr NkInitializerList(const T *first, const T *last) noexcept
```

Constructeur depuis plage de pointeurs [first, last)

### NkInitializerList

```cpp
constexpr NkInitializerList(const T *data, SizeType size) noexcept
```

Constructeur depuis pointeur + taille

### NkInitializerList

```cpp
template <nkentseu::nk_size N> constexpr NkInitializerList(const T (&arr)[N]) noexcept
```

Constructeur depuis tableau statique

### NkInitializerList

```cpp
constexpr NkInitializerList(std::initializer_list<T> init) noexcept
```

Constructeur depuis std::initializer_list (interop STL)

### Begin

```cpp
[[nodiscard]] constexpr Iterator Begin() const noexcept
```

Itérateur constant vers le premier élément

### End

```cpp
[[nodiscard]] constexpr Iterator End() const noexcept
```

Itérateur constant vers après le dernier élément

### CBegin

```cpp
[[nodiscard]] constexpr ConstIterator CBegin() const noexcept
```

Alias CBegin() pour compatibilité STL

### CEnd

```cpp
[[nodiscard]] constexpr ConstIterator CEnd() const noexcept
```

Alias CEnd() pour compatibilité STL

### RBegin

```cpp
[[nodiscard]] constexpr ReverseIterator RBegin() const noexcept
```

Itérateur inverse vers le dernier élément

### REnd

```cpp
[[nodiscard]] constexpr ReverseIterator REnd() const noexcept
```

Itérateur inverse vers avant le premier élément

### CRBegin

```cpp
[[nodiscard]] constexpr ConstReverseIterator CRBegin() const noexcept
```

Alias CRBegin() pour compatibilité STL

### CREnd

```cpp
[[nodiscard]] constexpr ConstReverseIterator CREnd() const noexcept
```

Alias CREnd() pour compatibilité STL

### Data

```cpp
[[nodiscard]] constexpr const T *Data() const noexcept
```

Pointeur vers le premier élément (ou nullptr si vide)

### Size

```cpp
[[nodiscard]] constexpr SizeType Size() const noexcept
```

Nombre d'éléments dans la liste

### Empty

```cpp
[[nodiscard]] constexpr bool Empty() const noexcept
```

Teste si la liste est vide

### Front

```cpp
[[nodiscard]] constexpr Reference Front() const noexcept
```

Référence au premier élément (undefined si Empty())

### Back

```cpp
[[nodiscard]] constexpr Reference Back() const noexcept
```

Référence au dernier élément (undefined si Empty())

### operator[]

```cpp
[[nodiscard]] constexpr Reference operator[](SizeType index) const noexcept
```

Accès par index (sans bounds checking)

### operator==

```cpp
[[nodiscard]] constexpr bool operator==(const NkInitializerList &other) const noexcept
```

Égalité élément par élément

### operator!=

```cpp
[[nodiscard]] constexpr bool operator!=(const NkInitializerList &other) const noexcept
```

Non-égalité : inverse de operator==

### operator=

```cpp
constexpr NkInitializerList &operator=(const NkInitializerList &other) noexcept
```

Assignation depuis une autre NkInitializerList

### operator=

```cpp
constexpr NkInitializerList &operator=(std::initializer_list<T> init) noexcept
```

Assignation depuis std::initializer_list (non-const ref)

### operator=

```cpp
constexpr NkInitializerList &operator=(const std::initializer_list<T> &init) noexcept
```

Assignation depuis std::initializer_list (const ref)
