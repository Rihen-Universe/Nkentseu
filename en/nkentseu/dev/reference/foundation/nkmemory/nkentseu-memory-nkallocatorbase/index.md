# nkentseu::memory::NkAllocatorBase

Base class of all the NKMemory allocators

`#include "NKMemory/NkAllocator.h"`

## Hierarchy

- Base classes : none
- Derived classes : nkentseu::memory::NkAllocator

## Members

### NkAllocatorBase

```cpp
explicit NkAllocatorBase(const nk_char *name = "NkAllocatorBase") noexcept
```

Constructor with an optional name for debugging

### ~NkAllocatorBase

```cpp
virtual ~NkAllocatorBase() = default
```

Virtual destructor for safe polymorphic deletion

### NkAllocatorBase

```cpp
NkAllocatorBase(const NkAllocatorBase &) = delete
```



### operator=

```cpp
NkAllocatorBase &operator=(const NkAllocatorBase &) = delete
```



### NkAllocatorBase

```cpp
NkAllocatorBase(NkAllocatorBase &&) = delete
```



### operator=

```cpp
NkAllocatorBase &operator=(NkAllocatorBase &&) = delete
```



### GetName

```cpp
[[nodiscard]] const nk_char *GetName() const noexcept
```

Returns the name of the allocator for logging and debugging
