# NkPair.h

`#include "NKContainers/Heterogeneous/NkPair.h"`

## Types

- [nkentseu::NkPair](../nkentseu-nkpair/index.md)

## Functions

### operator==

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator==(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Equality operator: member-by-member comparison

### operator!=

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator!=(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Inequality operator: negation of equality

### operator<

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator<(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Less-than comparison operator: lexicographic order

### operator<=

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator<=(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Less-than-or-equal comparison operator

### operator>

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator>(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Greater-than comparison operator

### operator>=

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator>=(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Greater-than-or-equal comparison operator

### NkMakePair

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR NkPair<T1, T2> NkMakePair(const T1 &first, const T2 &second)
```

Factory function with automatic type deduction

### NkMakePair

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR NkPair<traits::NkDecay_t<T1>, traits::NkDecay_t<T2>> NkMakePair(T1 &&first, T2 &&second)
```

Factory function with perfect forwarding and type decay

### NkSwap

```cpp
template <typename T1, typename T2> void NkSwap(NkPair<T1, T2> &lhs, NkPair<T1, T2> &rhs) NKENTSEU_NOEXCEPT
```

Non-member swap function for ADL (Argument-Dependent Lookup)

### NkGetFirst

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR T1 &NkGetFirst(NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Access to the first element through a free function (non-const version)

### NkGetFirst

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR const T1 &NkGetFirst(const NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Access to the first element through a free function (const version)

### NkGetSecond

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR T2 &NkGetSecond(NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Access to the second element through a free function (non-const version)

### NkGetSecond

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR const T2 &NkGetSecond(const NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Access to the second element through a free function (const version)

### NkGet

```cpp
template <usize Index, typename T1, typename T2> NKENTSEU_CONSTEXPR typename NkPairElement<Index, T1, T2>::Type &NkGet(NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Generic access by compile-time index (non-const version)

### NkGet

```cpp
template <usize Index, typename T1, typename T2> NKENTSEU_CONSTEXPR const typename NkPairElement<Index, T1, T2>::Type & NkGet(const NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Generic access by compile-time index (const version)

### NkGet

```cpp
template <usize Index, typename T1, typename T2> NKENTSEU_CONSTEXPR typename NkPairElement<Index, T1, T2>::Type &&NkGet(NkPair<T1, T2> &&p) NKENTSEU_NOEXCEPT
```

Generic access by index with an rvalue reference (for move)

