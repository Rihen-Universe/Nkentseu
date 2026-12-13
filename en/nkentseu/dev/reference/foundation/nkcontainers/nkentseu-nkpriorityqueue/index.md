# nkentseu::NkPriorityQueue

Template class implementing a priority queue with a binary heap

`#include "NKContainers/Associative/NkPriorityQueue.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkPriorityQueue

```cpp
NkPriorityQueue()
```

Default constructor with the global allocator

### NkPriorityQueue

```cpp
explicit NkPriorityQueue(Allocator *allocator)
```

Constructor with a custom allocator

### NkPriorityQueue

```cpp
NkPriorityQueue(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkPriorityQueue

```cpp
NkPriorityQueue(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### operator=

```cpp
NkPriorityQueue &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkPriorityQueue &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list

### Top

```cpp
ConstReference Top() const
```

Gets the element with the highest priority (without removing it)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the priority queue is empty

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently in the queue

### GetAllocator

```cpp
Allocator *GetAllocator() const NKENTSEU_NOEXCEPT
```

Gives access to the allocator used by the instance

### Push

```cpp
void Push(const T &value)
```

Inserts a new element while keeping the heap invariant

### Push

```cpp
void Push(T &&value)
```

Inserts an element by move to avoid a copy

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Builds and inserts an element directly in the heap

### Pop

```cpp
void Pop()
```

Removes the element with the highest priority (at the top)

### Clear

```cpp
void Clear()
```

Removes all the elements and frees the internal memory

### Swap

```cpp
void Swap(NkPriorityQueue &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this queue with another one in constant time

## Member type descriptions

### ValueType

```cpp
using ValueType = T
```



### SizeType

```cpp
using SizeType = usize
```



### Reference

```cpp
using Reference = T &
```



### ConstReference

```cpp
using ConstReference = const T &
```


