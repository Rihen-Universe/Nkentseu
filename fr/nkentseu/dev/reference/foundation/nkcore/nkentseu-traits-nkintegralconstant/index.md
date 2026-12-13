# nkentseu::traits::NkIntegralConstant

Représentation compile-time d'une constante intégrale

`#include "NKCore/NkTraits.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : nkentseu::traits::NkBitSize

## Membres

### value

```cpp
static constexpr T value = V
```

Valeur constante stockée

### value_type

```cpp
using value_type = T
```

Type de la valeur

### type

```cpp
using type = NkIntegralConstant<T, V>
```

Type de cette instanciation

### operator type-parameter-0-0

```cpp
constexpr operator value_type() const noexcept
```

Opérateur de conversion implicite vers T

### operator()

```cpp
constexpr value_type operator()() const noexcept
```

Opérateur d'appel pour obtenir la valeur
