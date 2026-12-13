# nkentseu::NkQueue

Template class implementing a FIFO (First In First Out) queue adapter

`#include "NKContainers/Adapters/NkQueue.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkQueue

```cpp
NkQueue()
```

Default constructor with an empty container

### NkQueue

```cpp
explicit NkQueue(const Container &cont)
```

Explicit constructor from an existing container

### NkQueue

```cpp
explicit NkQueue(Container &&cont)
```

Explicit constructor by move from a container

### NkQueue

```cpp
NkQueue(NkInitializerList<T> init)
```

Constructor from NkInitializerList

### NkQueue

```cpp
NkQueue(std::initializer_list<T> init)
```

Constructor from std::initializer_list (C++11)

### operator=

```cpp
NkQueue &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkQueue &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list (C++11)

### Front

```cpp
Reference Front()
```

Gets the element at the front of the queue (mutable version)

### Front

```cpp
ConstReference Front() const
```

Gets the element at the front of the queue (const version)

### Back

```cpp
Reference Back()
```

Gets the element at the back of the queue (mutable version)

### Back

```cpp
ConstReference Back() const
```

Gets the element at the back of the queue (const version)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the queue has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently in the queue

### Push

```cpp
void Push(const T &value)
```

Adds a new element at the back of the queue

### Push

```cpp
void Push(T &&value)
```

Adds an element by move at the back of the queue

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Builds and adds an element directly at the back of the queue

### Pop

```cpp
void Pop()
```

Removes the element at the front of the queue (the oldest one)

### Swap

```cpp
void Swap(NkQueue &other) NKENTSEU_NOEXCEPT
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



### ContainerType

```cpp
using ContainerType = Container
```


