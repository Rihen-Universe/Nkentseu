# nkentseu::memory::NkArenaAllocator

Arena allocator with markers to free part of its memory

`#include "NKMemory/NkAllocator.h"`

## Hierarchy

- Base classes : NkAllocator
- Derived classes : none

## Members

### Marker

```cpp
using Marker = SizeType
```



### NkArenaAllocator

```cpp
explicit NkArenaAllocator(SizeType capacityBytes, NkAllocator *backingAllocator = nullptr)
```



### ~NkArenaAllocator

```cpp
~NkArenaAllocator() override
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



### CreateMarker

```cpp
[[nodiscard]] Marker CreateMarker() const noexcept
```

Captures the current state to free later

### FreeToMarker

```cpp
void FreeToMarker(Marker marker) noexcept
```

Frees all the allocations made after the marker
