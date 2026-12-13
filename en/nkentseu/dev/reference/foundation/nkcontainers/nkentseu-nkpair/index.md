# nkentseu::NkPair

Template structure representing a pair of heterogeneous values

`#include "NKContainers/Heterogeneous/NkPair.h"`


## Tutorials

- NKContainers: containers, strings and printing
- The NKContainers examples

## Property descriptions

### First

```cpp
T1 First
```



### Second

```cpp
T2 Second
```



## Method descriptions

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair()
```

Default constructor with value initialization of the members

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair(const T1 &first, const T2 &second)
```

Parameterized constructor that copies the given values

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair(const NkPair &other)
```

Copy constructor for value semantics

### NkPair

```cpp
template <typename U1, typename U2> NKENTSEU_CONSTEXPR NkPair(const NkPair<U1, U2> &other)
```

Conversion constructor from a pair of compatible types

### NkPair

```cpp
template <typename... Args> NKENTSEU_CONSTEXPR NkPair(NkPiecewiseTag, const T1 &first, Args &&...args)
```

Builds First by copy and Second IN PLACE from forwarded arguments

### NkPair

```cpp
NKENTSEU_CONSTEXPR NkPair(NkPair &&other) NKENTSEU_NOEXCEPT
```

Move constructor to transfer the resources

### NkPair

```cpp
template <typename U1, typename U2> NKENTSEU_CONSTEXPR NkPair(NkPair<U1, U2> &&other) NKENTSEU_NOEXCEPT
```

Move constructor with type conversion

### NkPair

```cpp
template <typename U1, typename U2> NKENTSEU_CONSTEXPR NkPair(U1 &&first, U2 &&second)
```

Perfect forwarding constructor for in-place construction

### operator=

```cpp
NkPair &operator=(const NkPair &other)
```

Copy assignment operator with self-assignment protection

### operator=

```cpp
template <typename U1, typename U2> NkPair &operator=(const NkPair<U1, U2> &other)
```

Assignment operator with type conversion

### operator=

```cpp
NkPair &operator=(NkPair &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator

### operator=

```cpp
template <typename U1, typename U2> NkPair &operator=(NkPair<U1, U2> &&other) NKENTSEU_NOEXCEPT
```

Move assignment operator with conversion

### Swap

```cpp
void Swap(NkPair &other) NKENTSEU_NOEXCEPT
```

Swaps the values of this pair with another one in constant time

## Member type descriptions

### FirstType

```cpp
using FirstType = T1
```



### SecondType

```cpp
using SecondType = T2
```


