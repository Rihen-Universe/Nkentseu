# nkentseu::NkRingBuffer

Template class implementing a fixed-capacity FIFO circular buffer

`#include "NKContainers/CacheFriendly/NkRingBuffer.h"`


## Tutorials

- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkRingBuffer

```cpp
explicit NkRingBuffer(SizeType capacity)
```

Main constructor with a capacity and the default allocator

### NkRingBuffer

```cpp
NkRingBuffer(NkInitializerList<T> init, Allocator *allocator = nullptr)
```

Constructor from NkInitializerList with an optional allocator

### NkRingBuffer

```cpp
NkRingBuffer(std::initializer_list<T> init, Allocator *allocator = nullptr)
```

Constructor from std::initializer_list with an optional allocator

### NkRingBuffer

```cpp
explicit NkRingBuffer(SizeType capacity, Allocator *allocator)
```

Constructor with a capacity and an explicit custom allocator

### NkRingBuffer

```cpp
NkRingBuffer(const NkRingBuffer &other)
```

Copy constructor for deep duplication of the buffer

### NkRingBuffer

```cpp
NkRingBuffer(NkRingBuffer &&other) NKENTSEU_NOEXCEPT
```

Move constructor for efficient transfer of resources

### ~NkRingBuffer

```cpp
~NkRingBuffer()
```

Destructor that frees the memory block and destroys the active elements

### operator=

```cpp
NkRingBuffer &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkRingBuffer &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list (C++11)

### operator=

```cpp
NkRingBuffer &operator=(const NkRingBuffer &other)
```

Copy assignment operator with self-assignment handling

### operator=

```cpp
NkRingBuffer &operator=(NkRingBuffer &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with transfer of resources

### Front

```cpp
Reference Front()
```

Gets the element at the front of the buffer (the oldest, mutable version)

### Front

```cpp
ConstReference Front() const
```

Gets the element at the front of the buffer (const version)

### Back

```cpp
Reference Back()
```

Gets the element at the back of the buffer (the newest, mutable version)

### Back

```cpp
ConstReference Back() const
```

Gets the element at the back of the buffer (const version)

### operator[]

```cpp
Reference operator[](SizeType index)
```

Access by index with a bounds check in debug

### operator[]

```cpp
ConstReference operator[](SizeType index) const
```

Access by index with a bounds check in debug (const version)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the buffer has no element

### IsFull

```cpp
bool IsFull() const NKENTSEU_NOEXCEPT
```

Tests whether the buffer has reached its maximum capacity

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently stored

### Capacity

```cpp
SizeType Capacity() const NKENTSEU_NOEXCEPT
```

Returns the fixed maximum capacity of the buffer

### Clear

```cpp
void Clear()
```

Removes all the elements by calling their destructors

### Push

```cpp
void Push(const T &value)
```

Adds a new element at the back of the buffer (FIFO Push)

### Push

```cpp
void Push(T &&value)
```

Adds an element by move at the back of the buffer

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Builds and adds an element directly at the back of the buffer

### Pop

```cpp
T Pop()
```

Removes and returns the element at the front of the buffer (FIFO Pop)

### PopDiscard

```cpp
void PopDiscard()
```

Removes the element at the front without returning its value (optimization)

### Swap

```cpp
void Swap(NkRingBuffer &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this buffer with another one in constant time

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



### Pointer

```cpp
using Pointer = T *
```



### ConstPointer

```cpp
using ConstPointer = const T *
```


