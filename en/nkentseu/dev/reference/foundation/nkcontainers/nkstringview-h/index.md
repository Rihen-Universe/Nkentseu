# NkStringView.h

`#include "NKContainers/String/NkStringView.h"`

## Types

- [nkentseu::NkStringView](../nkentseu-nkstringview/index.md)
- [nkentseu::nkdetail_sv::NkSvLike](../nkentseu-nkdetail-sv-nksvlike/index.md)

## Functions

### operator==

```cpp
bool operator==(const NkStringView &lhs, const NkStringView &rhs) noexcept
```

Equality comparison between two NkStringView

### operator==

```cpp
bool operator==(const NkStringView &lhs, const char *rhs) noexcept
```

Equality comparison NkStringView vs C-string

### operator==

```cpp
bool operator==(const char *lhs, const NkStringView &rhs) noexcept
```

Equality comparison C-string vs NkStringView (symmetric)

### operator!=

```cpp
bool operator!=(const NkStringView &lhs, const NkStringView &rhs) noexcept
```

Inequality comparison between two NkStringView

### operator!=

```cpp
bool operator!=(const NkStringView &lhs, const char *rhs) noexcept
```

Inequality comparison NkStringView vs C-string

### operator!=

```cpp
bool operator!=(const char *lhs, const NkStringView &rhs) noexcept
```

Inequality comparison C-string vs NkStringView (symmetric)

### operator<

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator<(const T1 &lhs, const T2 &rhs) noexcept
```

Generic less-than comparison through NkStringView

### operator<=

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator<=(const T1 &lhs, const T2 &rhs) noexcept
```

Generic less-than-or-equal comparison

### operator>

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator>(const T1 &lhs, const T2 &rhs) noexcept
```

Generic greater-than comparison

### operator>=

```cpp
template <typename T1, typename T2, typename = ::nkentseu::traits::NkEnableIf_t<nkdetail_sv::kBothSvLike<T1, T2>>> bool operator>=(const T1 &lhs, const T2 &rhs) noexcept
```

Generic greater-than-or-equal comparison

### operator""_sv

```cpp
inline NkStringView operator""_sv(const char *str, size_t len) noexcept
```

Literal "_sv" to create a NkStringView in a short way

### operator""_nv

```cpp
inline NkStringView operator""_nv(const char *str, size_t len) noexcept
```

Alternative literal "_nv" (nkentseu view)

## Variables

### kBothSvLike

```cpp
template <typename T1, typename T2> inline constexpr bool kBothSvLike = NkSvLike<T1>::value && NkSvLike<T2>::value
```



