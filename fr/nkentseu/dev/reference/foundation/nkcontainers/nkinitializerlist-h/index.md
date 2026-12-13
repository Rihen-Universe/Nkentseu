# NkInitializerList.h

`#include "NKContainers/Iterators/NkInitializerList.h"`

## Types

- [nkentseu::NkInitializerList](../nkentseu-nkinitializerlist/index.md)
- [nkentseu::NkInitializerListHelper](../nkentseu-nkinitializerlisthelper/index.md)

## Fonctions

### NkMakeInitializerList

```cpp
template <typename T, typename... Args> [[nodiscard]] constexpr NkInitializerListHelper<T, sizeof...(Args)> NkMakeInitializerList(Args &&...args) noexcept
```

Crée une NkInitializerList depuis une liste d'arguments

### NkMakeInitializerList

```cpp
template <typename T, nkentseu::nk_size N> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList(const T (&arr)[N]) noexcept
```

Crée une NkInitializerList depuis un tableau statique

### NkMakeInitializerList

```cpp
template <typename T> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList(const T *data, nkentseu::nk_size size) noexcept
```

Crée une NkInitializerList depuis pointeur + taille

### NkMakeInitializerList

```cpp
template <typename T> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList() noexcept
```

Crée une NkInitializerList vide

### NkMakeInitializerList

```cpp
template <typename T> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList(std::initializer_list<T> init) noexcept
```

Crée une NkInitializerList depuis std::initializer_list

### begin

```cpp
template <typename T> [[nodiscard]] constexpr const T *begin(NkInitializerList<T> list) noexcept
```

begin() libre pour NkInitializerList

### end

```cpp
template <typename T> [[nodiscard]] constexpr const T *end(NkInitializerList<T> list) noexcept
```

end() libre pour NkInitializerList

