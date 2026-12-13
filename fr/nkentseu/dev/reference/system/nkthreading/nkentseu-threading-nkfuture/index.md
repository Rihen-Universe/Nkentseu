# nkentseu::threading::NkFuture



`#include "NKThreading/NkFuture.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkFuture

```cpp
NkFuture() noexcept = default
```

Constructeur par défaut : futur vide (non-associé).

### NkFuture

```cpp
NkFuture(const NkFuture &) = default
```

Constructeur de copie : partage l'état sous-jacent.

### operator=

```cpp
NkFuture &operator=(const NkFuture &) = default
```

Opérateur d'affectation par copie : partage l'état.

### NkFuture

```cpp
NkFuture(NkFuture &&) noexcept = default
```

Constructeur de déplacement : transfère la propriété.

### operator=

```cpp
NkFuture &operator=(NkFuture &&) noexcept = default
```

Opérateur d'affectation par déplacement.

### ~NkFuture

```cpp
~NkFuture() = default
```

Destructeur : libère la référence sur l'état partagé.

### Get

```cpp
[[nodiscard]] const T &Get() const noexcept
```

Récupère le résultat (attente bloquante si nécessaire).

### IsReady

```cpp
[[nodiscard]] nk_bool IsReady() const noexcept
```

Vérifie si le résultat est disponible sans bloquer.

### Wait

```cpp
void Wait() const noexcept
```

Attend que le résultat soit prêt (sans timeout).

### WaitFor

```cpp
[[nodiscard]] nk_bool WaitFor(nk_uint32 milliseconds) const noexcept
```

Attend que le résultat soit prêt avec timeout maximal.

## Descriptions des types membres

### ValueType

```cpp
using ValueType = T
```

Type de la valeur contenue dans ce futur.
