# nkentseu::NkVariant



`#include "NKCore/NkVariant.h"`


## Tutoriels

- Ton premier programme avec NKCore
- NKCore : les types et les outils de base
- Les exemples de NKCore

## Descriptions des méthodes

### NkVariant

```cpp
NkVariant()
```

Constructeur par défaut : initialise avec le premier type constructible

### ~NkVariant

```cpp
~NkVariant()
```

Destructeur : libère la valeur stockée si présente

### NkVariant

```cpp
NkVariant(const NkVariant &other)
```

Constructeur de copie : copie la valeur d'un autre variant

### NkVariant

```cpp
NkVariant(NkVariant &&other) noexcept
```

Constructeur de déplacement : transfère la valeur d'un autre variant

### NkVariant

```cpp
template <typename T, typename D = traits::NkRemoveCV_t<traits::NkRemoveReference_t<T>>, typename traits::NkEnableIf_t<detail::NkContainsType_v<D, Ts...>, int> = 0> NkVariant(T &&value)
```

Constructeur depuis une valeur de type T présent dans le pack

### operator=

```cpp
NkVariant &operator=(const NkVariant &other)
```

Assignment par copie depuis un autre variant

### operator=

```cpp
NkVariant &operator=(NkVariant &&other) noexcept
```

Assignment par déplacement depuis un autre variant

### operator=

```cpp
template <typename T, typename D = traits::NkRemoveCV_t<traits::NkRemoveReference_t<T>>, typename traits::NkEnableIf_t<detail::NkContainsType_v<D, Ts...>, int> = 0> NkVariant &operator=(T &&value)
```

Assignment depuis une valeur de type T présent dans le pack

### ValuelessByException

```cpp
[[nodiscard]] nk_bool ValuelessByException() const noexcept
```

Vérifie si le variant est dans un état "vide" (sans valeur active)

### HasValue

```cpp
[[nodiscard]] nk_bool HasValue() const noexcept
```

Vérifie si le variant contient une valeur active

### Index

```cpp
[[nodiscard]] nk_size Index() const noexcept
```

Obtient l'index (0-based) du type actif, ou kNpos si vide

### Reset

```cpp
void Reset() noexcept
```

Détruit la valeur courante et retourne à l'état vide

### Emplace

```cpp
template <typename T, typename... Args, typename traits::NkEnableIf_t<detail::NkContainsType_v<T, Ts...>, int> = 0> T &Emplace(Args &&...args)
```

Construit in-place une valeur de type T avec arguments forwarding

### HoldsAlternative

```cpp
template <typename T> [[nodiscard]] nk_bool HoldsAlternative() const noexcept
```

Vérifie si le type actif est T

### Get

```cpp
template <typename T> T &Get() noexcept
```

Accès non vérifié à la valeur de type T

### Get

```cpp
template <typename T> const T &Get() const noexcept
```

Accès non vérifié à la valeur de type T (version const)

### GetChecked

```cpp
template <typename T> T &GetChecked()
```

Accès vérifié à la valeur de type T (avec assertion debug)

### GetChecked

```cpp
template <typename T> const T &GetChecked() const
```

Accès vérifié à la valeur de type T (version const)

### GetIf

```cpp
template <typename T> T *GetIf() noexcept
```

Accès conditionnel avec retour de pointeur nullptr si type incorrect

### GetIf

```cpp
template <typename T> const T *GetIf() const noexcept
```

Accès conditionnel avec retour de pointeur const si type incorrect

### Visit

```cpp
template <typename Visitor> void Visit(Visitor &&visitor)
```

Applique un visiteur à la valeur stockée (version non-const)

### Visit

```cpp
template <typename Visitor> void Visit(Visitor &&visitor) const
```

Applique un visiteur à la valeur stockée (version const)

### Swap

```cpp
void Swap(NkVariant &other)
```

Échange le contenu de ce variant avec un autre

## Descriptions des constantes

### kTypeCount

```cpp
static constexpr nk_size kTypeCount = sizeof...(Ts)
```

Nombre de types supportés par ce variant

### kNpos

```cpp
static constexpr nk_size kNpos = static_cast<nk_size>(-1)
```

Valeur sentinelle pour index invalide (équivalent à std::variant::npos)
