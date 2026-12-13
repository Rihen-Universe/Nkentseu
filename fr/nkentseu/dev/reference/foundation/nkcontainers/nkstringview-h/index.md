# NkStringView.h

`#include "NKContainers/String/NkStringView.h"`

## Types

- [nkentseu::NkStringView](../nkentseu-nkstringview/index.md)
- [nkentseu::nkdetail_sv::NkSvLike](../nkentseu-nkdetail-sv-nksvlike/index.md)

## Fonctions

### operator==

```cpp
bool operator==(const NkStringView &lhs, const NkStringView &rhs) noexcept
```

Comparaison d'égalité entre deux NkStringView

### operator==

```cpp
bool operator==(const NkStringView &lhs, const char *rhs) noexcept
```

Comparaison d'égalité NkStringView vs C-string

### operator==

```cpp
bool operator==(const char *lhs, const NkStringView &rhs) noexcept
```

Comparaison d'égalité C-string vs NkStringView (symétrique)

### operator!=

```cpp
bool operator!=(const NkStringView &lhs, const NkStringView &rhs) noexcept
```

Comparaison de différence entre deux NkStringView

### operator!=

```cpp
bool operator!=(const NkStringView &lhs, const char *rhs) noexcept
```

Comparaison de différence NkStringView vs C-string

### operator!=

```cpp
bool operator!=(const char *lhs, const NkStringView &rhs) noexcept
```

Comparaison de différence C-string vs NkStringView (symétrique)

### operator<

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator<(const T1 &lhs, const T2 &rhs) noexcept
```

Comparaison inférieure générique via NkStringView

### operator<=

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator<=(const T1 &lhs, const T2 &rhs) noexcept
```

Comparaison inférieure ou égale générique

### operator>

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator>(const T1 &lhs, const T2 &rhs) noexcept
```

Comparaison supérieure générique

### operator>=

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator>=(const T1 &lhs, const T2 &rhs) noexcept
```

Comparaison supérieure ou égale générique

### operator""_sv

```cpp
inline NkStringView operator""_sv(const char *str, size_t len) noexcept
```

Littéral "_sv" pour création concise de NkStringView

### operator""_nv

```cpp
inline NkStringView operator""_nv(const char *str, size_t len) noexcept
```

Littéral alternatif "_nv" (nkentseu view)

## Variables

### kBothSvLike

```cpp
template <typename T1, typename T2> inline constexpr bool kBothSvLike = NkSvLike<T1>::value && NkSvLike<T2>::value
```



