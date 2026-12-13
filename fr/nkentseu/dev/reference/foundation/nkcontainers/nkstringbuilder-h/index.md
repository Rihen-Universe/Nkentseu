# NkStringBuilder.h

`#include "NKContainers/String/NkStringBuilder.h"`

## Types

- [nkentseu::NkStringBuilder](../nkentseu-nkstringbuilder/index.md)

## Fonctions

### operator==

```cpp
inline bool operator==(const NkStringBuilder &lhs, const NkStringBuilder &rhs) noexcept
```

Teste l'égalité binaire entre deux NkStringBuilder

### operator!=

```cpp
inline bool operator!=(const NkStringBuilder &lhs, const NkStringBuilder &rhs) noexcept
```

Teste la différence entre deux NkStringBuilder

### operator==

```cpp
inline bool operator==(const NkStringBuilder &lhs, NkStringView rhs) noexcept
```

Teste l'égalité NkStringBuilder vs NkStringView

### operator!=

```cpp
inline bool operator!=(const NkStringBuilder &lhs, NkStringView rhs) noexcept
```

Teste la différence NkStringBuilder vs NkStringView

### operator==

```cpp
inline bool operator==(NkStringView lhs, const NkStringBuilder &rhs) noexcept
```

Teste l'égalité NkStringView vs NkStringBuilder (symétrique)

### operator!=

```cpp
inline bool operator!=(NkStringView lhs, const NkStringBuilder &rhs) noexcept
```

Teste la différence NkStringView vs NkStringBuilder (symétrique)

### operator+

```cpp
inline NkStringBuilder operator+(const NkStringBuilder &lhs, NkStringView rhs)
```

Concatène un NkStringBuilder avec une NkStringView

### operator+

```cpp
inline NkStringBuilder operator+(NkStringView lhs, const NkStringBuilder &rhs)
```

Concatène une NkStringView avec un NkStringBuilder

### operator+

```cpp
inline NkStringBuilder operator+(const NkStringBuilder &lhs, const NkStringBuilder &rhs)
```

Concatène deux NkStringBuilder

