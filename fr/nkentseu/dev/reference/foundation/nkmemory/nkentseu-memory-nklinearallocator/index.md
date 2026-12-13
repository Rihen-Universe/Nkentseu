# nkentseu::memory::NkLinearAllocator

Allocateur linéaire (bump pointer) pour allocations séquentielles

`#include "NKMemory/NkAllocator.h"`

- Hérite de : NkAllocator

## Tutoriels

- Ton premier programme avec NKMemory
- NKMemory : la mémoire, ses propriétaires et ses allocateurs
- Les exemples de NKMemory

## Descriptions des méthodes

### NkLinearAllocator

```cpp
explicit NkLinearAllocator(SizeType capacityBytes, NkAllocator *backingAllocator = nullptr)
```

Constructeur avec buffer pré-alloué

### ~NkLinearAllocator

```cpp
~NkLinearAllocator() override
```



### Allocate

```cpp
Pointer Allocate(SizeType size, AlignType alignment = NK_MEMORY_DEFAULT_ALIGNMENT) override
```



### Deallocate

```cpp
void Deallocate(Pointer ptr) override
```



### Deallocate

```cpp
void Deallocate(Pointer ptr, SizeType size) override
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



### Capacity

```cpp
[[nodiscard]] SizeType Capacity() const noexcept
```

Capacité totale du buffer en octets

### Used

```cpp
[[nodiscard]] SizeType Used() const noexcept
```

Octets actuellement utilisés

### Available

```cpp
[[nodiscard]] SizeType Available() const noexcept
```

Octets restants disponibles
