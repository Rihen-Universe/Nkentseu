# nkentseu::memory::NkDefaultDelete

Default deleter for unique objects (not arrays)

`#include "NKMemory/NkUniquePtr.h"`


## Property descriptions

### allocator

```cpp
NkAllocator *allocator
```



## Method descriptions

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
