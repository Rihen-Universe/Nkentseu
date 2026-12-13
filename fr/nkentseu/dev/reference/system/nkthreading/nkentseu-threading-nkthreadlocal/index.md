# nkentseu::threading::NkThreadLocal



`#include "NKThreading/NkThreadLocal.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkThreadLocal

```cpp
NkThreadLocal() = default
```

Constructeur par défaut : pas de valeur initiale.

### NkThreadLocal

```cpp
explicit NkThreadLocal(const T &initialValue)
```

Constructeur avec valeur initiale (copie).

### NkThreadLocal

```cpp
explicit NkThreadLocal(T &&initialValue)
```

Constructeur avec valeur initiale (déplacement).

### Get

```cpp
[[nodiscard]] T &Get() const noexcept
```

Récupère la référence vers la valeur thread-local.

### Set

```cpp
void Set(const T &value) noexcept
```

Définit la valeur thread-local (copie).

### Set

```cpp
void Set(T &&value) noexcept
```

Définit la valeur thread-local (déplacement).

### operator->

```cpp
T *operator->() noexcept
```

Opérateur de déréférencement par flèche (mutable).

### operator->

```cpp
const T *operator->() const noexcept
```

Opérateur de déréférencement par flèche (const).

### operator*

```cpp
T &operator*() noexcept
```

Opérateur de déréférencement par astérisque (mutable).

### operator*

```cpp
const T &operator*() const noexcept
```

Opérateur de déréférencement par astérisque (const).
