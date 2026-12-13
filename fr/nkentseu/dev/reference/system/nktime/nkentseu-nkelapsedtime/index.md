# nkentseu::NkElapsedTime



`#include "NKTime/NkElapsedTime.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des propriétés

### nanoseconds

```cpp
float64 nanoseconds
```



### microseconds

```cpp
float64 microseconds
```



### milliseconds

```cpp
float64 milliseconds
```



### seconds

```cpp
float64 seconds
```



## Descriptions des méthodes

### NkElapsedTime

```cpp
constexpr NkElapsedTime() noexcept
```

Constructeur par défaut : durée nulle dans toutes les unités.

### FromNanoseconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromNanoseconds(float64 ns) noexcept
```

Crée une durée depuis un nombre de nanosecondes.

### FromMicroseconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromMicroseconds(float64 us) noexcept
```

Crée une durée depuis un nombre de microsecondes.

### FromMilliseconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromMilliseconds(float64 ms) noexcept
```

Crée une durée depuis un nombre de millisecondes.

### FromSeconds

```cpp
NKTIME_NODISCARD static constexpr NkElapsedTime FromSeconds(float64 s) noexcept
```

Crée une durée depuis un nombre de secondes.

### ToNanoseconds

```cpp
NKTIME_NODISCARD constexpr float64 ToNanoseconds() const noexcept
```



### ToMicroseconds

```cpp
NKTIME_NODISCARD constexpr float64 ToMicroseconds() const noexcept
```



### ToMilliseconds

```cpp
NKTIME_NODISCARD constexpr float64 ToMilliseconds() const noexcept
```



### ToSeconds

```cpp
NKTIME_NODISCARD constexpr float64 ToSeconds() const noexcept
```



### operator+

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator+(const NkElapsedTime &rhs) const noexcept
```

Addition de deux durées mesurées.

### operator-

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator-(const NkElapsedTime &rhs) const noexcept
```

Soustraction de deux durées mesurées.

### operator+=

```cpp
constexpr NkElapsedTime &operator+=(const NkElapsedTime &rhs) noexcept
```

Addition in-place : modifie cet objet.

### operator-=

```cpp
constexpr NkElapsedTime &operator-=(const NkElapsedTime &rhs) noexcept
```

Soustraction in-place : modifie cet objet.

### operator*

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator*(float64 factor) const noexcept
```

Multiplication par un facteur scalaire.

### operator/

```cpp
NKTIME_NODISCARD constexpr NkElapsedTime operator/(float64 divisor) const noexcept
```

Division par un diviseur scalaire.

### operator==

```cpp
NKTIME_NODISCARD constexpr bool operator==(const NkElapsedTime &rhs) const noexcept
```

Égalité : vrai si les nanosecondes sont identiques.

### operator!=

```cpp
NKTIME_NODISCARD constexpr bool operator!=(const NkElapsedTime &rhs) const noexcept
```

Inégalité : inverse de operator==

### operator<

```cpp
NKTIME_NODISCARD constexpr bool operator<(const NkElapsedTime &rhs) const noexcept
```

Infériorité stricte : vrai si cette durée est plus courte.

### operator<=

```cpp
NKTIME_NODISCARD constexpr bool operator<=(const NkElapsedTime &rhs) const noexcept
```

Infériorité ou égalité

### operator>

```cpp
NKTIME_NODISCARD constexpr bool operator>(const NkElapsedTime &rhs) const noexcept
```

Supériorité stricte : vrai si cette durée est plus longue.

### operator>=

```cpp
NKTIME_NODISCARD constexpr bool operator>=(const NkElapsedTime &rhs) const noexcept
```

Supériorité ou égalité

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Formatage automatique avec unité adaptative. Choisit l'unité la plus lisible (ns/us/ms/s).
