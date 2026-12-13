# nkentseu::threading::NkEvent



`#include "NKThreading/Synchronization/NkEvent.h"`


## Tutorials

- Your first program with NKThreading
- Your first program with NKFileSystem
- NKThreading: several threads, safely
- NKFileSystem: paths, files and directories
- The NKThreading examples
- The NKFileSystem examples

## Method descriptions

### NkEvent

```cpp
explicit NkEvent(nk_bool manualReset = false, nk_bool initialState = false) noexcept
```

Constructor: sets up the event with its mode and starting state.

### NkEvent

```cpp
NkEvent(const NkEvent &) = delete
```

Deleted copy constructor: an event cannot be copied.

### operator=

```cpp
NkEvent &operator=(const NkEvent &) = delete
```

Deleted assignment operator: an event cannot be assigned.

### Set

```cpp
void Set() noexcept
```

Signals the event: wakes the waiting threads.

### Reset

```cpp
void Reset() noexcept
```

Puts the event back to the not signaled state.

### Pulse

```cpp
void Pulse() noexcept
```

Pulse: signals the event, then resets it at once.

### Wait

```cpp
[[nodiscard]] nk_bool Wait(nk_int32 timeoutMs = -1) noexcept
```

Waits until the event is signaled.

### IsSignaled

```cpp
[[nodiscard]] nk_bool IsSignaled() const noexcept
```

Tells the current state of the event without waiting.
