# NkString.h

`#include "NKContainers/String/NkString.h"`

## Types

- [nkentseu::NkString](../nkentseu-nkstring/index.md)

## Fonctions

### operator+

```cpp
NkString operator+(const NkString &lhs, const NkString &rhs)
```

Concatène deux NkString

### operator+

```cpp
NkString operator+(const NkString &lhs, const char *rhs)
```

Concatène NkString + chaîne C

### operator+

```cpp
NkString operator+(const char *lhs, const NkString &rhs)
```

Concatène chaîne C + NkString

### operator+

```cpp
NkString operator+(const NkString &lhs, char rhs)
```

Concatène NkString + caractère unique

### operator+

```cpp
NkString operator+(char lhs, const NkString &rhs)
```

Concatène caractère unique + NkString

### operator==

```cpp
bool operator==(const NkString &lhs, const NkString &rhs) noexcept
```

Teste l'égalité binaire entre deux NkString

### operator==

```cpp
bool operator==(const NkString &lhs, const char *rhs) noexcept
```

Teste l'égalité NkString vs chaîne C

### operator!=

```cpp
bool operator!=(const NkString &lhs, const NkString &rhs) noexcept
```

Teste la différence entre deux NkString

### operator!=

```cpp
bool operator!=(const NkString &lhs, const char *rhs) noexcept
```

Teste la différence NkString vs chaîne C

### operator<

```cpp
bool operator<(const NkString &lhs, const NkString &rhs) noexcept
```

Comparaison inférieure lexicographique

### operator<=

```cpp
bool operator<=(const NkString &lhs, const NkString &rhs) noexcept
```

Comparaison inférieure ou égale lexicographique

### operator>

```cpp
bool operator>(const NkString &lhs, const NkString &rhs) noexcept
```

Comparaison supérieure lexicographique

### operator>=

```cpp
bool operator>=(const NkString &lhs, const NkString &rhs) noexcept
```

Comparaison supérieure ou égale lexicographique

