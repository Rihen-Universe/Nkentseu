# nkentseu::NkDuration



`#include "NKTime/NkDuration.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### NkDuration

```cpp
constexpr NkDuration() noexcept
```

Constructeur par défaut : durée nulle (0 nanoseconde).

### NkDuration

```cpp
constexpr explicit NkDuration(int64 nanoseconds) noexcept
```

Constructeur explicite depuis un nombre de nanosecondes.

### NkDuration

```cpp
constexpr NkDuration(const NkDuration &) noexcept = default
```



### operator=

```cpp
constexpr NkDuration &operator=(const NkDuration &) noexcept = default
```



### FromNanoseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromNanoseconds(int64 ns) noexcept
```

Crée une durée depuis un nombre de nanosecondes.

### FromMicroseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMicroseconds(int64 us) noexcept
```

Crée une durée depuis un nombre de microsecondes (version entière).

### FromMicroseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMicroseconds(float64 us) noexcept
```

Crée une durée depuis un nombre de microsecondes (version flottante).

### FromMilliseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMilliseconds(int64 ms) noexcept
```

Crée une durée depuis un nombre de millisecondes (version entière).

### FromMilliseconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMilliseconds(float64 ms) noexcept
```

Crée une durée depuis un nombre de millisecondes (version flottante).

### FromSeconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromSeconds(int64 s) noexcept
```

Crée une durée depuis un nombre de secondes (version entière).

### FromSeconds

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromSeconds(float64 s) noexcept
```

Crée une durée depuis un nombre de secondes (version flottante).

### FromMinutes

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMinutes(int64 m) noexcept
```

Crée une durée depuis un nombre de minutes (version entière).

### FromMinutes

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromMinutes(float64 m) noexcept
```

Crée une durée depuis un nombre de minutes (version flottante).

### FromHours

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromHours(int64 h) noexcept
```

Crée une durée depuis un nombre d'heures (version entière).

### FromHours

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromHours(float64 h) noexcept
```

Crée une durée depuis un nombre d'heures (version flottante).

### FromDays

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromDays(int64 d) noexcept
```

Crée une durée depuis un nombre de jours (version entière).

### FromDays

```cpp
NKTIME_NODISCARD static constexpr NkDuration FromDays(float64 d) noexcept
```

Crée une durée depuis un nombre de jours (version flottante).

### ToNanoseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToNanoseconds() const noexcept
```



### ToMicroseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToMicroseconds() const noexcept
```



### ToMicrosecondsF

```cpp
NKTIME_NODISCARD constexpr float64 ToMicrosecondsF() const noexcept
```



### ToMilliseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToMilliseconds() const noexcept
```



### ToMillisecondsF

```cpp
NKTIME_NODISCARD constexpr float64 ToMillisecondsF() const noexcept
```



### ToSeconds

```cpp
NKTIME_NODISCARD constexpr int64 ToSeconds() const noexcept
```



### ToSecondsF

```cpp
NKTIME_NODISCARD constexpr float64 ToSecondsF() const noexcept
```



### ToMinutes

```cpp
NKTIME_NODISCARD constexpr int64 ToMinutes() const noexcept
```



### ToMinutesF

```cpp
NKTIME_NODISCARD constexpr float64 ToMinutesF() const noexcept
```



### ToHours

```cpp
NKTIME_NODISCARD constexpr int64 ToHours() const noexcept
```



### ToHoursF

```cpp
NKTIME_NODISCARD constexpr float64 ToHoursF() const noexcept
```



### ToDays

```cpp
NKTIME_NODISCARD constexpr int64 ToDays() const noexcept
```



### ToDaysF

```cpp
NKTIME_NODISCARD constexpr float64 ToDaysF() const noexcept
```



### operator+

```cpp
NKTIME_NODISCARD constexpr NkDuration operator+(const NkDuration &o) const noexcept
```

Addition de deux durées.

### operator-

```cpp
NKTIME_NODISCARD constexpr NkDuration operator-(const NkDuration &o) const noexcept
```

Soustraction de deux durées.

### operator*

```cpp
NKTIME_NODISCARD constexpr NkDuration operator*(float64 s) const noexcept
```

Multiplication par un scalaire flottant.

### operator/

```cpp
NKTIME_NODISCARD constexpr NkDuration operator/(float64 s) const noexcept
```

Division par un scalaire flottant.

### operator/

```cpp
NKTIME_NODISCARD constexpr float64 operator/(const NkDuration &o) const noexcept
```

Division de deux durées : retourne le ratio (sans unité).

### operator-

```cpp
NKTIME_NODISCARD constexpr NkDuration operator-() const noexcept
```

Négation unaire : inverse le signe de la durée.

### operator+=

```cpp
constexpr NkDuration &operator+=(const NkDuration &o) noexcept
```

Ajout in-place d'une durée.

### operator-=

```cpp
constexpr NkDuration &operator-=(const NkDuration &o) noexcept
```

Soustraction in-place d'une durée.

### operator*=

```cpp
constexpr NkDuration &operator*=(float64 s) noexcept
```

Multiplication in-place par un scalaire.

### operator/=

```cpp
constexpr NkDuration &operator/=(float64 s) noexcept
```

Division in-place par un scalaire.

### operator==

```cpp
NKTIME_NODISCARD constexpr bool operator==(const NkDuration &o) const noexcept
```

Égalité : vrai si les deux durées ont la même valeur en ns.

### operator!=

```cpp
NKTIME_NODISCARD constexpr bool operator!=(const NkDuration &o) const noexcept
```

Inégalité : inverse de operator==

### operator<

```cpp
NKTIME_NODISCARD constexpr bool operator<(const NkDuration &o) const noexcept
```

Infériorité stricte : vrai si cette durée est plus courte.

### operator<=

```cpp
NKTIME_NODISCARD constexpr bool operator<=(const NkDuration &o) const noexcept
```

Infériorité ou égalité

### operator>

```cpp
NKTIME_NODISCARD constexpr bool operator>(const NkDuration &o) const noexcept
```

Supériorité stricte : vrai si cette durée est plus longue.

### operator>=

```cpp
NKTIME_NODISCARD constexpr bool operator>=(const NkDuration &o) const noexcept
```

Supériorité ou égalité

### Abs

```cpp
NKTIME_NODISCARD constexpr NkDuration Abs() const noexcept
```

Retourne la valeur absolue de cette durée (toujours positive).

### IsNegative

```cpp
NKTIME_NODISCARD constexpr bool IsNegative() const noexcept
```

Teste si cette durée est négative.

### IsZero

```cpp
NKTIME_NODISCARD constexpr bool IsZero() const noexcept
```

Teste si cette durée est nulle.

### IsPositive

```cpp
NKTIME_NODISCARD constexpr bool IsPositive() const noexcept
```

Teste si cette durée est positive.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Formatage automatique avec unité adaptative. Choisit l'unité la plus lisible (ns/us/ms/s/min/h/d).

### ToStringPrecise

```cpp
NKTIME_NODISCARD NkString ToStringPrecise() const
```

Formatage précis : toujours en nanosecondes. Utile pour le logging debug ou les comparaisons exactes.

### Zero

```cpp
NKTIME_NODISCARD static constexpr NkDuration Zero() noexcept
```

Durée nulle (0 nanoseconde).

### Max

```cpp
NKTIME_NODISCARD static constexpr NkDuration Max() noexcept
```

Durée maximale représentable (INT64_MAX nanosecondes).

### Min

```cpp
NKTIME_NODISCARD static constexpr NkDuration Min() noexcept
```

Durée minimale représentable (INT64_MIN nanosecondes).
