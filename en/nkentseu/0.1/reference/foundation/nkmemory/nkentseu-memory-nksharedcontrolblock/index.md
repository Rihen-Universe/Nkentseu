# nkentseu::memory::NkSharedControlBlock

Concrete implementation of the control block for a type T

`#include "NKMemory/NkSharedPtr.h"`

## Hierarchy

- Base classes : NkSharedControlBlockBase
- Derived classes : none

## Members

### NkSharedControlBlock

```cpp
NkSharedControlBlock(T *ptr, NkAllocator *allocator, nk_bool useAllocatorForObject) noexcept
```

Constructor with the memory management parameters
