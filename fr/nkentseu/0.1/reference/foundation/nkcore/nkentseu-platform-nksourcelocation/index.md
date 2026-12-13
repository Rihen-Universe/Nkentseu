# nkentseu::platform::NkSourceLocation

Informations de localisation dans le code source

`#include "NKCore/NkPlatform.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### NkSourceLocation

```cpp
constexpr NkSourceLocation() noexcept = default
```

Constructeur par défaut (valeurs "unknown")

### FileName

```cpp
constexpr const nk_char *FileName() const noexcept
```

Récupère le nom du fichier source

### FunctionName

```cpp
constexpr const nk_char *FunctionName() const noexcept
```

Récupère le nom de la fonction courante

### Line

```cpp
constexpr nk_uint32 Line() const noexcept
```

Récupère le numéro de ligne source

### Column

```cpp
constexpr nk_uint32 Column() const noexcept
```

Récupère le numéro de colonne source

### Current

```cpp
static constexpr NkSourceLocation Current(const nk_char *file = NKENTSEU_BUILTIN_FILE, const nk_char *function = NKENTSEU_BUILTIN_FUNCTION, nk_uint32 line = NKENTSEU_BUILTIN_LINE, nk_uint32 column = NKENTSEU_BUILTIN_COLUMN) noexcept
```

Crée une instance avec la localisation actuelle
