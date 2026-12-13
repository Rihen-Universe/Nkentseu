# nkentseu::memory::NkDefaultDelete

Default deleter for unique objects (not arrays)

`#include "NKMemory/NkUniquePtr.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### allocator

```cpp
NkAllocator *allocator
```



### NkDefaultDelete

```cpp
explicit NkDefaultDelete(NkAllocator *alloc = nullptr) noexcept
```

Constructor with an optional allocator

### operator()

```cpp
void operator()(T *ptr) const noexcept
```

Call operator: destroys and frees the pointer
