# nkentseu::NkInitializerListHelper

Internal helper for construction from an argument list

`#include "NKContainers/Iterators/NkInitializerList.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### storage

```cpp
T storage[N]
```



### NkInitializerListHelper

```cpp
constexpr NkInitializerListHelper(const T (&arr)[N]) noexcept
```

Constructor from a static array: copies the elements

### operator nkentseu::NkInitializerList<type-parameter-0-0>

```cpp
[[nodiscard]] constexpr operator NkInitializerList<T>() const noexcept
```

Conversion to NkInitializerList<T>
