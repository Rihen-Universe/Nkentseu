# nkentseu::NkPair

Structure template représentant une paire de valeurs hétérogènes

`#include "NKContainers/Heterogeneous/NkPair.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage
- Les exemples de NKContainers

## Descriptions des propriétés

### First

```cpp
T1 First
```



### Second

```cpp
T2 Second
```



## Descriptions des méthodes

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair()
```

Constructeur par défaut avec initialisation valeur des membres

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair(const T1 &first, const T2 &second)
```

Constructeur paramétré avec copie des valeurs fournies

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair(const NkPair &other)
```

Constructeur de copie pour la sémantique de valeur

### NkPair

```cpp
template <typename U1, typename U2> NKENTSEU_CONSTEXPR NkPair(const NkPair<U1, U2> &other)
```

Constructeur de conversion depuis une paire de types compatibles

### NkPair

```cpp
template <typename... Args> NKENTSEU_CONSTEXPR NkPair(NkPiecewiseTag, const T1 &first, Args &&...args)
```

Construit First par copie et Second SUR PLACE depuis des arguments forwardés

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair(NkPair &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement pour transférer les ressources

### NkPair

```cpp
template <typename U1, typename U2> NKENTSEU_CONSTEXPR NkPair(NkPair<U1, U2> &&other) NKENTSEU_NOEXCEPT
```

Constructeur de déplacement avec conversion de types

### NkPair

```cpp
template <typename U1, typename U2> NKENTSEU_CONSTEXPR NkPair(U1 &&first, U2 &&second)
```

Constructeur par forwarding parfait pour construction in-place

### operator=

```cpp
NkPair &operator=(const NkPair &other)
```

Opérateur d'affectation par copie avec protection d'auto-affectation

### operator=

```cpp
template <typename U1, typename U2> NkPair &operator=(const NkPair<U1, U2> &other)
```

Opérateur d'affectation avec conversion de types

### operator=

```cpp
NkPair &operator=(NkPair &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement

### operator=

```cpp
template <typename U1, typename U2> NkPair &operator=(NkPair<U1, U2> &&other) NKENTSEU_NOEXCEPT
```

Opérateur d'affectation par déplacement avec conversion

### Swap

```cpp
void Swap(NkPair &other) NKENTSEU_NOEXCEPT
```

Échange les valeurs de cette paire avec une autre en temps constant

## Descriptions des types membres

### FirstType

```cpp
using FirstType = T1
```



### SecondType

```cpp
using SecondType = T2
```


