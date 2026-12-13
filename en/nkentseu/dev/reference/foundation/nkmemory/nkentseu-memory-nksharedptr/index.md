# nkentseu::memory::NkSharedPtr



`#include "NKMemory/NkSharedPtr.h"`


## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Method descriptions

### NkSharedPtr

```cpp
constexpr NkSharedPtr() noexcept
```

Default constructor: null pointer, no control block

### NkSharedPtr

```cpp
constexpr NkSharedPtr(decltype(nullptr)) noexcept
```

Constructor from nullptr (for conditional tests)

### NkSharedPtr

```cpp
explicit NkSharedPtr(T *ptr, NkAllocator *allocator = nullptr)
```

Main constructor from a raw pointer

### NkSharedPtr

```cpp
NkSharedPtr(const NkSharedPtr &other) noexcept
```

Copy constructor: increments the strong counter

### NkSharedPtr

```cpp
NkSharedPtr(NkSharedPtr &&other) noexcept
```

Move constructor: transfers ownership without touching the counters

### NkSharedPtr

```cpp
template <typename U, typename = traits::NkEnableIf_t<NkPointeurConvertible<U, T>::value>> NkSharedPtr(const NkSharedPtr<U> &other) noexcept
```

Conversion to a base class (copy), as with std::shared_ptr

### NkSharedPtr

```cpp
template <typename U, typename = traits::NkEnableIf_t<NkPointeurConvertible<U, T>::value>> NkSharedPtr(NkSharedPtr<U> &&other) noexcept
```

Conversion to a base class (move): the source becomes empty

### NkSharedPtr

```cpp
explicit NkSharedPtr(const NkWeakPtr<T> &weak) noexcept
```

Constructor from a NkWeakPtr: tries to promote weak to strong

### ~NkSharedPtr

```cpp
~NkSharedPtr() noexcept
```

Destructor: decrements the strong counter and cleans up if needed

### operator=

```cpp
NkSharedPtr &operator=(const NkSharedPtr &other) noexcept
```

Copy assignment: properly handles the old and the new object

### operator=

```cpp
NkSharedPtr &operator=(NkSharedPtr &&other) noexcept
```

Move assignment: efficient transfer without touching the counters

### operator=

```cpp
NkSharedPtr &operator=(decltype(nullptr)) noexcept
```

Assignment from nullptr: same as Reset()

### Reset

```cpp
void Reset() noexcept
```

Resets to the null state, freeing the previous object if there is one

### Reset

```cpp
void Reset(T *ptr, NkAllocator *allocator = nullptr)
```

Resets with a new object

### Swap

```cpp
void Swap(NkSharedPtr &other) noexcept
```

Swaps the content with another NkSharedPtr

### Get

```cpp
[[nodiscard]] T *Get() const noexcept
```

Returns the managed raw pointer (can be nullptr)

### operator*

```cpp
[[nodiscard]] T &operator*() const noexcept
```

Dereference: access to the pointed object

### operator->

```cpp
[[nodiscard]] T *operator->() const noexcept
```

Member access: same as Get()->member

### UseCount

```cpp
[[nodiscard]] nk_int32 UseCount() const noexcept
```

Returns the number of shared pointers that share this object

### Unique

```cpp
[[nodiscard]] nk_bool Unique() const noexcept
```

Tests whether this shared pointer is the only owner (use count is 1)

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

## Member type descriptions

### element_type

```cpp
using element_type = T
```


