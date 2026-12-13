# nkentseu::NkAtomic

Une valeur que plusieurs fils d'exécution lisent et changent sans conflit.

`#include "NKCore/NkAtomic.h"`


## Tutoriels

- NKCore : les types et les outils de base
- Les exemples de NKCore

## Descriptions des méthodes

### NkAtomic

```cpp
NkAtomic() NKENTSEU_NOEXCEPT
```

Constructeur par défaut (valeur initialisée à zéro)

### NkAtomic

```cpp
explicit NkAtomic(T value) NKENTSEU_NOEXCEPT
```

Constructeur avec valeur initiale

### NkAtomic

```cpp
NkAtomic(const NkAtomic &) = delete
```



### operator=

```cpp
NkAtomic &operator=(const NkAtomic &) = delete
```



### Load

```cpp
T Load(NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) const NKENTSEU_NOEXCEPT
```

Charge atomiquement la valeur courante

### Store

```cpp
void Store(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Stocke atomiquement une nouvelle valeur

### Exchange

```cpp
T Exchange(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Échange atomique : remplace et retourne l'ancienne valeur

### FetchAdd

```cpp
T FetchAdd(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Ajoute atomiquement et retourne l'ancienne valeur

### FetchSub

```cpp
T FetchSub(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Soustrait atomiquement et retourne l'ancienne valeur

### CompareExchangeWeak

```cpp
nk_bool CompareExchangeWeak(T &expected, T desired, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Compare-and-exchange faible (peut échouer spurieusement)

### CompareExchangeWeak

```cpp
nk_bool CompareExchangeWeak(T &expected, T desired, NkMemoryOrder success, NkMemoryOrder failure) NKENTSEU_NOEXCEPT
```

Compare-and-exchange faible avec ordres mémoire séparés

### CompareExchangeStrong

```cpp
nk_bool CompareExchangeStrong(T &expected, T desired, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Compare-and-exchange fort (garanti de ne pas échouer spurieusement)

### CompareExchangeStrong

```cpp
nk_bool CompareExchangeStrong(T &expected, T desired, NkMemoryOrder success, NkMemoryOrder failure) NKENTSEU_NOEXCEPT
```

Compare-and-exchange fort avec ordres mémoire séparés

### IsLockFree

```cpp
nk_bool IsLockFree() const NKENTSEU_NOEXCEPT
```

Vérifie si les opérations sont lock-free sur cette plateforme

### operator type-parameter-0-0

```cpp
operator T() const NKENTSEU_NOEXCEPT
```

Conversion implicite vers T (effectue un Load)

### operator=

```cpp
T operator=(T value) NKENTSEU_NOEXCEPT
```

Assignment depuis T (effectue un Store)

### operator++

```cpp
T operator++() NKENTSEU_NOEXCEPT
```

Pré-incrémentation atomique (++x)

### operator++

```cpp
T operator++(int) NKENTSEU_NOEXCEPT
```

Post-incrémentation atomique (x++)

### operator--

```cpp
T operator--() NKENTSEU_NOEXCEPT
```

Pré-décrémentation atomique (--x)

### operator--

```cpp
T operator--(int) NKENTSEU_NOEXCEPT
```

Post-décrémentation atomique (x--)

### operator+=

```cpp
T operator+=(T value) NKENTSEU_NOEXCEPT
```

Addition-assignment atomique (x += v)

### operator-=

```cpp
T operator-=(T value) NKENTSEU_NOEXCEPT
```

Soustraction-assignment atomique (x -= v)

### operator&=

```cpp
T operator&=(T value) NKENTSEU_NOEXCEPT
```

ET bitwise-assignment atomique (x &= v)

### operator|=

```cpp
T operator|=(T value) NKENTSEU_NOEXCEPT
```

OU bitwise-assignment atomique (x |= v)

### operator^=

```cpp
T operator^=(T value) NKENTSEU_NOEXCEPT
```

XOR bitwise-assignment atomique (x ^= v)
