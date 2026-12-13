# NkTuple.h

`#include "NKContainers/Heterogeneous/NkTuple.h"`

## Fonctions

### NkGet

```cpp
template <usize Index, typename... Types> NKENTSEU_CONSTEXPR typename NkTupleElement<Index, NkTuple<Types...>>::Type & NkGet(NkTuple<Types...> &tuple) NKENTSEU_NOEXCEPT
```

Accès générique à un élément de tuple par index à la compilation

### NkGet

```cpp
template <usize Index, typename... Types> NKENTSEU_CONSTEXPR const typename NkTupleElement<Index, NkTuple<Types...>>::Type & NkGet(const NkTuple<Types...> &tuple) NKENTSEU_NOEXCEPT
```

Accès générique en lecture seule par index

### NkGet

```cpp
template <usize Index, typename... Types> NKENTSEU_CONSTEXPR typename NkTupleElement<Index, NkTuple<Types...>>::Type && NkGet(NkTuple<Types...> &&tuple) NKENTSEU_NOEXCEPT
```

Accès générique par rvalue reference pour extraction par move

### NkMakeTuple

```cpp
template <typename... Types> NKENTSEU_CONSTEXPR NkTuple<traits::NkDecay_t<Types>...> NkMakeTuple(Types &&...args)
```

Fonction factory avec déduction automatique des types des arguments

### NkSwap

```cpp
template <typename... Types> void NkSwap(NkTuple<Types...> &lhs, NkTuple<Types...> &rhs) NKENTSEU_NOEXCEPT
```

Fonction swap non-membre pour Argument-Dependent Lookup (ADL)

### NkTupleSize

```cpp
template <typename... Types> NKENTSEU_CONSTEXPR usize NkTupleSize(const NkTuple<Types...> &) NKENTSEU_NOEXCEPT
```

Obtient la taille (nombre d'éléments) d'un tuple à la compilation

### NkTupleConcat

```cpp
template <typename... Types1, typename... Types2> NKENTSEU_CONSTEXPR NkTuple<Types1..., Types2...> NkTupleConcat(const NkTuple<Types1...> &t1, const NkTuple<Types2...> &t2)
```

Concatène deux tuples en un nouveau tuple

