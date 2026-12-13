# NkTuple.h

`#include "NKContainers/Heterogeneous/NkTuple.h"`

## Functions

### NkGet

```cpp
template <usize Index, typename... Types> NKENTSEU_CONSTEXPR typename NkTupleElement<Index, NkTuple<Types...>>::Type & NkGet(NkTuple<Types...> &tuple) NKENTSEU_NOEXCEPT
```

Generic access to a tuple element by compile-time index

### NkGet

```cpp
template <usize Index, typename... Types> NKENTSEU_CONSTEXPR const typename NkTupleElement<Index, NkTuple<Types...>>::Type & NkGet(const NkTuple<Types...> &tuple) NKENTSEU_NOEXCEPT
```

Generic read-only access by index

### NkGet

```cpp
template <usize Index, typename... Types> NKENTSEU_CONSTEXPR typename NkTupleElement<Index, NkTuple<Types...>>::Type && NkGet(NkTuple<Types...> &&tuple) NKENTSEU_NOEXCEPT
```

Generic access by rvalue reference to extract by move

### NkMakeTuple

```cpp
template <typename... Types> NKENTSEU_CONSTEXPR NkTuple<traits::NkDecay_t<Types>...> NkMakeTuple(Types &&...args)
```

Factory function with automatic deduction of the types of the arguments

### NkSwap

```cpp
template <typename... Types> void NkSwap(NkTuple<Types...> &lhs, NkTuple<Types...> &rhs) NKENTSEU_NOEXCEPT
```

Non-member swap function for Argument-Dependent Lookup (ADL)

### NkTupleSize

```cpp
template <typename... Types> NKENTSEU_CONSTEXPR usize NkTupleSize(const NkTuple<Types...> &) NKENTSEU_NOEXCEPT
```

Gets the size (number of elements) of a tuple at compile time

### NkTupleConcat

```cpp
template <typename... Types1, typename... Types2> NKENTSEU_CONSTEXPR NkTuple<Types1..., Types2...> NkTupleConcat(const NkTuple<Types1...> &t1, const NkTuple<Types2...> &t2)
```

Concatenates two tuples into a new tuple

