# nkentseu::threading::NkFuture



`#include "NKThreading/NkFuture.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkFuture

```cpp
NkFuture() noexcept = default
```

Default constructor: an empty future, tied to nothing.

### NkFuture

```cpp
NkFuture(const NkFuture &) = default
```

Copy constructor: shares the underlying state.

### operator=

```cpp
NkFuture &operator=(const NkFuture &) = default
```

Copy assignment operator: shares the state.

### NkFuture

```cpp
NkFuture(NkFuture &&) noexcept = default
```

Move constructor: transfers ownership.

### operator=

```cpp
NkFuture &operator=(NkFuture &&) noexcept = default
```

Move assignment operator.

### ~NkFuture

```cpp
~NkFuture() = default
```

Destructor: releases the reference to the shared state.

### Get

```cpp
[[nodiscard]] const T &Get() const noexcept
```

Returns the result (waits if needed).

### IsReady

```cpp
[[nodiscard]] nk_bool IsReady() const noexcept
```

Tells whether the result is available, without waiting.

### Wait

```cpp
void Wait() const noexcept
```

Waits until the result is ready (no time limit).

### WaitFor

```cpp
[[nodiscard]] nk_bool WaitFor(nk_uint32 milliseconds) const noexcept
```

Waits until the result is ready, with a time limit.

## Member type descriptions

### ValueType

```cpp
using ValueType = T
```

Type of the value held by this future.
