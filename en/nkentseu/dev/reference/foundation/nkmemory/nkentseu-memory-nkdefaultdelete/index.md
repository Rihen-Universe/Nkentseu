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

### NkDefaultDelete

```cpp
template <typename U, typename = traits::NkEnableIf_t<traits::NkIsBaseOf_v<T, U> && !traits::NkIsSame_v<T, U>>> NkDefaultDelete(const NkDefaultDelete<U> &other) noexcept
```

Conversion NkDefaultDelete<U> to NkDefaultDelete<T> (Derived to Base)

### operator()

```cpp
void operator()(T *ptr) const noexcept
```

Call operator: destroys and frees the pointer
