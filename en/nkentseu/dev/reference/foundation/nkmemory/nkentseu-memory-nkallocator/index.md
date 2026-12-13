# nkentseu::memory::NkAllocator

Public interface of all the memory allocators

`#include "NKMemory/NkAllocator.h"`

- Inherits : NkAllocatorBase
- Inherited by : nkentseu::memory::NkNewAllocator, nkentseu::memory::NkMallocAllocator, nkentseu::memory::NkVirtualAllocator, nkentseu::memory::NkLinearAllocator, nkentseu::memory::NkArenaAllocator, nkentseu::memory::NkStackAllocator, nkentseu::memory::NkPoolAllocator, nkentseu::memory::NkFreeListAllocator, nkentseu::memory::NkBuddyAllocator, nkentseu::memory::NkContainerAllocator, nkentseu::memory::NkMultiLevelAllocator, nkentseu::memory::NkFixedPoolAllocator, nkentseu::memory::NkVariablePoolAllocator

## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Method descriptions

### NkAllocator

```cpp
explicit NkAllocator(const nk_char *name = "NkAllocator") noexcept
```

Constructor with a name

### ~NkAllocator

```cpp
~NkAllocator() override = default
```

Virtual destructor

### NkAllocator

```cpp
NkAllocator(const NkAllocator &) = delete
```



### operator=

```cpp
NkAllocator &operator=(const NkAllocator &) = delete
```



### Allocate

```cpp
[[nodiscard]] virtual Pointer Allocate(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) = 0
```

Allocates a memory block of a given size with an alignment

### Deallocate

```cpp
virtual void Deallocate(Pointer ptr) = 0
```

Frees a memory block that was previously allocated

### Deallocate

```cpp
virtual void Deallocate(Pointer ptr, SizeType size)
```

Frees a block whose size is known (for sized delete)

### Reallocate

```cpp
[[nodiscard]] virtual Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Resizes an existing memory block

### Calloc

```cpp
[[nodiscard]] virtual Pointer Calloc(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT)
```

Allocates a memory block and fills it with zeros

### Reset

```cpp
virtual void Reset() noexcept
```

Resets the state of the allocator (frees everything without freeing each block)

### Name

```cpp
[[nodiscard]] virtual const nk_char *Name() const noexcept
```

Alias of GetName() for API consistency

### New

```cpp
template <typename T, typename... Args> [[nodiscard]] T *New(Args &&...args)
```

Placement-new constructor with automatic allocation

### Delete

```cpp
template <typename T> void Delete(T *ptr) noexcept
```

Destructor and deallocation for an object created through New<T>

### NewArray

```cpp
template <typename T, typename... Args> [[nodiscard]] T *NewArray(SizeType count, Args &&...args)
```

Allocation and construction of an array of objects

### DeleteArray

```cpp
template <typename T> void DeleteArray(T *ptr) noexcept
```

Destruction and deallocation of an array created through NewArray<T>

### As

```cpp
template <typename T> [[nodiscard]] T *As(Pointer ptr) const noexcept
```

Type-safe cast of a Pointer to a given type

## Member type descriptions

### Pointer

```cpp
using Pointer = void *
```



### SizeType

```cpp
using SizeType = nk_size
```



### AlignType

```cpp
using AlignType = nk_size
```


