# nkentseu::NkTimeSpan



`#include "NKTime/NkTimeSpan.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### NkTimeSpan

```cpp
NkTimeSpan() noexcept
```

Constructeur par défaut : durée nulle (0 nanoseconde).

### NkTimeSpan

```cpp
NkTimeSpan(int64 days, int64 hours, int64 minutes, int64 seconds, int64 milliseconds = 0, int64 nanoseconds = 0) noexcept
```

Construit une durée depuis ses composants décomposés.

### NkTimeSpan

```cpp
constexpr explicit NkTimeSpan(int64 totalNanoseconds) noexcept
```

Construit depuis un total de nanosecondes.

### NkTimeSpan

```cpp
NkTimeSpan(const NkTimeSpan &) noexcept = default
```



### operator=

```cpp
NkTimeSpan &operator=(const NkTimeSpan &) noexcept = default
```



### FromDays

```cpp
NKTIME_NODISCARD static NkTimeSpan FromDays(int64 days) noexcept
```

Crée une durée depuis un nombre de jours.

### FromHours

```cpp
NKTIME_NODISCARD static NkTimeSpan FromHours(int64 hours) noexcept
```

Crée une durée depuis un nombre d'heures.

### FromMinutes

```cpp
NKTIME_NODISCARD static NkTimeSpan FromMinutes(int64 minutes) noexcept
```

Crée une durée depuis un nombre de minutes.

### FromSeconds

```cpp
NKTIME_NODISCARD static NkTimeSpan FromSeconds(int64 seconds) noexcept
```

Crée une durée depuis un nombre de secondes.

### FromMilliseconds

```cpp
NKTIME_NODISCARD static NkTimeSpan FromMilliseconds(int64 milliseconds) noexcept
```

Crée une durée depuis un nombre de millisecondes.

### FromNanoseconds

```cpp
NKTIME_NODISCARD static NkTimeSpan FromNanoseconds(int64 nanoseconds) noexcept
```

Crée une durée depuis un nombre de nanosecondes.

### GetDays

```cpp
NKTIME_NODISCARD int64 GetDays() const noexcept
```



### GetHours

```cpp
NKTIME_NODISCARD int64 GetHours() const noexcept
```



### GetMinutes

```cpp
NKTIME_NODISCARD int64 GetMinutes() const noexcept
```



### GetSeconds

```cpp
NKTIME_NODISCARD int64 GetSeconds() const noexcept
```



### GetMilliseconds

```cpp
NKTIME_NODISCARD int64 GetMilliseconds() const noexcept
```



### GetNanoseconds

```cpp
NKTIME_NODISCARD int64 GetNanoseconds() const noexcept
```



### ToNanoseconds

```cpp
NKTIME_NODISCARD constexpr int64 ToNanoseconds() const noexcept
```



### ToSeconds

```cpp
NKTIME_NODISCARD double ToSeconds() const noexcept
```



### operator+

```cpp
NKTIME_NODISCARD NkTimeSpan operator+(const NkTimeSpan &o) const noexcept
```

Addition de deux durées.

### operator-

```cpp
NKTIME_NODISCARD NkTimeSpan operator-(const NkTimeSpan &o) const noexcept
```

Soustraction de deux durées.

### operator*

```cpp
NKTIME_NODISCARD NkTimeSpan operator*(double factor) const noexcept
```

Multiplication par un facteur scalaire.

### operator/

```cpp
NKTIME_NODISCARD NkTimeSpan operator/(double divisor) const noexcept
```

Division par un diviseur scalaire.

### operator+=

```cpp
NkTimeSpan &operator+=(const NkTimeSpan &o) noexcept
```

Ajout in-place d'une durée.

### operator-=

```cpp
NkTimeSpan &operator-=(const NkTimeSpan &o) noexcept
```

Soustraction in-place d'une durée.

### operator*=

```cpp
NkTimeSpan &operator*=(double factor) noexcept
```

Multiplication in-place par un scalaire.

### operator/=

```cpp
NkTimeSpan &operator/=(double divisor) noexcept
```

Division in-place par un scalaire.

### Add

```cpp
NkTimeSpan &Add(const NkTimeSpan &o) noexcept
```

Ajoute une durée à cet intervalle.

### Subtract

```cpp
NkTimeSpan &Subtract(const NkTimeSpan &o) noexcept
```

Soustrait une durée de cet intervalle.

### Multiply

```cpp
NkTimeSpan &Multiply(double factor) noexcept
```

Multiplie cette durée par un facteur.

### Divide

```cpp
NkTimeSpan &Divide(double divisor) noexcept
```

Divise cette durée par un diviseur.

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkTimeSpan &o) const noexcept
```

Égalité : vrai si les totaux en ns sont identiques.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkTimeSpan &o) const noexcept
```

Inégalité : inverse de operator==

### operator<

```cpp
NKTIME_NODISCARD bool operator<(const NkTimeSpan &o) const noexcept
```

Infériorité stricte : vrai si cette durée est plus courte.

### operator<=

```cpp
NKTIME_NODISCARD bool operator<=(const NkTimeSpan &o) const noexcept
```

Infériorité ou égalité

### operator>

```cpp
NKTIME_NODISCARD bool operator>(const NkTimeSpan &o) const noexcept
```

Supériorité stricte : vrai si cette durée est plus longue.

### operator>=

```cpp
NKTIME_NODISCARD bool operator>=(const NkTimeSpan &o) const noexcept
```

Supériorité ou égalité

### GetTime

```cpp
NKTIME_NODISCARD NkTime GetTime() const noexcept
```

Extrait la partie horaire de la durée (modulo 24h).

### GetDate

```cpp
NKTIME_NODISCARD NkDate GetDate() const noexcept
```

Extrait la partie calendaire depuis l'époque Unix.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Convertit cette durée en chaîne formatée lisible. Format : "[±][Xd ][HH:]MM:SS[.mmm[.nnnnnn]]"
