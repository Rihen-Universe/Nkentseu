# NkVariant.h

`#include "NKCore/NkVariant.h"`

## Types

- [nkentseu::NkVariant](../nkentseu-nkvariant/index.md)

## Functions

### NkHoldsAlternative

```cpp
template <typename T, typename... Ts> [[nodiscard]] nk_bool NkHoldsAlternative(const NkVariant<Ts...> &variant) noexcept
```

Checks whether a variant holds a value of type T

### NkGetIf

```cpp
template <typename T, typename... Ts> T *NkGetIf(NkVariant<Ts...> *variant) noexcept
```

Conditional access through a pointer (non-const version)

### NkGetIf

```cpp
template <typename T, typename... Ts> const T *NkGetIf(const NkVariant<Ts...> *variant) noexcept
```

Conditional access through a pointer (const version)

### NkVisit

```cpp
template <typename Visitor, typename... Ts> void NkVisit(Visitor &&visitor, NkVariant<Ts...> &variant)
```

Applies a visitor to a variant (non-const version)

### NkVisit

```cpp
template <typename Visitor, typename... Ts> void NkVisit(Visitor &&visitor, const NkVariant<Ts...> &variant)
```

Applies a visitor to a variant (const version)

