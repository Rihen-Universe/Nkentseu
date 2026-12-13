# nkentseu::memory::NkUniquePtr

Unique-ownership smart pointer with a custom allocator

`#include "NKMemory/NkUniquePtr.h"`


## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Method descriptions

### NkUniquePtr

```cpp
constexpr NkUniquePtr() noexcept
```

Default constructor: null pointer

### NkUniquePtr

```cpp
explicit NkUniquePtr(pointer ptr) noexcept
```

Explicit constructor from a raw pointer

### NkUniquePtr

```cpp
NkUniquePtr(pointer ptr, const Deleter &deleter) noexcept
```

Constructor with a custom deleter

### NkUniquePtr

```cpp
NkUniquePtr(NkUniquePtr &&other) noexcept
```

Move constructor

### operator=

```cpp
NkUniquePtr &operator=(NkUniquePtr &&other) noexcept
```

Move assignment operator

### NkUniquePtr

```cpp
template <typename U, typename E, typename = traits::NkEnableIf_t<traits::NkIsBaseOf_v<T, U> && !traits::NkIsSame_v<T, U>>> NkUniquePtr(NkUniquePtr<U, E> &&other) noexcept
```

Move conversion NkUniquePtr<U> to NkUniquePtr<T>

### operator=

```cpp
template <typename U, typename E, typename = traits::NkEnableIf_t<traits::NkIsBaseOf_v<T, U> && !traits::NkIsSame_v<T, U>>> NkUniquePtr &operator=(NkUniquePtr<U, E> &&other) noexcept
```

Move assignment from a NkUniquePtr<U> (Derived to Base)

### NkUniquePtr

```cpp
NkUniquePtr(const NkUniquePtr &) = delete
```



### operator=

```cpp
NkUniquePtr &operator=(const NkUniquePtr &) = delete
```



### ~NkUniquePtr

```cpp
~NkUniquePtr() noexcept
```

Destructor: frees the resource automatically

### Get

```cpp
[[nodiscard]] pointer Get() const noexcept
```

Returns the managed raw pointer (can be nullptr)

### GetDeleter

```cpp
[[nodiscard]] Deleter &GetDeleter() noexcept
```

Returns a reference to the deleter (to inspect or change it)

### GetDeleter

```cpp
[[nodiscard]] const Deleter &GetDeleter() const noexcept
```



### IsValid

```cpp
[[nodiscard]] nk_bool IsValid() const noexcept
```

Tests whether the pointer is valid (not null)

### operator bool

```cpp
explicit operator nk_bool() const noexcept
```

Explicit conversion to a boolean for conditional tests

### operator*

```cpp
[[nodiscard]] element_type &operator*() const noexcept
```

Dereference: access to the pointed object

### operator->

```cpp
[[nodiscard]] pointer operator->() const noexcept
```

Member access: same as Get()->member

### Release

```cpp
[[nodiscard]] pointer Release() noexcept
```

Gives up ownership without destroying the object

### Reset

```cpp
void Reset(pointer ptr = nullptr) noexcept
```

Replaces the managed object, destroying the previous one if there is one

### Swap

```cpp
void Swap(NkUniquePtr &other) noexcept
```

Swaps the content with another NkUniquePtr

## Member type descriptions

### element_type

```cpp
using element_type = T
```



### pointer

```cpp
using pointer = T *
```



### deleter_type

```cpp
using deleter_type = Deleter
```


