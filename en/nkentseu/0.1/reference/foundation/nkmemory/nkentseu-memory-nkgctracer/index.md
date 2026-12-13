# nkentseu::memory::NkGcTracer

Interface passed to Trace() to declare the outgoing references

`#include "NKMemory/NkGc.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### NkGcTracer

```cpp
explicit NkGcTracer(NkGarbageCollector &gc) noexcept
```

Internal constructor (do not call directly)

### Mark

```cpp
void Mark(NkGcObject *object) noexcept
```

Marks an object as reached from the roots
