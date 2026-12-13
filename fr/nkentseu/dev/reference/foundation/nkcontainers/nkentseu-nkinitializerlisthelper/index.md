# nkentseu::NkInitializerListHelper

Helper interne pour construction depuis liste d'arguments

`#include "NKContainers/Iterators/NkInitializerList.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### storage

```cpp
T storage[N]
```



### NkInitializerListHelper

```cpp
constexpr NkInitializerListHelper(const T (&arr)[N]) noexcept
```

Constructeur depuis tableau statique : copie les éléments

### operator nkentseu::NkInitializerList<type-parameter-0-0>

```cpp
[[nodiscard]] constexpr operator NkInitializerList<T>() const noexcept
```

Conversion vers NkInitializerList<T>
