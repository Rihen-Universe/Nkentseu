# nkentseu::threading::NkThreadLocal



`#include "NKThreading/NkThreadLocal.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkThreadLocal

```cpp
NkThreadLocal() = default
```

Default constructor: no starting value.

### NkThreadLocal

```cpp
explicit NkThreadLocal(const T &initialValue)
```

Constructor with a starting value (copy).

### NkThreadLocal

```cpp
explicit NkThreadLocal(T &&initialValue)
```

Constructor with a starting value (move).

### Get

```cpp
[[nodiscard]] T &Get() const noexcept
```

Returns a reference to the thread-local value.

### Set

```cpp
void Set(const T &value) noexcept
```

Sets the thread-local value (copy).

### Set

```cpp
void Set(T &&value) noexcept
```

Sets the thread-local value (move).

### operator->

```cpp
T *operator->() noexcept
```

Arrow operator (mutable).

### operator->

```cpp
const T *operator->() const noexcept
```

Arrow operator (const).

### operator*

```cpp
T &operator*() noexcept
```

Dereference operator (mutable).

### operator*

```cpp
const T &operator*() const noexcept
```

Dereference operator (const).
