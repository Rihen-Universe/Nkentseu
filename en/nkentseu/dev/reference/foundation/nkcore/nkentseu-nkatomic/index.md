# nkentseu::NkAtomic

A value that several threads read and change without conflict.

`#include "NKCore/NkAtomic.h"`


## Tutorials

- NKCore: the basic types and tools
- The NKCore examples

## Method descriptions

### NkAtomic

```cpp
NkAtomic() NKENTSEU_NOEXCEPT
```

Default constructor (value set to zero)

### NkAtomic

```cpp
explicit NkAtomic(T value) NKENTSEU_NOEXCEPT
```

Constructor with an initial value

### NkAtomic

```cpp
NkAtomic(const NkAtomic &) = delete
```



### operator=

```cpp
NkAtomic &operator=(const NkAtomic &) = delete
```



### Load

```cpp
T Load(NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) const NKENTSEU_NOEXCEPT
```

Atomically loads the current value

### Store

```cpp
void Store(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Atomically stores a new value

### Exchange

```cpp
T Exchange(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Atomic exchange: replaces the value and returns the old one

### FetchAdd

```cpp
T FetchAdd(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Atomically adds and returns the old value

### FetchSub

```cpp
T FetchSub(T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Atomically subtracts and returns the old value

### CompareExchangeWeak

```cpp
nk_bool CompareExchangeWeak(T &expected, T desired, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Weak compare-and-exchange (can fail without a reason)

### CompareExchangeWeak

```cpp
nk_bool CompareExchangeWeak(T &expected, T desired, NkMemoryOrder success, NkMemoryOrder failure) NKENTSEU_NOEXCEPT
```

Weak compare-and-exchange with separate memory orders

### CompareExchangeStrong

```cpp
nk_bool CompareExchangeStrong(T &expected, T desired, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST) NKENTSEU_NOEXCEPT
```

Strong compare-and-exchange (never fails without a reason)

### CompareExchangeStrong

```cpp
nk_bool CompareExchangeStrong(T &expected, T desired, NkMemoryOrder success, NkMemoryOrder failure) NKENTSEU_NOEXCEPT
```

Strong compare-and-exchange with separate memory orders

### IsLockFree

```cpp
nk_bool IsLockFree() const NKENTSEU_NOEXCEPT
```

Tells whether the operations are lock-free on this platform

### operator type-parameter-0-0

```cpp
operator T() const NKENTSEU_NOEXCEPT
```

Implicit conversion to T (does a Load)

### operator=

```cpp
T operator=(T value) NKENTSEU_NOEXCEPT
```

Assignment from T (does a Store)

### operator++

```cpp
T operator++() NKENTSEU_NOEXCEPT
```

Atomic pre-increment (++x)

### operator++

```cpp
T operator++(int) NKENTSEU_NOEXCEPT
```

Atomic post-increment (x++)

### operator--

```cpp
T operator--() NKENTSEU_NOEXCEPT
```

Atomic pre-decrement (--x)

### operator--

```cpp
T operator--(int) NKENTSEU_NOEXCEPT
```

Atomic post-decrement (x--)

### operator+=

```cpp
T operator+=(T value) NKENTSEU_NOEXCEPT
```

Atomic add-assign (x += v)

### operator-=

```cpp
T operator-=(T value) NKENTSEU_NOEXCEPT
```

Atomic subtract-assign (x -= v)

### operator&=

```cpp
T operator&=(T value) NKENTSEU_NOEXCEPT
```

Atomic bitwise AND-assign (x &= v)

### operator|=

```cpp
T operator|=(T value) NKENTSEU_NOEXCEPT
```

Atomic bitwise OR-assign (x |= v)

### operator^=

```cpp
T operator^=(T value) NKENTSEU_NOEXCEPT
```

Atomic bitwise XOR-assign (x ^= v)
