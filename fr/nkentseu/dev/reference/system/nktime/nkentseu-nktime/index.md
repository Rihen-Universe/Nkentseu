# nkentseu::NkTime



`#include "NKTime/NkTimes.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### NkTime

```cpp
NkTime() noexcept
```

Initialise tous les composants à zéro (représente minuit).

### NkTime

```cpp
NkTime(int32 hour, int32 minute, int32 second, int32 millisecond = 0, int32 nanosecond = 0)
```

Constructeur avec paramètres explicites pour chaque composant.

### NkTime

```cpp
explicit NkTime(int64 totalNanoseconds) noexcept
```

Construit depuis un total de nanosecondes écoulées depuis minuit.

### NkTime

```cpp
NkTime(const NkTime &) noexcept = default
```



### operator=

```cpp
NkTime &operator=(const NkTime &) noexcept = default
```



### GetHour

```cpp
NKTIME_NODISCARD int32 GetHour() const noexcept
```



### GetMinute

```cpp
NKTIME_NODISCARD int32 GetMinute() const noexcept
```



### GetSecond

```cpp
NKTIME_NODISCARD int32 GetSecond() const noexcept
```



### GetMillisecond

```cpp
NKTIME_NODISCARD int32 GetMillisecond() const noexcept
```



### GetNanosecond

```cpp
NKTIME_NODISCARD int32 GetNanosecond() const noexcept
```



### SetHour

```cpp
void SetHour(int32 hour)
```

Définit l'heure. Doit être dans [0, 23].

### SetMinute

```cpp
void SetMinute(int32 minute)
```

Définit la minute. Doit être dans [0, 59].

### SetSecond

```cpp
void SetSecond(int32 second)
```

Définit la seconde. Doit être dans [0, 59].

### SetMillisecond

```cpp
void SetMillisecond(int32 millis)
```

Définit la milliseconde. Doit être dans [0, 999].

### SetNanosecond

```cpp
void SetNanosecond(int32 nano)
```

Définit la nanoseconde. Doit être dans [0, 999999].

### operator+=

```cpp
NkTime &operator+=(const NkTime &o) noexcept
```

Ajoute une durée à cet instant. Gère les dépassements de jour.

### operator-=

```cpp
NkTime &operator-=(const NkTime &o) noexcept
```

Soustrait une durée de cet instant. Gère les valeurs négatives.

### operator+

```cpp
NKTIME_NODISCARD NkTime operator+(const NkTime &o) const noexcept
```

Retourne un nouvel instant résultant de l'addition.

### operator-

```cpp
NKTIME_NODISCARD NkTime operator-(const NkTime &o) const noexcept
```

Retourne un nouvel instant résultant de la soustraction.

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkTime &o) const noexcept
```

Égalité : vrai si tous les composants sont identiques.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkTime &o) const noexcept
```

Inégalité : inverse de operator==

### operator<

```cpp
NKTIME_NODISCARD bool operator<(const NkTime &o) const noexcept
```

Infériorité stricte : vrai si cet instant est avant l'autre.

### operator<=

```cpp
NKTIME_NODISCARD bool operator<=(const NkTime &o) const noexcept
```

Infériorité ou égalité

### operator>

```cpp
NKTIME_NODISCARD bool operator>(const NkTime &o) const noexcept
```

Supériorité stricte : vrai si cet instant est après l'autre.

### operator>=

```cpp
NKTIME_NODISCARD bool operator>=(const NkTime &o) const noexcept
```

Supériorité ou égalité

### operator float

```cpp
explicit operator float() const noexcept
```

Conversion vers float : secondes avec précision milliseconde.

### operator double

```cpp
explicit operator double() const noexcept
```

Conversion vers double : secondes avec précision nanoseconde.

### operator long long

```cpp
explicit operator int64() const noexcept
```

Conversion vers int64 : nanosecondes totales depuis minuit.

### GetCurrent

```cpp
NKTIME_NODISCARD static NkTime GetCurrent()
```

Obtient l'heure système locale actuelle avec précision nanoseconde.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Convertit cet instant en chaîne formatée ISO 8601 étendu. Format : "HH:MM:SS.mmm.nnnnnn"
