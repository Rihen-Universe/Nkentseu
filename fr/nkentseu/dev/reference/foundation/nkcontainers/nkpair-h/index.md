# NkPair.h

`#include "NKContainers/Heterogeneous/NkPair.h"`

## Types

- [nkentseu::NkPair](../nkentseu-nkpair/index.md)

## Fonctions

### operator==

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator==(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Opérateur d'égalité : comparaison membre à membre

### operator!=

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator!=(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Opérateur d'inégalité : négation de l'égalité

### operator<

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator<(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Opérateur de comparaison inférieure : ordre lexicographique

### operator<=

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator<=(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Opérateur de comparaison inférieure ou égale

### operator>

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator>(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Opérateur de comparaison supérieure

### operator>=

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR bool operator>=(const NkPair<T1, T2> &lhs, const NkPair<T1, T2> &rhs)
```

Opérateur de comparaison supérieure ou égale

### NkMakePair

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR NkPair<T1, T2> NkMakePair(const T1 &first, const T2 &second)
```

Fonction factory avec déduction automatique des types

### NkMakePair

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR NkPair<traits::NkDecay_t<T1>, traits::NkDecay_t<T2>> NkMakePair(T1 &&first, T2 &&second)
```

Fonction factory avec forwarding parfait et decay des types

### NkSwap

```cpp
template <typename T1, typename T2> void NkSwap(NkPair<T1, T2> &lhs, NkPair<T1, T2> &rhs) NKENTSEU_NOEXCEPT
```

Fonction swap non-membre pour ADL (Argument-Dependent Lookup)

### NkGetFirst

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR T1 &NkGetFirst(NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Accès au premier élément via fonction libre (version non-const)

### NkGetFirst

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR const T1 &NkGetFirst(const NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Accès au premier élément via fonction libre (version const)

### NkGetSecond

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR T2 &NkGetSecond(NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Accès au second élément via fonction libre (version non-const)

### NkGetSecond

```cpp
template <typename T1, typename T2> NKENTSEU_CONSTEXPR const T2 &NkGetSecond(const NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Accès au second élément via fonction libre (version const)

### NkGet

```cpp
template <usize Index, typename T1, typename T2> NKENTSEU_CONSTEXPR typename NkPairElement<Index, T1, T2>::Type &NkGet(NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Accès générique par index à la compilation (version non-const)

### NkGet

```cpp
template <usize Index, typename T1, typename T2> NKENTSEU_CONSTEXPR const typename NkPairElement<Index, T1, T2>::Type & NkGet(const NkPair<T1, T2> &p) NKENTSEU_NOEXCEPT
```

Accès générique par index à la compilation (version const)

### NkGet

```cpp
template <usize Index, typename T1, typename T2> NKENTSEU_CONSTEXPR typename NkPairElement<Index, T1, T2>::Type &&NkGet(NkPair<T1, T2> &&p) NKENTSEU_NOEXCEPT
```

Accès générique par index avec rvalue reference (pour move)

