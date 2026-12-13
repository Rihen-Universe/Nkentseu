# nkentseu::NkStack

Template class implementing a LIFO (Last In First Out) stack adapter

`#include "NKContainers/Adapters/NkStack.h"`


## Tutorials

- Your first program with NKContainers
- NKContainers: containers, strings and printing
- The NKContainers examples

## Method descriptions

### NkStack

```cpp
NkStack()
```

Default constructor with an empty container

### NkStack

```cpp
explicit NkStack(const Container &cont)
```

Explicit constructor from an existing container

### NkStack

```cpp
explicit NkStack(Container &&cont)
```

Explicit constructor by move from a container

### NkStack

```cpp
NkStack(NkInitializerList<T> init)
```

Constructor from NkInitializerList

### NkStack

```cpp
NkStack(std::initializer_list<T> init)
```

Constructor from std::initializer_list (C++11)

### operator=

```cpp
NkStack &operator=(NkInitializerList<T> init)
```

Assignment operator from NkInitializerList

### operator=

```cpp
NkStack &operator=(std::initializer_list<T> init)
```

Assignment operator from std::initializer_list (C++11)

### Top

```cpp
Reference Top()
```

Gets the element at the top of the stack (mutable version)

### Top

```cpp
ConstReference Top() const
```

Gets the element at the top of the stack (const version)

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the stack has no element

### Size

```cpp
SizeType Size() const NKENTSEU_NOEXCEPT
```

Returns the number of elements currently in the stack

### Push

```cpp
void Push(const T &value)
```

Adds a new element at the top of the stack

### Push

```cpp
void Push(T &&value)
```

Adds an element by move at the top of the stack

### Emplace

```cpp
template <typename... Args> void Emplace(Args &&...args)
```

Builds and adds an element directly at the top of the stack

### Pop

```cpp
void Pop()
```

Removes the element at the top of the stack

### Swap

```cpp
void Swap(NkStack &other) NKENTSEU_NOEXCEPT
```

Swaps the content of this stack with another one in constant time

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


