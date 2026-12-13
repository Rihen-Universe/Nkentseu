# nkentseu::NkVariant



`#include "NKCore/NkVariant.h"`


## Tutorials

- Your first program with NKCore
- NKCore: the basic types and tools
- The NKCore examples

## Method descriptions

### NkVariant

```cpp
NkVariant()
```

Default constructor: starts with the first type that can be built

### ~NkVariant

```cpp
~NkVariant()
```

Destructor: releases the stored value if there is one

### NkVariant

```cpp
NkVariant(const NkVariant &other)
```

Copy constructor: copies the value of another variant

### NkVariant

```cpp
NkVariant(NkVariant &&other) noexcept
```

Move constructor: takes the value of another variant

### NkVariant

```cpp
template <typename T, typename D = traits::NkRemoveCV_t<traits::NkRemoveReference_t<T>>, typename traits::NkEnableIf_t<detail::NkContainsType_v<D, Ts...>, int> = 0> NkVariant(T &&value)
```

Constructor from a value of a type T that is in the pack

### operator=

```cpp
NkVariant &operator=(const NkVariant &other)
```

Copy assignment from another variant

### operator=

```cpp
NkVariant &operator=(NkVariant &&other) noexcept
```

Move assignment from another variant

### operator=

```cpp
template <typename T, typename D = traits::NkRemoveCV_t<traits::NkRemoveReference_t<T>>, typename traits::NkEnableIf_t<detail::NkContainsType_v<D, Ts...>, int> = 0> NkVariant &operator=(T &&value)
```

Assignment from a value of a type T that is in the pack

### ValuelessByException

```cpp
[[nodiscard]] nk_bool ValuelessByException() const noexcept
```

Checks whether the variant is "empty" (no active value)

### HasValue

```cpp
[[nodiscard]] nk_bool HasValue() const noexcept
```

Checks whether the variant holds an active value

### Index

```cpp
[[nodiscard]] nk_size Index() const noexcept
```

Gets the index (0-based) of the active type, or kNpos if empty

### Reset

```cpp
void Reset() noexcept
```

Destroys the current value and goes back to the empty state

### Emplace

```cpp
template <typename T, typename... Args, typename traits::NkEnableIf_t<detail::NkContainsType_v<T, Ts...>, int> = 0> T &Emplace(Args &&...args)
```

Builds a value of type T in place, forwarding the arguments

### HoldsAlternative

```cpp
template <typename T> [[nodiscard]] nk_bool HoldsAlternative() const noexcept
```

Checks whether the active type is T

### Get

```cpp
template <typename T> T &Get() noexcept
```

Unchecked access to the value of type T

### Get

```cpp
template <typename T> const T &Get() const noexcept
```

Unchecked access to the value of type T (const version)

### GetChecked

```cpp
template <typename T> T &GetChecked()
```

Checked access to the value of type T (with a debug assertion)

### GetChecked

```cpp
template <typename T> const T &GetChecked() const
```

Checked access to the value of type T (const version)

### GetIf

```cpp
template <typename T> T *GetIf() noexcept
```

Conditional access that returns nullptr if the type is wrong

### GetIf

```cpp
template <typename T> const T *GetIf() const noexcept
```

Conditional access that returns a const pointer, or nullptr if the type is wrong

### Visit

```cpp
template <typename Visitor> void Visit(Visitor &&visitor)
```

Applies a visitor to the stored value (non-const version)

### Visit

```cpp
template <typename Visitor> void Visit(Visitor &&visitor) const
```

Applies a visitor to the stored value (const version)

### Swap

```cpp
void Swap(NkVariant &other)
```

Swaps the content of this variant with another one

## Constant descriptions

### kTypeCount

```cpp
static constexpr nk_size kTypeCount = sizeof...(Ts)
```

Number of types this variant supports

### kNpos

```cpp
static constexpr nk_size kNpos = static_cast<nk_size>(-1)
```

Marker value for an invalid index (like std::variant::npos)
