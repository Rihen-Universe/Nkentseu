# NkVariant.h

`#include "NKCore/NkVariant.h"`

## Types

- [nkentseu::NkVariant](../nkentseu-nkvariant/index.md)

## Fonctions

### NkHoldsAlternative

```cpp
template <typename T, typename... Ts> [[nodiscard]] nk_bool NkHoldsAlternative(const NkVariant<Ts...> &variant) noexcept
```

Vérifie si un variant contient une valeur de type T

### NkGetIf

```cpp
template <typename T, typename... Ts> T *NkGetIf(NkVariant<Ts...> *variant) noexcept
```

Accès conditionnel via pointeur (version non-const)

### NkGetIf

```cpp
template <typename T, typename... Ts> const T *NkGetIf(const NkVariant<Ts...> *variant) noexcept
```

Accès conditionnel via pointeur (version const)

### NkVisit

```cpp
template <typename Visitor, typename... Ts> void NkVisit(Visitor &&visitor, NkVariant<Ts...> &variant)
```

Applique un visiteur à un variant (version non-const)

### NkVisit

```cpp
template <typename Visitor, typename... Ts> void NkVisit(Visitor &&visitor, const NkVariant<Ts...> &variant)
```

Applique un visiteur à un variant (version const)

