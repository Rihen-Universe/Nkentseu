# nkentseu::threading::NkPromise



`#include "NKThreading/NkFuture.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkPromise

```cpp
NkPromise() noexcept
```

Constructor: creates the shared state.

### NkPromise

```cpp
NkPromise(const NkPromise &) = delete
```

Deleted copy constructor: a promise cannot be copied.

### operator=

```cpp
NkPromise &operator=(const NkPromise &) = delete
```

Deleted assignment operator: a promise cannot be assigned.

### NkPromise

```cpp
NkPromise(NkPromise &&) noexcept = default
```

Move constructor: transfers the responsibility.

### operator=

```cpp
NkPromise &operator=(NkPromise &&) noexcept = default
```

Move assignment operator.

### ~NkPromise

```cpp
~NkPromise() = default
```

Destructor: releases the reference to the shared state.

### GetFuture

```cpp
[[nodiscard]] NkFuture<T> GetFuture() const noexcept
```

Returns the future tied to this promise.

### SetValue

```cpp
void SetValue(const T &value) noexcept
```

Sets the value of the result (copy).

### SetValue

```cpp
void SetValue(T &&value) noexcept
```

Sets the value of the result (move).

### SetException

```cpp
void SetException(NkExceptionHandle ex) noexcept
```

Sets an exception as the result.
