# nkentseu::NkEnumeration

Wrapper type-safe pour énumérations avec opérations optionnelles

`#include "NKCore/NkEnumeration.h"`


## Tutoriels

- NKCore : les types et les outils de base

## Descriptions des méthodes

### NkEnumeration

```cpp
NkEnumeration() noexcept
```

Constructeur par défaut (valeur initialisée à 0)

### NkEnumeration

```cpp
NkEnumeration(EnumType e) noexcept
```

Constructeur depuis une valeur de l'enum

### NkEnumeration

```cpp
NkEnumeration(BASE_TYPE v) noexcept
```

Constructeur depuis une valeur du type de base

### operator type-parameter-0-1

```cpp
operator BASE_TYPE() const noexcept
```

Conversion implicite vers le type de base

### operator type-parameter-0-0

```cpp
operator EnumType() const noexcept
```

Conversion implicite vers le type enum

### HasFlag

```cpp
bool HasFlag(EnumType e) const noexcept
```



### ToString

```cpp
virtual std::string ToString() const
```

Convertit la valeur en représentation string pour débogage

### operator==

```cpp
bool operator==(const NkEnumeration &other) const noexcept
```

Égalité avec un autre NkEnumeration

### operator!=

```cpp
bool operator!=(const NkEnumeration &other) const noexcept
```

Inégalité avec un autre NkEnumeration

### operator==

```cpp
bool operator==(const EnumType &other) const noexcept
```

Égalité avec une valeur de l'enum

### operator!=

```cpp
bool operator!=(const EnumType &other) const noexcept
```

Inégalité avec une valeur de l'enum

## Descriptions des types membres

### BASE_TYPE

```cpp
using BASE_TYPE = BaseType
```

Alias vers le type entier sous-jacent
