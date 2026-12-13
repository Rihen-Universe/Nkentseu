# nkentseu::memory::NkPoolAllocator

Pool allocator with fixed-size blocks, all of the same size

`#include "NKMemory/NkAllocator.h"`

## Hierarchy

- Base classes : NkAllocator
- Derived classes : none

## Members

### NkPoolAllocator

```cpp
NkPoolAllocator(SizeType blockSize, SizeType blockCount, NkAllocator *backingAllocator = nullptr)
```

Constructor with the pool parameters

### ~NkPoolAllocator

```cpp
~NkPoolAllocator() override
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



### BlockSize

```cpp
[[nodiscard]] SizeType BlockSize() const noexcept
```



### BlockCount

```cpp
[[nodiscard]] SizeType BlockCount() const noexcept
```


