# nkentseu::math::NkAngleT

Classe template pour la manipulation d'angles avec précision configurable

`#include "NKMath/NkAngle.h"`


## Descriptions des méthodes

### NkAngleT

```cpp
constexpr NkAngleT() noexcept
```

Constructeur par défaut : angle nul (0°)

### NkAngleT

```cpp
explicit constexpr NkAngleT(Precision degrees) noexcept
```

Constructeur depuis une valeur en degrés avec wrapping automatique

### NkAngleT

```cpp
NkAngleT(const NkAngleT &) noexcept = default
```

Constructeur de copie par défaut

### NkAngleT

```cpp
NkAngleT(NkAngleT &&) noexcept = default
```

Constructeur de déplacement par défaut

### operator=

```cpp
NkAngleT &operator=(const NkAngleT &) noexcept = default
```

Opérateur d'affectation par copie par défaut

### operator=

```cpp
NkAngleT &operator=(NkAngleT &&) noexcept = default
```

Opérateur d'affectation par déplacement par défaut

### ~NkAngleT

```cpp
~NkAngleT() noexcept = default
```

Destructeur par défaut

### FromRad

```cpp
static NkAngleT FromRad(Precision radians) noexcept
```

Crée un NkAngleT depuis une valeur en radians

### FromRadian

```cpp
static NkAngleT FromRadian(Precision radians) noexcept
```

Alias legacy pour FromRad (compatibilité code ancien)

### FromDeg

```cpp
static NkAngleT FromDeg(Precision degrees) noexcept
```

Crée un NkAngleT depuis une valeur en DEGRES (le pendant de FromRad)

### Deg

```cpp
Precision Deg() const noexcept
```

Retourne la valeur de l'angle en degrés

### Rad

```cpp
Precision Rad() const noexcept
```

Retourne la valeur de l'angle en radians (calculé à la demande)

### Deg

```cpp
void Deg(Precision d) noexcept
```

Modifie la valeur de l'angle en degrés avec wrapping automatique

### Rad

```cpp
void Rad(Precision r) noexcept
```

Modifie la valeur de l'angle en radians avec wrapping automatique

### operator type-parameter-0-0

```cpp
explicit operator Precision() const noexcept
```

Conversion implicite vers Precision (valeur en degrés)

### operator-

```cpp
NkAngleT operator-() const noexcept
```

Négation unaire : retourne l'angle opposé

### operator+

```cpp
NkAngleT operator+(const NkAngleT &o) const noexcept
```



### operator-

```cpp
NkAngleT operator-(const NkAngleT &o) const noexcept
```



### operator*

```cpp
NkAngleT operator*(const NkAngleT &o) const noexcept
```



### operator/

```cpp
NkAngleT operator/(const NkAngleT &o) const noexcept
```



### operator+=

```cpp
NkAngleT &operator+=(const NkAngleT &o) noexcept
```



### operator-=

```cpp
NkAngleT &operator-=(const NkAngleT &o) noexcept
```



### operator*=

```cpp
NkAngleT &operator*=(const NkAngleT &o) noexcept
```



### operator/=

```cpp
NkAngleT &operator/=(const NkAngleT &o) noexcept
```



### operator+

```cpp
NkAngleT operator+(Precision d) const noexcept
```



### operator-

```cpp
NkAngleT operator-(Precision d) const noexcept
```



### operator*

```cpp
NkAngleT operator*(Precision s) const noexcept
```



### operator/

```cpp
NkAngleT operator/(Precision s) const noexcept
```



### operator+=

```cpp
NkAngleT &operator+=(Precision d) noexcept
```



### operator-=

```cpp
NkAngleT &operator-=(Precision d) noexcept
```



### operator*=

```cpp
NkAngleT &operator*=(Precision s) noexcept
```



### operator/=

```cpp
NkAngleT &operator/=(Precision s) noexcept
```



### operator++

```cpp
NkAngleT &operator++() noexcept
```



### operator--

```cpp
NkAngleT &operator--() noexcept
```



### operator++

```cpp
NkAngleT operator++(int) noexcept
```



### operator--

```cpp
NkAngleT operator--(int) noexcept
```



### ToString

```cpp
NkString ToString() const
```



### Save

```cpp
usize Save(void *buffer, usize bufferSize) const noexcept
```

Sérialise l'angle dans un buffer binaire

### Load

```cpp
bool Load(const void *buffer, usize bufferSize) noexcept
```

Désérialise un angle depuis un buffer binaire

### SerializedSize

```cpp
static constexpr usize SerializedSize() noexcept
```

Retourne la taille requise pour la sérialisation binaire

## Descriptions des constantes

### kEpsilon

```cpp
static constexpr Precision kEpsilon = sizeof(Precision) == sizeof(float32) ? constants::kCompareAbsEpsilonF : constants::kCompareAbsEpsilonD
```

Epsilon de comparaison adapté à la précision

### kDegToRad

```cpp
static constexpr Precision kDegToRad = sizeof(Precision) == sizeof(float32) ? static_cast<Precision>(constants::kPiF / 180.0f) : static_cast<Precision>(constants::kPi / 180.0)
```

Facteur de conversion degrés → radians pour cette précision

### kRadToDeg

```cpp
static constexpr Precision kRadToDeg = sizeof(Precision) == sizeof(float32) ? static_cast<Precision>(180.0f / constants::kPiF) : static_cast<Precision>(180.0 / constants::kPi)
```

Facteur de conversion radians → degrés pour cette précision

## Descriptions des types membres

### PrecisionType

```cpp
using PrecisionType = Precision
```

Type de précision utilisé par cette instance
