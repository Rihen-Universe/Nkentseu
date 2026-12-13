# nkentseu::threading::NkThreadPool



`#include "NKThreading/NkThreadPool.h"`


## Tutorials

- Your first program with NKThreading
- NKThreading: several threads, safely
- The NKThreading examples

## Method descriptions

### NkThreadPool

```cpp
explicit NkThreadPool(nk_uint32 numWorkers = 0) noexcept
```

Constructor: creates a pool with N worker threads.

### ~NkThreadPool

```cpp
~NkThreadPool() noexcept
```

Destructor: calls Shutdown() by itself.

### NkThreadPool

```cpp
NkThreadPool(const NkThreadPool &) = delete
```

Deleted copy constructor: a pool cannot be copied.

### operator=

```cpp
NkThreadPool &operator=(const NkThreadPool &) = delete
```

Deleted assignment operator: a pool cannot be assigned.

### NkThreadPool

```cpp
NkThreadPool(NkThreadPool &&) = delete
```

Deleted move constructor: it cannot be moved.

### operator=

```cpp
NkThreadPool &operator=(NkThreadPool &&) = delete
```

Deleted move assignment: it cannot be moved.

### Enqueue

```cpp
void Enqueue(Task task) noexcept
```

Adds a task to run in the background.

### EnqueuePriority

```cpp
void EnqueuePriority(Task task, nk_int32 priority = 0) noexcept
```

Adds a task with a scheduling priority.

### EnqueueAffinity

```cpp
void EnqueueAffinity(Task task, nk_uint32 cpuCore) noexcept
```

Adds a task with a preferred CPU core.

### ParallelFor

```cpp
template <typename Func> void ParallelFor(nk_size count, Func &&func, nk_size grainSize = 1) noexcept
```

Spreads a loop over a range of indexes.

### Join

```cpp
void Join() noexcept
```

Waits until all submitted tasks are done.

### Shutdown

```cpp
void Shutdown() noexcept
```

Stops the thread pool gently.

### GetNumWorkers

```cpp
[[nodiscard]] nk_uint32 GetNumWorkers() const noexcept
```

Returns the number of worker threads.

### SetWorkerPriority

```cpp
void SetWorkerPriority(nk_int32 priority) noexcept
```

Sets the scheduling priority of all workers (same scale as NkThread::SetPriority: -2 to +2). A background group, such as baking or sky, runs below the frame thread.

### GetQueueSize

```cpp
[[nodiscard]] nk_size GetQueueSize() const noexcept
```

Returns the approximate number of waiting tasks.

### GetTasksCompleted

```cpp
[[nodiscard]] nk_uint64 GetTasksCompleted() const noexcept
```

Returns the total number of tasks completed since the start.

### GetGlobal

```cpp
static NkThreadPool &GetGlobal() noexcept
```

Returns the global singleton pool (created at the first call).
