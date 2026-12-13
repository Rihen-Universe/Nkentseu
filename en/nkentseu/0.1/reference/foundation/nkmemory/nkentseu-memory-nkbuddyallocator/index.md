# nkentseu::memory::NkBuddyAllocator

Buddy-system allocator that reduces external fragmentation

`#include "NKMemory/NkAllocator.h"`

## Hierarchy

- Base classes : NkAllocator
- Derived classes : none

## Members

### NkBuddyAllocator

```cpp
explicit NkBuddyAllocator(SizeType capacityBytes, SizeType minBlockSize = 32u, NkAllocator *backingAllocator = nullptr)
```

Constructor with the buddy parameters

### ~NkBuddyAllocator

```cpp
~NkBuddyAllocator() override
```



### Allocate

```cpp
Pointer Allocate(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```



### Reallocate

```cpp
Pointer Reallocate(Pointer ptr, SizeType oldSize, SizeType newSize, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Calloc

```cpp
Pointer Calloc(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Name

```cpp
const nk_char *Name() const noexcept override
```



### Reset

```cpp
void Reset() noexcept override
```


