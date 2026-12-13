# nkentseu::NkPool

Template class implementing an object pool for fast allocation

`#include "NKContainers/CacheFriendly/NkPool.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkPool

```cpp
explicit NkPool(SizeType capacity)
```

Main constructor with a capacity and the default allocator

### NkPool

```cpp
explicit NkPool(SizeType capacity, Allocator *allocator)
```

Constructor with a capacity and a custom allocator

### ~NkPool

```cpp
~NkPool()
```

Destructor that frees the allocated memory block

### NkPool

```cpp
NkPool(const NkPool &) = delete
```

Deleted copy constructor

### operator=

```cpp
NkPool &operator=(const NkPool &) = delete
```

Deleted copy assignment operator

### Allocate

```cpp
T *Allocate()
```

Allocates a slot of the pool and returns a pointer to the raw object

### Deallocate

```cpp
void Deallocate(T *ptr)
```

Frees a slot of the pool by returning it to the free list

### Construct

```cpp
template <typename... Args> T *Construct(Args &&...args)
```

Allocates and builds an object with perfect forwarding of the arguments

### Destroy

```cpp
void Destroy(T *ptr)
```

Destroys an object and returns it to the pool

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Returns the total capacity of the pool (number of slots)

### Allocated

```cpp
SizeType Allocated() const NKENTSEU_NOEXCEPT
```

Returns the number of slots currently allocated

### Available

```cpp
SizeType Available() const NKENTSEU_NOEXCEPT
```

Returns the number of slots available for allocation

### IsFull

```cpp
bool IsFull() const NKENTSEU_NOEXCEPT
```

Tests whether the pool is full (no slot available)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the pool is empty (no active allocation)

### Owns

```cpp
bool Owns(const T *ptr) const NKENTSEU_NOEXCEPT
```

Checks whether a pointer belongs to the memory block of this pool

### Reset

```cpp
void Reset()
```

Resets the pool by rebuilding the free list without destroying the objects

### Clear

```cpp
void Clear()
```

Frees all the slots without automatic destruction of the objects

## Member type descriptions

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```


