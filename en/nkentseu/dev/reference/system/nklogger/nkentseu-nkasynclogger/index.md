# nkentseu::NkAsyncLogger

Asynchronous logger with a queue and its own worker thread.

`#include "NKLogger/Sinks/NkAsyncSink.h"`

- Inherits : NkLogger

## Tutorials

- NKLogger: write the log of your program
- The NKLogger examples

## Method descriptions

### NkAsyncLogger

```cpp
NkAsyncLogger(const NkString &name, usize queueSize = 8192, uint32 flushInterval = 1000)
```

Constructor with a name and the asynchronous settings.

### ~NkAsyncLogger

```cpp
~NkAsyncLogger()
```

Destructor: stops the worker cleanly and empties the queue.

### Flush

```cpp
void Flush() override
```

Forces the waiting messages and the sinks to flush.

### Start

```cpp
void Start()
```

Starts the worker thread that handles the messages.

### Stop

```cpp
void Stop()
```

Stops the worker thread cleanly and empties the queue.

### IsRunning

```cpp
bool IsRunning() const
```

Tells whether the worker thread is running now.

### GetQueueSize

```cpp
usize GetQueueSize() const
```

Returns the number of messages waiting in the queue now.

### SetMaxQueueSize

```cpp
void SetMaxQueueSize(usize size)
```

Sets the maximum size of the queue.

### GetMaxQueueSize

```cpp
usize GetMaxQueueSize() const
```

Returns the maximum size of the queue.

### SetFlushInterval

```cpp
void SetFlushInterval(uint32 ms)
```

Sets the interval of the periodic flush of the worker.

### GetFlushInterval

```cpp
uint32 GetFlushInterval() const
```

Returns the interval of the periodic flush.

### SetOverflowPolicy

```cpp
void SetOverflowPolicy(NkAsyncOverflowPolicy policy)
```

Sets the rule for what to do when the queue is full.

### GetOverflowPolicy

```cpp
NkAsyncOverflowPolicy GetOverflowPolicy() const
```

Returns the rule that was set for a full queue.
