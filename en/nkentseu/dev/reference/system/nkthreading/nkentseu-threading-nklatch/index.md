# nkentseu::threading::NkLatch



`#include "NKThreading/Synchronization/NkLatch.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkLatch

```cpp
explicit NkLatch(nk_uint32 initialCount) noexcept
```

Constructor: sets up the latch with a starting counter.

### NkLatch

```cpp
NkLatch(const NkLatch &) = delete
```

Deleted copy constructor: a latch cannot be copied.

### operator=

```cpp
NkLatch &operator=(const NkLatch &) = delete
```

Deleted assignment operator: a latch cannot be assigned.

### CountDown

```cpp
void CountDown(nk_uint32 count = 1) noexcept
```

Lowers the counter of the latch by one or more units.

### Wait

```cpp
[[nodiscard]] nk_bool Wait(nk_int32 timeoutMs = -1) noexcept
```

Waits until the counter reaches zero.

### IsReady

```cpp
[[nodiscard]] nk_bool IsReady() const noexcept
```

Tells whether the latch is ready (counter at zero).

### GetCount

```cpp
[[nodiscard]] nk_uint32 GetCount() const noexcept
```

Returns the current value of the counter.
