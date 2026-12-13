# nkentseu::NkTimeZone



`#include "NKTime/NkTimeZone.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des méthodes

### GetLocal

```cpp
NKTIME_NODISCARD static NkTimeZone GetLocal() noexcept
```

Obtient le fuseau système local.

### GetUtc

```cpp
NKTIME_NODISCARD static NkTimeZone GetUtc() noexcept
```

Obtient le fuseau UTC fixe.

### FromName

```cpp
NKTIME_NODISCARD static NkTimeZone FromName(const NkString &ianaName) noexcept
```

Crée un fuseau depuis un nom IANA ou un offset fixe.

### ToLocal

```cpp
NKTIME_NODISCARD NkTime ToLocal(const NkTime &utcTime, const NkDate &refDate) const noexcept
```

Convertit un temps UTC en temps local.

### ToUtc

```cpp
NKTIME_NODISCARD NkTime ToUtc(const NkTime &localTime, const NkDate &refDate) const noexcept
```

Convertit un temps local en UTC.

### ToLocal

```cpp
NKTIME_NODISCARD NkDate ToLocal(const NkDate &utcDate) const noexcept
```

Convertit une date UTC en date locale.

### ToUtc

```cpp
NKTIME_NODISCARD NkDate ToUtc(const NkDate &localDate) const noexcept
```

Convertit une date locale en UTC.

### GetName

```cpp
NKTIME_NODISCARD const NkString &GetName() const noexcept
```

Obtient le nom descriptif du fuseau.

### GetKind

```cpp
NKTIME_NODISCARD NkKind GetKind() const noexcept
```

Obtient le type de fuseau.

### GetFixedOffsetSeconds

```cpp
NKTIME_NODISCARD int32 GetFixedOffsetSeconds() const noexcept
```

Obtient l'offset fixe en secondes (pour le mode NK_FIXED_OFFSET).

### GetUtcOffset

```cpp
NKTIME_NODISCARD NkTimeSpan GetUtcOffset(const NkDate &date) const noexcept
```

Obtient l'offset UTC pour une date donnée.

### IsDaylightSavingTime

```cpp
NKTIME_NODISCARD bool IsDaylightSavingTime(const NkDate &date) const noexcept
```

Vérifie si la date tombe en heure d'été (DST).

### operator==

```cpp
NKTIME_NODISCARD bool operator==(const NkTimeZone &o) const noexcept
```

Égalité : vrai si tous les membres sont identiques.

### operator!=

```cpp
NKTIME_NODISCARD bool operator!=(const NkTimeZone &o) const noexcept
```

Inégalité : inverse de operator==

## Descriptions des énumérations

### NkKind

```cpp
enum class NkKind : uint8
```


