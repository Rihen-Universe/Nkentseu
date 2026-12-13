# nkentseu::memory::NkGcObject

Base class of all the objects managed by the garbage collector

`#include "NKMemory/NkGc.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkGcDestroyFn

```cpp
using NkGcDestroyFn = void (*)(NkGcObject *object, NkAllocator *allocator) noexcept
```

Function signature for a custom object destruction

### NkGcObject

```cpp
NkGcObject() noexcept
```

Default constructor: initializes the GC metadata

### ~NkGcObject

```cpp
virtual ~NkGcObject() = default
```

Virtual destructor: required for safe polymorphic destruction

### Trace

```cpp
virtual void Trace(NkGcTracer &tracer)
```

Declares the outgoing references to other managed objects

### IsMarked

```cpp
[[nodiscard]] nk_bool IsMarked() const noexcept
```

Tests whether the object was marked during the last collection
