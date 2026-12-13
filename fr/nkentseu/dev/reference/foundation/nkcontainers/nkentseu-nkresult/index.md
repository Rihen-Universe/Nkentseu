# nkentseu::NkResult

Type Result représentant un succès (T) ou une erreur (E)

`#include "NKContainers/Utilities/NkResult.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### ValueType

```cpp
using ValueType = T
```



### ErrorType

```cpp
using ErrorType = E
```



### ThisType

```cpp
using ThisType = NkResult<T, E>
```



### NkResult

```cpp
NkResult(const NkSuccess<T> &success)
```

Construction depuis NkSuccess (copie)

### NkResult

```cpp
NkResult(NkSuccess<T> &&success)
```

Construction depuis NkSuccess (déplacement)

### NkResult

```cpp
NkResult(const NkError<E> &error)
```

Construction depuis NkError (copie)

### NkResult

```cpp
NkResult(NkError<E> &&error)
```

Construction depuis NkError (déplacement)

### NkResult

```cpp
NkResult(const ThisType &other)
```

Copy constructor

### NkResult

```cpp
NkResult(ThisType &&other) NKENTSEU_NOEXCEPT
```

Move constructor

### ~NkResult

```cpp
~NkResult()
```

Destructeur

### operator=

```cpp
ThisType &operator=(const ThisType &other)
```



### operator=

```cpp
ThisType &operator=(ThisType &&other) NKENTSEU_NOEXCEPT
```



### IsOk

```cpp
bool IsOk() const NKENTSEU_NOEXCEPT
```

Retourne true si le résultat est un succès

### IsErr

```cpp
bool IsErr() const NKENTSEU_NOEXCEPT
```

Retourne true si le résultat est une erreur

### operator bool

```cpp
explicit operator bool() const NKENTSEU_NOEXCEPT
```

Conversion explicite en bool (true = Ok)

### Value

```cpp
T &Value() &
```

Accès à la valeur lvalue (assert si erreur)

### Value

```cpp
const T &Value() const &
```

Accès à la valeur const lvalue (assert si erreur)

### Value

```cpp
T &&Value() &&
```

Accès à la valeur rvalue (assert si erreur)

### ValueOr

```cpp
template <typename U> T ValueOr(U &&defaultValue) const &
```

Accès avec valeur par défaut (const lvalue)

### ValueOr

```cpp
template <typename U> T ValueOr(U &&defaultValue) &&
```

Accès avec valeur par défaut (rvalue)

### ValueOrElse

```cpp
template <typename F> T ValueOrElse(F &&fallback) const &
```

Accès avec fonction de fallback (const lvalue)

### ValueOrElse

```cpp
template <typename F> T ValueOrElse(F &&fallback) &&
```

Accès avec fonction de fallback (rvalue)

### operator->

```cpp
T *operator->()
```

Opérateur -> (assert si erreur)

### operator->

```cpp
const T *operator->() const
```

Opérateur -> const (assert si erreur)

### operator*

```cpp
T &operator*() &
```

Opérateur * lvalue (assert si erreur)

### operator*

```cpp
const T &operator*() const &
```

Opérateur * const lvalue (assert si erreur)

### GetError

```cpp
E &GetError() &
```

Accès à l'erreur lvalue (assert si succès)

### GetError

```cpp
const E &GetError() const &
```

Accès à l'erreur const lvalue (assert si succès)

### GetError

```cpp
E &&GetError() &&
```

Accès à l'erreur rvalue (assert si succès)

### ErrorOr

```cpp
template <typename U> E ErrorOr(U &&defaultValue) const &
```

Accès à l'erreur avec valeur par défaut (const lvalue)

### Map

```cpp
template <typename F> auto Map(F &&func) & -> NkResult<decltype(func(traits::NkDeclVal<T &>())), E>
```

Map : transforme la valeur si Ok, propage l'erreur sinon (lvalue)

### Map

```cpp
template <typename F> auto Map(F &&func) const & -> NkResult<decltype(func(traits::NkDeclVal<const T &>())), E>
```

Map : transforme la valeur si Ok, propage l'erreur sinon (const lvalue)

### Map

```cpp
template <typename F> auto Map(F &&func) && -> NkResult<decltype(func(traits::NkDeclVal<T &&>())), E>
```

Map : transforme la valeur si Ok, propage l'erreur sinon (rvalue)

### MapError

```cpp
template <typename F> auto MapError(F &&func) & -> NkResult<T, decltype(func(traits::NkDeclVal<E &>()))>
```

MapError : transforme l'erreur si Err, propage la valeur sinon (lvalue)

### MapError

```cpp
template <typename F> auto MapError(F &&func) const & -> NkResult<T, decltype(func(traits::NkDeclVal<const E &>()))>
```

MapError : transforme l'erreur si Err, propage la valeur sinon (const lvalue)

### AndThen

```cpp
template <typename F> auto AndThen(F &&func) & -> decltype(func(traits::NkDeclVal<T &>()))
```

AndThen : chaîne des opérations, exécute func si Ok (lvalue)

### AndThen

```cpp
template <typename F> auto AndThen(F &&func) const & -> decltype(func(traits::NkDeclVal<const T &>()))
```

AndThen : chaîne des opérations, exécute func si Ok (const lvalue)

### AndThen

```cpp
template <typename F> auto AndThen(F &&func) && -> decltype(func(traits::NkDeclVal<T &&>()))
```

AndThen : chaîne des opérations, exécute func si Ok (rvalue)

### OrElse

```cpp
template <typename F> auto OrElse(F &&func) & -> decltype(func(traits::NkDeclVal<E &>()))
```

OrElse : gestion d'erreur, exécute func si Err (lvalue)

### OrElse

```cpp
template <typename F> auto OrElse(F &&func) const & -> decltype(func(traits::NkDeclVal<const E &>()))
```

OrElse : gestion d'erreur, exécute func si Err (const lvalue)

### Unwrap

```cpp
T Unwrap() &&
```

Unwrap : extrait la valeur, panic si erreur

### Expect

```cpp
T Expect(const nk_char *message) &&
```

Expect : extrait la valeur, panic avec message si erreur

### UnwrapError

```cpp
E UnwrapError() &&
```

UnwrapError : extrait l'erreur, panic si succès

### ExpectError

```cpp
E ExpectError(const nk_char *message) &&
```

ExpectError : extrait l'erreur, panic avec message si succès

### UnwrapOr

```cpp
template <typename U> T UnwrapOr(U &&fallback) const &
```

UnwrapOr : retourne la valeur ou un fallback (const lvalue)

### UnwrapOrElse

```cpp
template <typename F> T UnwrapOrElse(F &&fallback) const &
```

UnwrapOrElse : retourne la valeur ou le résultat d'un callback (const lvalue)
