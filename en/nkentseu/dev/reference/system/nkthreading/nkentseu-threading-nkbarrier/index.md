# nkentseu::threading::NkBarrier



`#include "NKThreading/Synchronization/NkBarrier.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkBarrier

```cpp
explicit NkBarrier(nk_uint32 numThreads) noexcept
```

Constructor: sets up the barrier for N threads.

### NkBarrier

```cpp
NkBarrier(const NkBarrier &) = delete
```

Deleted copy constructor: a barrier cannot be copied.

### operator=

```cpp
NkBarrier &operator=(const NkBarrier &) = delete
```

Deleted assignment operator: a barrier cannot be assigned.

### Wait

```cpp
[[nodiscard]] nk_bool Wait() noexcept
```

Waits until all threads have reached the barrier.

### Reset

```cpp
void Reset() noexcept
```

Resets the barrier for a new round.
