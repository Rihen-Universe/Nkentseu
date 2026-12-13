# nkentseu::Byte

Wrapper type-safe pour opérations bitwise sur octets

`#include "NKCore/NkTypes.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### Value

```cpp
enum Value : uint8
```

Valeurs hexadécimales prédéfinies pour commodité

### value

```cpp
uint8 value
```

Valeur brute stockée

### Byte

```cpp
constexpr explicit Byte(uint8 v) noexcept
```

Constructeur explicite depuis uint8

### Byte

```cpp
constexpr Byte() noexcept
```

Constructeur par défaut (valeur 0)

### operator|

```cpp
constexpr Byte operator|(Byte b) const noexcept
```

OU bitwise

### operator&

```cpp
constexpr Byte operator&(Byte b) const noexcept
```

ET bitwise

### operator^

```cpp
constexpr Byte operator^(Byte b) const noexcept
```

OU exclusif bitwise

### operator~

```cpp
constexpr Byte operator~() const noexcept
```

NON bitwise

### operator<<

```cpp
template <typename T> constexpr Byte operator<<(T shift) const noexcept
```

Décalage à gauche

### operator>>

```cpp
template <typename T> constexpr Byte operator>>(T shift) const noexcept
```

Décalage à droite

### from

```cpp
template <typename T> static constexpr Byte from(T v) noexcept
```

Conversion sécurisée depuis n'importe quel type entier

### operator type-parameter-0-0

```cpp
template <typename T> constexpr explicit operator T() const noexcept
```

Opérateur de conversion explicite vers n'importe quel type
