# NkSpan.h

`#include "NKContainers/Views/NkSpan.h"`

## Types

- [nkentseu::NkSpan](../nkentseu-nkspan/index.md)

## Functions

### NkMakeSpan

```cpp
template <typename T> NKENTSEU_CONSTEXPR NkSpan<T> NkMakeSpan(T *data, usize size) NKENTSEU_NOEXCEPT
```

Factory function to create a NkSpan from a pointer and a size

### NkMakeSpan

```cpp
template <typename T, usize N> NKENTSEU_CONSTEXPR NkSpan<T> NkMakeSpan(T (&arr)[N]) NKENTSEU_NOEXCEPT
```

Factory function to create a NkSpan from a C array

### NkMakeSpan

```cpp
template <typename Container> NKENTSEU_CONSTEXPR NkSpan<typename Container::ValueType> NkMakeSpan(Container &cont) NKENTSEU_NOEXCEPT
```

Factory function to create a NkSpan from a container

