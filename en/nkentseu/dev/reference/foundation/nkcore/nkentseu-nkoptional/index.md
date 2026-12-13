# nkentseu::NkOptional

Container for an optional value of type T

`#include "NKCore/NkOptional.h"`


## Tutorials

- Your first program with NKCore
- NKCore: the basic types and tools
- The NKCore examples

## Method descriptions

### NkOptional

```cpp
constexpr NkOptional() noexcept
```

Default constructor (empty state)

### NkOptional

```cpp
constexpr NkOptional(NkNullOpt_t nullOpt) noexcept
```

Constructor from NkNullOpt (explicitly empty)

### NkOptional

```cpp
NkOptional(const T &value)
```

Copy constructor from a value of type T

### NkOptional

```cpp
NkOptional(T &&value)
```

Move constructor from a value of type T

### NkOptional

```cpp
NkOptional(const NkOptional &other)
```

Copy constructor from another NkOptional

### NkOptional

```cpp
NkOptional(NkOptional &&other) noexcept
```

Move constructor from another NkOptional

### ~NkOptional

```cpp
~NkOptional()
```

Destructor (releases the held value if there is one)

### operator=

```cpp
NkOptional &operator=(NkNullOpt_t nullOpt) noexcept
```

Assignment from NkNullOpt (resets)

### operator=

```cpp
NkOptional &operator=(const NkOptional &other)
```

Copy assignment operator from another NkOptional

### operator=

```cpp
NkOptional &operator=(NkOptional &&other) noexcept
```

Move assignment operator from another NkOptional

### operator=

```cpp
NkOptional &operator=(const T &value)
```

Copy assignment operator from a T value

### operator=

```cpp
NkOptional &operator=(T &&value)
```

Move assignment operator from a T value

### Emplace

```cpp
template <typename... Args> T &Emplace(Args &&...args)
```

Builds a value in place inside the optional

### Reset

```cpp
void Reset() noexcept
```

Destroys the held value and marks the optional as empty

### HasValue

```cpp
[[nodiscard]] nk_bool HasValue() const noexcept
```

Checks whether the optional holds a value

### Empty

```cpp
[[nodiscard]] nk_bool Empty() const noexcept
```

Checks whether the optional is empty (alias of !HasValue)

### operator bool

```cpp
explicit constexpr operator nk_bool() const noexcept
```

Explicit conversion to nk_bool (for use in a condition)

### operator->

```cpp
T *operator->() noexcept
```

Member access through a pointer (mutable version)

### operator->

```cpp
const T *operator->() const noexcept
```

Member access through a pointer (const version)

### operator*

```cpp
T &operator*() noexcept
```

Dereference to get the value (mutable version)

### operator*

```cpp
const T &operator*() const noexcept
```

Dereference to get the value (const version)

### Value

```cpp
T &Value() noexcept
```

Gets the held value (mutable version)

### Value

```cpp
const T &Value() const noexcept
```

Gets the held value (const version)

### GetIf

```cpp
T *GetIf() noexcept
```

Gets a pointer to the value, or nullptr if empty

### GetIf

```cpp
const T *GetIf() const noexcept
```

Gets a const pointer to the value, or nullptr if empty

### ValueOr

```cpp
T ValueOr(T fallback) const
```

Gets the value, or a fallback value by copy

### ValueOrRef

```cpp
const T &ValueOrRef(const T &fallback) const
```

Gets the value, or a reference to a fallback

### Swap

```cpp
void Swap(NkOptional &other)
```

Swaps the content with another optional
