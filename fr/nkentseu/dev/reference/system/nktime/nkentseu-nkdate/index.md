# nkentseu::NkDate



`#include "NKTime/NkDate.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### NkDate

```cpp
NkDate() noexcept
```

Initialise avec la date système locale courante.

### NkDate

```cpp
NkDate(int32 year, int32 month, int32 day)
```

Construit une date spécifique avec validation automatique.

### NkDate

```cpp
NkDate(const NkDate &) noexcept = default
```



### operator=

```cpp
NkDate &operator=(const NkDate &) noexcept = default
```



### GetYear

```cpp
NKTIME_NODISCARD int32 GetYear() const noexcept
```



### GetMonth

```cpp
NKTIME_NODISCARD int32 GetMonth() const noexcept
```



### GetDay

```cpp
NKTIME_NODISCARD int32 GetDay() const noexcept
```



### SetYear

```cpp
void SetYear(int32 year)
```

Définit l'année. Doit être dans [1601, 30827].

### SetMonth

```cpp
void SetMonth(int32 month)
```

Définit le mois. Doit être dans [1, 12].

### SetDay

```cpp
void SetDay(int32 day)
```

Définit le jour. Doit être valide pour le mois/année courants.

### GetCurrent

```cpp
NKTIME_NODISCARD static NkDate GetCurrent()
```

Obtient la date système locale actuelle.

### DaysInMonth

```cpp
NKTIME_NODISCARD static int32 DaysInMonth(int32 year, int32 month)
```

Calcule le nombre de jours dans un mois donné.

### IsLeapYear

```cpp
NKTIME_NODISCARD static bool IsLeapYear(int32 year) noexcept
```

Détermine si une année est bissextile selon le calendrier grégorien.

### ToString

```cpp
NKTIME_NODISCARD NkString ToString() const
```

Convertit cette date en chaîne formatée ISO 8601. Format : "YYYY-MM-DD" avec zéros de remplissage.

### GetMonthName

```cpp
NKTIME_NODISCARD NkString GetMonthName() const
```

Obtient le nom du mois en français.

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkDate &o) const noexcept
```

Égalité : vrai si année, mois et jour sont identiques.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkDate &o) const noexcept
```

Inégalité : inverse de operator==

### operator<

```cpp
NKTIME_NODISCARD bool operator<(const NkDate &o) const noexcept
```

Infériorité stricte : vrai si cette date est antérieure.

### operator<=

```cpp
NKTIME_NODISCARD bool operator<=(const NkDate &o) const noexcept
```

Infériorité ou égalité

### operator>

```cpp
NKTIME_NODISCARD bool operator>(const NkDate &o) const noexcept
```

Supériorité stricte : vrai si cette date est postérieure.

### operator>=

```cpp
NKTIME_NODISCARD bool operator>=(const NkDate &o) const noexcept
```

Supériorité ou égalité
