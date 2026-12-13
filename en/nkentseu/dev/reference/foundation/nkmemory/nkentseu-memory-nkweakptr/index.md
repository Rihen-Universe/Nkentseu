# nkentseu::memory::NkWeakPtr

Weak, non-owning reference to an object managed by a NkSharedPtr

`#include "NKMemory/NkSharedPtr.h"`


## Tutorials

- Your first program with NKMemory
- NKMemory: memory, its owners and its allocators
- The NKMemory examples

## Method descriptions

### NkWeakPtr

```cpp
constexpr NkWeakPtr() noexcept
```

Default constructor: empty reference

### NkWeakPtr

```cpp
NkWeakPtr(const NkSharedPtr<T> &shared) noexcept
```

Constructor from a NkSharedPtr: observes without owning

### NkWeakPtr

```cpp
NkWeakPtr(const NkWeakPtr &other) noexcept
```

Copy constructor: shares the observation

### NkWeakPtr

```cpp
NkWeakPtr(NkWeakPtr &&other) noexcept
```

Move constructor: transfers the observation

### ~NkWeakPtr

```cpp
~NkWeakPtr() noexcept
```

Destructor: decrements the weak counter

### operator=

```cpp
NkWeakPtr &operator=(const NkWeakPtr &other) noexcept
```



### operator=

```cpp
NkWeakPtr &operator=(const NkSharedPtr<T> &shared) noexcept
```

Assignment from a NkSharedPtr: starts to observe this object

### operator=

```cpp
NkWeakPtr &operator=(NkWeakPtr &&other) noexcept
```



### Reset

```cpp
void Reset() noexcept
```

Stops observing the object (decrements the weak count)

### Swap

```cpp
void Swap(NkWeakPtr &other) noexcept
```

Swaps the observation with another weak pointer

### UseCount

```cpp
[[nodiscard]] nk_int32 UseCount() const noexcept
```

Returns the number of shared pointers that point to the observed object

### Expired

```cpp
[[nodiscard]] nk_bool Expired() const noexcept
```

Tests whether the observed object was destroyed (strong count is 0)

### IsValid

```cpp
[[nodiscard]] nk_bool IsValid() const noexcept
```

Alias of Expired(): more explicit in some contexts

### Lock

```cpp
[[nodiscard]] NkSharedPtr<T> Lock() const noexcept
```

Tries to promote this weak reference to a strong shared pointer
