# nkentseu::threading::NkThread



`#include "NKThreading/NkThread.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkThread

```cpp
NkThread() noexcept
```

Default constructor: a thread that is not started.

### NkThread

```cpp
template <typename Func, typename = traits::NkEnableIf_t<!traits::NkIsSame_v<traits::NkDecay_t<Func>, NkThread>>> explicit NkThread(Func &&func) noexcept
```

Constructor with a function: creates and starts the thread.

### ~NkThread

```cpp
~NkThread()
```

Destructor: detaches the thread if it can still be joined.

### NkThread

```cpp
NkThread(NkThread &&other) noexcept
```

Move constructor: transfers the thread to the new object.

### operator=

```cpp
NkThread &operator=(NkThread &&other) noexcept
```

Move assignment operator.

### NkThread

```cpp
NkThread(const NkThread &) = delete
```

Deleted copy constructor: a thread cannot be copied.

### operator=

```cpp
NkThread &operator=(const NkThread &) = delete
```

Deleted assignment operator: a thread cannot be assigned.

### Join

```cpp
void Join() noexcept
```

Waits for the thread to end (blocking).

### Detach

```cpp
void Detach() noexcept
```

Detaches the thread: it runs alone until it ends.

### Joinable

```cpp
[[nodiscard]] nk_bool Joinable() const noexcept
```

Tells whether the thread can be joined.

### GetID

```cpp
[[nodiscard]] ThreadId GetID() const noexcept
```

Returns the unique identifier of the thread.

### GetCurrentThreadId

```cpp
[[nodiscard]] static ThreadId GetCurrentThreadId() noexcept
```

Returns the identifier of the current thread.

### SetName

```cpp
void SetName(const nk_char *name) noexcept
```

Gives the thread a readable name (for the debugger).

### SetAffinity

```cpp
void SetAffinity(nk_uint32 cpuCore) noexcept
```

Sets the CPU affinity: pins the thread on one core.

### SetPriority

```cpp
void SetPriority(nk_int32 priority) noexcept
```

Sets the scheduling priority of the thread.

### GetCurrentCore

```cpp
[[nodiscard]] nk_uint32 GetCurrentCore() const noexcept
```

Returns the index of the CPU core the current thread runs on.

### Start

```cpp
void Start(ThreadFunc &&function) noexcept
```

Starts the thread with the given function.

## Member type descriptions

### ThreadFunc

```cpp
using ThreadFunc = NkFunction<void(void *userData)>
```

Type of the function a thread can run.

### ThreadId

```cpp
using ThreadId = nk_uint64
```

Type of the unique identifier of a thread.
