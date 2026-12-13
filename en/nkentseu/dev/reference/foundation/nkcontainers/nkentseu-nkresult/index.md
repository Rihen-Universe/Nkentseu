# nkentseu::NkResult

Result type that represents a success (T) or an error (E)

`#include "NKContainers/Utilities/NkResult.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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

Construction from NkSuccess (copy)

### NkResult

```cpp
NkResult(NkSuccess<T> &&success)
```

Construction from NkSuccess (move)

### NkResult

```cpp
NkResult(const NkError<E> &error)
```

Construction from NkError (copy)

### NkResult

```cpp
NkResult(NkError<E> &&error)
```

Construction from NkError (move)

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

Destructor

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

Returns true if the result is a success

### IsErr

```cpp
bool IsErr() const NKENTSEU_NOEXCEPT
```

Returns true if the result is an error

### operator bool

```cpp
explicit operator bool() const NKENTSEU_NOEXCEPT
```

Explicit conversion to bool (true = Ok)

### Value

```cpp
T &Value() &
```

Access to the lvalue value (assert on error)

### Value

```cpp
const T &Value() const &
```

Access to the const lvalue value (assert on error)

### Value

```cpp
T &&Value() &&
```

Access to the rvalue value (assert on error)

### ValueOr

```cpp
template <typename U> T ValueOr(U &&defaultValue) const &
```

Access with a default value (const lvalue)

### ValueOr

```cpp
template <typename U> T ValueOr(U &&defaultValue) &&
```

Access with a default value (rvalue)

### ValueOrElse

```cpp
template <typename F> T ValueOrElse(F &&fallback) const &
```

Access with a fallback function (const lvalue)

### ValueOrElse

```cpp
template <typename F> T ValueOrElse(F &&fallback) &&
```

Access with a fallback function (rvalue)

### operator->

```cpp
T *operator->()
```

Operator -> (assert on error)

### operator->

```cpp
const T *operator->() const
```

Operator -> const (assert on error)

### operator*

```cpp
T &operator*() &
```

Operator * lvalue (assert on error)

### operator*

```cpp
const T &operator*() const &
```

Operator * const lvalue (assert on error)

### GetError

```cpp
E &GetError() &
```

Access to the lvalue error (assert on success)

### GetError

```cpp
const E &GetError() const &
```

Access to the const lvalue error (assert on success)

### GetError

```cpp
E &&GetError() &&
```

Access to the rvalue error (assert on success)

### ErrorOr

```cpp
template <typename U> E ErrorOr(U &&defaultValue) const &
```

Access to the error with a default value (const lvalue)

### Map

```cpp
template <typename F> auto Map(F &&func) & -> NkResult<decltype(func(traits::NkDeclVal<T &>())), E>
```

Map: transforms the value if Ok, passes the error on otherwise (lvalue)

### Map

```cpp
template <typename F> auto Map(F &&func) const & -> NkResult<decltype(func(traits::NkDeclVal<const T &>())), E>
```

Map: transforms the value if Ok, passes the error on otherwise (const lvalue)

### Map

```cpp
template <typename F> auto Map(F &&func) && -> NkResult<decltype(func(traits::NkDeclVal<T &&>())), E>
```

Map: transforms the value if Ok, passes the error on otherwise (rvalue)

### MapError

```cpp
template <typename F> auto MapError(F &&func) & -> NkResult<T, decltype(func(traits::NkDeclVal<E &>()))>
```

MapError: transforms the error if Err, passes the value on otherwise (lvalue)

### MapError

```cpp
template <typename F> auto MapError(F &&func) const & -> NkResult<T, decltype(func(traits::NkDeclVal<const E &>()))>
```

MapError: transforms the error if Err, passes the value on otherwise (const lvalue)

### AndThen

```cpp
template <typename F> auto AndThen(F &&func) & -> decltype(func(traits::NkDeclVal<T &>()))
```

AndThen: chains operations, runs func if Ok (lvalue)

### AndThen

```cpp
template <typename F> auto AndThen(F &&func) const & -> decltype(func(traits::NkDeclVal<const T &>()))
```

AndThen: chains operations, runs func if Ok (const lvalue)

### AndThen

```cpp
template <typename F> auto AndThen(F &&func) && -> decltype(func(traits::NkDeclVal<T &&>()))
```

AndThen: chains operations, runs func if Ok (rvalue)

### OrElse

```cpp
template <typename F> auto OrElse(F &&func) & -> decltype(func(traits::NkDeclVal<E &>()))
```

OrElse: error handling, runs func if Err (lvalue)

### OrElse

```cpp
template <typename F> auto OrElse(F &&func) const & -> decltype(func(traits::NkDeclVal<const E &>()))
```

OrElse: error handling, runs func if Err (const lvalue)

### Unwrap

```cpp
T Unwrap() &&
```

Unwrap: extracts the value, panics on error

### Expect

```cpp
T Expect(const nk_char *message) &&
```

Expect: extracts the value, panics with a message on error

### UnwrapError

```cpp
E UnwrapError() &&
```

UnwrapError: extracts the error, panics on success

### ExpectError

```cpp
E ExpectError(const nk_char *message) &&
```

ExpectError: extracts the error, panics with a message on success

### UnwrapOr

```cpp
template <typename U> T UnwrapOr(U &&fallback) const &
```

UnwrapOr: returns the value or a fallback (const lvalue)

### UnwrapOrElse

```cpp
template <typename F> T UnwrapOrElse(F &&fallback) const &
```

UnwrapOrElse: returns the value or the result of a callback (const lvalue)
