# NkInitializerList.h

`#include "NKContainers/Iterators/NkInitializerList.h"`

## Types

- [nkentseu::NkInitializerList](../nkentseu-nkinitializerlist/index.md)
- [nkentseu::NkInitializerListHelper](../nkentseu-nkinitializerlisthelper/index.md)

## Functions

### NkMakeInitializerList

```cpp
template <typename T, typename... Args> [[nodiscard]] constexpr NkInitializerListHelper<T, sizeof...(Args)> NkMakeInitializerList(Args &&...args) noexcept
```

Creates a NkInitializerList from an argument list

### NkMakeInitializerList

```cpp
template <typename T, nkentseu::nk_size N> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList(const T (&arr)[N]) noexcept
```

Creates a NkInitializerList from a static array

### NkMakeInitializerList

```cpp
template <typename T> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList(const T *data, nkentseu::nk_size size) noexcept
```

Creates a NkInitializerList from a pointer + a size

### NkMakeInitializerList

```cpp
template <typename T> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList() noexcept
```

Creates an empty NkInitializerList

### NkMakeInitializerList

```cpp
template <typename T> [[nodiscard]] constexpr NkInitializerList<T> NkMakeInitializerList(std::initializer_list<T> init) noexcept
```

Creates a NkInitializerList from std::initializer_list

### begin

```cpp
template <typename T> [[nodiscard]] constexpr const T *begin(NkInitializerList<T> list) noexcept
```

Free begin() for NkInitializerList

### end

```cpp
template <typename T> [[nodiscard]] constexpr const T *end(NkInitializerList<T> list) noexcept
```

Free end() for NkInitializerList

