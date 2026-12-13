# nkentseu::threading::NkPromise



`#include "NKThreading/NkFuture.h"`


## Tutoriels

- Ton premier programme avec NKThreading
- NKThreading : plusieurs fils d'exécution en sécurité
- Les exemples de NKThreading

## Descriptions des méthodes

### NkPromise

```cpp
NkPromise() noexcept
```

Constructeur : crée l'état partagé associé.

### NkPromise

```cpp
NkPromise(const NkPromise &) = delete
```

Constructeur de copie supprimé : promise non-copiable.

### operator=

```cpp
NkPromise &operator=(const NkPromise &) = delete
```

Opérateur d'affectation supprimé : promise non-affectable.

### NkPromise

```cpp
NkPromise(NkPromise &&) noexcept = default
```

Constructeur de déplacement : transfère la responsabilité.

### operator=

```cpp
NkPromise &operator=(NkPromise &&) noexcept = default
```

Opérateur d'affectation par déplacement.

### ~NkPromise

```cpp
~NkPromise() = default
```

Destructeur : libère la référence sur l'état partagé.

### GetFuture

```cpp
[[nodiscard]] NkFuture<T> GetFuture() const noexcept
```

Récupère le futur associé à ce promise.

### SetValue

```cpp
void SetValue(const T &value) noexcept
```

Définit la valeur du résultat (copie).

### SetValue

```cpp
void SetValue(T &&value) noexcept
```

Définit la valeur du résultat (déplacement).

### SetException

```cpp
void SetException(NkExceptionHandle ex) noexcept
```

Définit une exception comme résultat.
